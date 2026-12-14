#pragma once

#include "benchmark/benchmark.h"
#include <iostream>
#include <random>
#include <tuple>
#include <type_traits>

// This file contains some helpers for defining vectorizer benchmarks with a
// varying number of randomly initialized array parameters.

#define _Args(...) __VA_ARGS__
#define _STRIP_PARENS(X) X
#define STRIP_PARENS(X) _STRIP_PARENS(_Args X)

template <typename T> bool compare(T *A, T *B, size_t iterations) {
  for (unsigned i = 0; i < iterations; i++) {
    if (A[i] != B[i]) {
      std::cerr << "array mismatch A[" << i << "] != B[" << i << "] (" << +A[i]
                << " != " << +B[i] << ")\n";
      return false;
    }
  }
  return true;
}

template <typename T> bool compare(T A, T B, size_t) {
  if (A != B) {
    std::cerr << "scalar mismatch (" << +A << " != " << +B << ")\n";
    return false;
  }
  return true;
}

template <class Tuple, std::size_t... I>
bool compare_results(const Tuple &a, const Tuple &b, size_t iterations,
                     std::index_sequence<I...>) {
  return (compare(std::get<I>(a), std::get<I>(b), iterations) && ...);
}

template <typename T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

template <size_t I, typename Tuple, size_t... Js>
constexpr size_t index_without_pointers_impl(std::index_sequence<Js...>) {
  return I - (size_t{0} + ... +
              (std::is_pointer_v<
                   remove_cvref_t<typename std::tuple_element<Js, Tuple>::type>>
                   ? 1u
                   : 0u));
}

/// Get the index of \p I in \p Tuple, ignoring any preceding pointer fields.
template <size_t I, typename Tuple>
constexpr size_t index_without_pointers_v =
    index_without_pointers_impl<I, Tuple>(std::make_index_sequence<I>{});

template <typename Base, typename... ParamTys> class LoopBenchHelper {
  using ParamsTuple = std::tuple<ParamTys...>;
  ParamsTuple Params;
  size_t Iterations;

public:
  LoopBenchHelper(const LoopBenchHelper &) = delete;
  LoopBenchHelper &operator=(const LoopBenchHelper &) = delete;

  template <typename... ScalarArgs>
  LoopBenchHelper(size_t Iterations, std::tuple<ScalarArgs...> scalar_args)
      : Iterations(Iterations) {
    std::mt19937 rng(12345);
    // TODO: Come up with a range based on the array type (Ty below).
    std::uniform_int_distribution<int> dist(0, 100);
    // Allocate parameters and init to random (seeded) values.
    [&]<std::size_t... Index>(std::index_sequence<Index...>) {
      (
          [&] {
            auto &arg = std::get<Index>(Params);
            using ArgTy = remove_cvref_t<decltype(arg)>;
            if constexpr (!std::is_pointer_v<ArgTy>) {
              constexpr size_t scalar_index =
                  index_without_pointers_v<Index, ParamsTuple>;
              if constexpr (scalar_index <
                            std::tuple_size_v<decltype(scalar_args)>) {
                // Set scalar argument to a value from the scalar_args tuple.
                arg = std::get<scalar_index>(scalar_args);
              } else {
                // No value provided; use a random scalar arg.
                arg = static_cast<ArgTy>(dist(rng));
              }
            } else {
              using Ty = std::remove_pointer_t<ArgTy>;
              arg = new Ty[Iterations];
              // FIXME: Handle random float values better than casting an int.
              for (unsigned i = 0; i < Iterations; ++i)
                arg[i] = static_cast<Ty>(dist(rng));
            }
          }(),
          ...);
    }(std::make_index_sequence<std::tuple_size_v<ParamsTuple>>{});
  }

  // Mark all parameters with DoNotOptimize.
  __attribute__((always_inline)) void do_not_optimize() {
    std::apply([](auto &&...args) { ((benchmark::DoNotOptimize(args)), ...); },
               Params);
    benchmark::ClobberMemory();
  }

  // Run the vectorized loop.
  auto run_autovec() {
    do_not_optimize();
    return std::apply(Base::autovec, Params);
  }

  // Run the scalar loop.
  auto run_novec() {
    do_not_optimize();
    return std::apply(Base::novec, Params);
  }

  // Verify two instances of have the same results.
  static bool verify_same(const LoopBenchHelper &A, const LoopBenchHelper &B) {
    return A.Iterations == B.Iterations &&
           compare_results(A.Params, B.Params, A.Iterations,
                           std::index_sequence_for<ParamTys...>{});
  }

  ~LoopBenchHelper() {
    std::apply(
        [](auto &&...args) {
          (
              [&] {
                using ArgTy = remove_cvref_t<decltype(args)>;
                if constexpr (std::is_pointer_v<ArgTy>)
                  delete[] args;
              }(),
              ...);
        },
        Params);
  }
};

// Benchmark (and verify) a loop.
template <typename Bench, bool EnableVec, typename... ScalarArgs>
void __attribute__((always_inline))
benchmark_loop(benchmark::State &state, size_t iterations,
               std::tuple<ScalarArgs...> scalar_args) {
  Bench Loop(iterations, scalar_args);

#ifdef BENCH_AND_VERIFY
  // Verify the vectorized and un-vectorized versions produce the same results.
  if (EnableVec) {
    Bench NoVec(iterations, scalar_args);
    if constexpr (!std::is_void_v<decltype(NoVec.run_novec())>) {
      auto ResultAutoVec = Loop.run_autovec();
      auto ResultNoVec = NoVec.run_novec();
      if (ResultAutoVec != ResultNoVec) {
        std::cerr << "ERROR: autovec return different to scalar loop!\n";
        exit(1);
      }
    } else {
      Loop.run_autovec();
      NoVec.run_novec();
    }

    if (!Bench::verify_same(Loop, NoVec)) {
      std::cerr << "ERROR: autovec result different to scalar loop!\n";
      exit(1);
    }
  }
#endif

  for (auto _ : state) {
    if constexpr (EnableVec)
      Loop.run_autovec();
    else
      Loop.run_novec();
  }
}

#define INIT_BLOCK
#define EXIT_BLOCK
#define RET_VOID ({ return; })

#define DEF_LOOP_BENCH(name, paramTys, args, init, loop, exit)                 \
  template <typename T>                                                        \
  struct name : public LoopBenchHelper<name<T>, STRIP_PARENS(paramTys)> {      \
    using LoopBenchHelper<name<T>, STRIP_PARENS(paramTys)>::LoopBenchHelper;   \
    static __attribute__((noinline)) auto autovec args {                       \
      STRIP_PARENS(init);                                                      \
      STRIP_PARENS(loop);                                                      \
      exit;                                                                    \
    }                                                                          \
    static __attribute__((noinline)) auto novec args {                         \
      STRIP_PARENS(init);                                                      \
      _Pragma("clang loop vectorize(disable) interleave(disable)")             \
          STRIP_PARENS(loop);                                                  \
      exit;                                                                    \
    }                                                                          \
  }

#ifndef ITERATIONS
#define ITERATIONS 100000
#endif

/// Adds \p name as a benchmark case for type \p ty. Variadic arguments specify
/// values for scalar arguments (in order of the function declaration). Not
/// specifying scalar arguments will default them to a random values.
#define BENCHMARK_CASE(name, ty, ...)                                          \
  void BENCHMARK_##name##_autovec_##ty(benchmark::State &state) {              \
    benchmark_loop<name<ty>, /*EnableVec=*/true>(                              \
        state, ITERATIONS, std::make_tuple(__VA_ARGS__));                      \
  }                                                                            \
  BENCHMARK(BENCHMARK_##name##_autovec_##ty)->Unit(benchmark::kNanosecond);    \
                                                                               \
  void BENCHMARK_##name##_novec_##ty(benchmark::State &state) {                \
    benchmark_loop<name<ty>, /*EnableVec=*/false>(                             \
        state, ITERATIONS, std::make_tuple(__VA_ARGS__));                      \
  }                                                                            \
  BENCHMARK(BENCHMARK_##name##_novec_##ty)->Unit(benchmark::kNanosecond);
