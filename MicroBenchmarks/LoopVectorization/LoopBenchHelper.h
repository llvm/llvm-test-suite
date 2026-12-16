#pragma once

#include "benchmark/benchmark.h"
#include <iostream>
#include <random>
#include <tuple>
#include <type_traits>

// This file contains some helpers for defining vectorizer benchmarks with a
// varying number of randomly initialized array parameters.

template <typename T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

/// Represents an array argument to a benchmark.
template <typename T> struct Array {
  using Ty = T;
  std::vector<T> Data;
  static constexpr bool is_scalar = false;

  operator T *() { return Data.data(); }

  bool operator==(const Array &other) const {
    assert(Data.size() == other.Data.size() && "Array size mismatch!");
    for (unsigned i = 0; i < Data.size(); i++) {
      if (Data[i] != other.Data[i]) {
        std::cerr << "array mismatch A[" << i << "] != B[" << i << "] ("
                  << +Data[i] << " != " << +other.Data[i] << ")\n";
        return false;
      }
    }
    return true;
  }
};

// Represents a scalar argument to a benchmark.
template <typename T> struct Scalar {
  using Ty = T;
  static constexpr bool is_scalar = true;
  T Data;

  operator T() const { return Data; }

  bool operator==(const Scalar &other) const {
    if (Data != other.Data) {
      std::cerr << "scalar mismatch (" << +Data << " != " << +other.Data
                << ")\n";
      return false;
    }
    return true;
  }
};

template <size_t I, typename Tuple, size_t... Js>
constexpr size_t scalar_index_impl(std::index_sequence<Js...>) {
  return I - (size_t{0} + ... + !std::tuple_element_t<Js, Tuple>::is_scalar);
}

/// The index of \p I in \p Tuple with all Array fields removed.
template <size_t I, typename Tuple>
constexpr size_t scalar_index_v =
    scalar_index_impl<I, Tuple>(std::make_index_sequence<I>{});

template <typename Base, typename... ParamTys> class LoopBenchHelper {
  template <typename T, typename BareT = remove_cvref_t<T>>
  using BenchParamT =
      std::conditional_t<std::is_pointer_v<BareT>,
                         Array<std::remove_pointer_t<BareT>>, Scalar<T>>;
  using ParamsTuple = std::tuple<BenchParamT<ParamTys>...>;
  using ParamsIdxs = std::index_sequence_for<ParamTys...>;
  ParamsTuple Params;

public:
  template <typename... ScalarArgs>
  LoopBenchHelper(std::tuple<ScalarArgs...> scalar_args) {
    std::mt19937 rng(12345);
    // TODO: Come up with a range based on the array type (Ty below).
    std::uniform_int_distribution<int> dist(0, 100);
    // Initialize benchmark parameters.
    [&]<std::size_t... idx>(std::index_sequence<idx...>) {
      (
          [&] {
            auto &arg = std::get<idx>(Params);
            using Arg = remove_cvref_t<decltype(arg)>;
            if constexpr (Arg::is_scalar) {
              constexpr size_t scalar_idx = scalar_index_v<idx, ParamsTuple>;
              if constexpr (scalar_idx < sizeof...(ScalarArgs)) {
                // Set scalar argument to a value from the scalar_args tuple.
                arg.Data = std::get<scalar_idx>(scalar_args);
              } else {
                // No value provided; use a random scalar arg.
                arg.Data = static_cast<Arg::Ty>(dist(rng));
              }
            } else {
              // Initialize random array.
              arg.Data.resize(Base::Iterations);
              for (auto &arg : arg.Data)
                arg = static_cast<Arg::Ty>(dist(rng));
            }
          }(),
          ...);
    }(ParamsIdxs{});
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

  bool operator==(const LoopBenchHelper &Other) const {
    return Params == Other.Params;
  }
  bool operator!=(const LoopBenchHelper &Other) const {
    return !(*this == Other);
  }
};

// Benchmark (and verify) a loop.
template <typename Bench, bool EnableVec, typename... ScalarArgs>
void __attribute__((always_inline))
benchmark_loop(benchmark::State &state, std::tuple<ScalarArgs...> scalar_args) {
  Bench Loop(scalar_args);

#ifdef BENCH_AND_VERIFY
  // Verify the vectorized and un-vectorized versions produce the same results.
  if (EnableVec) {
    Bench NoVec(scalar_args);
    if constexpr (!std::is_void_v<decltype(NoVec.run_novec())>) {
      if (Loop.run_autovec() != NoVec.run_novec()) {
        std::cerr << "ERROR: autovec return different to scalar loop!\n";
        exit(1);
      }
    } else {
      Loop.run_autovec();
      NoVec.run_novec();
    }

    if (Loop != NoVec) {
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

#define _Args(...) __VA_ARGS__
#define _STRIP_PARENS(X) X
#define STRIP_PARENS(X) _STRIP_PARENS(_Args X)

#define INIT_BLOCK
#define EXIT_BLOCK
#define RET_VOID ({ return; })

#define DEF_LOOP_BENCH(name, paramTys, args, init, loop, exit)                 \
  template <size_t N, typename T>                                              \
  struct name : public LoopBenchHelper<name<N, T>, STRIP_PARENS(paramTys)> {   \
    static constexpr size_t Iterations = N;                                    \
    using LoopBenchHelper<name<N, T>,                                          \
                          STRIP_PARENS(paramTys)>::LoopBenchHelper;            \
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

/// Adds \p name as a benchmark case for type \p ty. Variadic arguments specify
/// values for scalar arguments (in order of the function declaration). Not
/// specifying scalar arguments will default them to a random values.
#define BENCHMARK_CASE_WITH_TC(name, ty, trip_count, ...)                      \
  void BENCHMARK_##name##_autovec_##ty(benchmark::State &state) {              \
    benchmark_loop<name<trip_count, ty>, /*EnableVec=*/true>(                  \
        state, std::make_tuple(__VA_ARGS__));                                  \
  }                                                                            \
  BENCHMARK(BENCHMARK_##name##_autovec_##ty)->Unit(benchmark::kNanosecond);    \
                                                                               \
  void BENCHMARK_##name##_novec_##ty(benchmark::State &state) {                \
    benchmark_loop<name<trip_count, ty>, /*EnableVec=*/false>(                 \
        state, std::make_tuple(__VA_ARGS__));                                  \
  }                                                                            \
  BENCHMARK(BENCHMARK_##name##_novec_##ty)->Unit(benchmark::kNanosecond);

#define DEFAULT_TRIP_COUNT 100000
#define BENCHMARK_CASE(name, ty, ...)                                          \
  BENCHMARK_CASE_WITH_TC(name, ty, DEFAULT_TRIP_COUNT)
