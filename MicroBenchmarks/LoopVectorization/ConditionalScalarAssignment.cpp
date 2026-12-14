#define ITERATIONS 100000

#include "./LoopBenchHelper.h"

#define DEF_CSA_LOOP(name, init, loop, result)                                 \
  DEF_LOOP_BENCH(name, /*paramTys=*/(T *, T *, T *, T),                        \
                 /*args=*/(T * A, T * B, T * C, T Threshold), init, loop,      \
                 result)

#define DEF_SINGLE_CSA_LOOP(name, loop)                                        \
  DEF_CSA_LOOP(name,                                                           \
               (/* Pick a default value that's out of range of the uniform     \
                 * distribution created for 'A' in init_data below. */         \
                T Result = 101;),                                              \
               loop, ({ return Result; }));

// Find the last element in A above the given threshold.
DEF_SINGLE_CSA_LOOP(single_csa_only,
                    (for (unsigned i = 0; i < ITERATIONS; i++) {
                      if (A[i] > Threshold)
                        Result = A[i];
                    }));

// Find the last element in B where the corresponding value in A is above the
// given threshold.
DEF_SINGLE_CSA_LOOP(single_csa_cond_load,
                    (for (unsigned i = 0; i < ITERATIONS; i++) {
                      if (A[i] > Threshold)
                        Result = B[i];
                    }));

// Find the last element in B where the corresponding value in C is below the
// given threshold and the corresponding in A is above the threshold.
DEF_SINGLE_CSA_LOOP(single_csa_nested_cond_load,
                    (for (unsigned i = 0; i < ITERATIONS; i++) {
                      if (C[i] < Threshold)
                        if (A[i] > Threshold)
                          Result = B[i];
                    }));

// Find the last element in A above the given threshold, and use it to perform
// some arith (that may need masking).
DEF_SINGLE_CSA_LOOP(csa_with_cond_arith,
                    (for (unsigned i = 0; i < ITERATIONS; i++) {
                      if (B[i] > Threshold)
                        Result = (A[i] * 13) / B[i];
                    }));

// Find the last element in A above the given threshold (+ some arith).
DEF_SINGLE_CSA_LOOP(csa_with_in_loop_arith,
                    (for (unsigned i = 0; i < ITERATIONS; i++) {
                      // Do some work to make the difference noticeable
                      C[i] = A[i] * 13 + B[i] * 5;
                      if (A[i] > Threshold)
                        Result = A[i];
                    }));

// Find the last elements in A, B, and C above the given threshold.
DEF_CSA_LOOP(
    multi_csa_only,
    INIT_BLOCK(
        // Pick a default value that's out of range of the uniform
        // distribution created for 'A', 'B', and 'C' in init_data below.
        T ResultA = 101; T ResultB = 101; T ResultC = 101;),
    (for (unsigned i = 0; i < ITERATIONS; i++) {
      if (A[i] > Threshold)
        ResultA = A[i];
      if (B[i] > Threshold)
        ResultB = B[i];
      if (C[i] > Threshold)
        ResultC = C[i];
    }),
    EXIT_BLOCK({ return ResultA ^ ResultB ^ ResultC; }));

// Find the last elements in A, B, and C above the given threshold. Sets the
// result to `N / the element`, which is UB if the element is zero.
DEF_CSA_LOOP(
    multi_csa_with_cond_arith,
    INIT_BLOCK(
        // Pick a default value that's out of range of the uniform
        // distribution created for 'A', 'B', and 'C' in init_data below.
        T ResultA = 101; T ResultB = 101; T ResultC = 101;),
    (for (unsigned i = 0; i < ITERATIONS; i++) {
      if (A[i] > Threshold)
        ResultA = 7 / A[i];
      if (B[i] > Threshold)
        ResultB = 4 / B[i];
      if (C[i] > Threshold)
        ResultC = 10 / C[i];
    }),
    EXIT_BLOCK({ return ResultA ^ ResultB ^ ResultC; }));

// Add benchmarks with and without auto-vectorization
#define ADD_BENCHMARK(ty, threshold)                                           \
  BENCHMARK_CASE(single_csa_only, ty, threshold)                               \
  BENCHMARK_CASE(multi_csa_only, ty, threshold)                                \
  BENCHMARK_CASE(csa_with_in_loop_arith, ty, threshold)                        \
  BENCHMARK_CASE(single_csa_cond_load, ty, threshold)                          \
  BENCHMARK_CASE(single_csa_nested_cond_load, ty, threshold)                   \
  BENCHMARK_CASE(csa_with_cond_arith, ty, threshold)                           \
  BENCHMARK_CASE(multi_csa_with_cond_arith, ty, threshold)

ADD_BENCHMARK(int32_t, 75);
ADD_BENCHMARK(uint8_t, 90);
ADD_BENCHMARK(int64_t, 60);
