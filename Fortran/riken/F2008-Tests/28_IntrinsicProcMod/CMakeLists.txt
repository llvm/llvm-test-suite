set(_exclude
  28_executeCommandLine_001.f90 # checks side-effect files via `ls`, not just stdout; needs custom verify
  28_executeCommandLine_002.f90 # checks side-effect files via `ls`, not just stdout; needs custom verify
  28_addModProc_001.f90 # asserts COMPILER_OPTIONS()/COMPILER_VERSION() text, which is inherently tied to the exact compiler invocation and not portable across builds
)
if(APPLE)
  list(APPEND _exclude 28_bessel_001.f90) # confirmed with real flang: link fails with undefined symbols _j0f/_j1f/_jnf/_y0f. flang's BESSEL_* runtime for REAL(4) calls single-precision libm entry points (the glibc `*f` variants) that do not exist in macOS's libm/libSystem. This is a macOS-specific runtime gap (see llvm/llvm-project#240694); builds and matches on Linux x86_64 with real flang, so only excluded here on Apple platforms
endif()
if(NOT RIKEN_HAS_REAL128)
  list(APPEND _exclude
    28_constants_002.f90 # requires REAL128, not supported by this compiler/platform
    28_selectedRealKind_001.f90 # SELECTED_REAL_KIND(33, 4931) only returns 16 when a quad-precision real kind exists; otherwise it returns -3
    28_ieeeSelectedRealKind_001.f90 # same as 28_selectedRealKind_001, for IEEE_SELECTED_REAL_KIND(33, 4931)
  )
endif()

# 28_bessel_001.f90 prints BESSEL_* results to 16 decimal places; the
# last digit can differ by one ulp across compilers/architectures
# (e.g. observed between flang on x86_64 and gfortran on aarch64
# Linux). Apply a tight relative tolerance directory-wide via fpcmp
# rather than an exact diff, matching the pattern already used in
# Fortran/UnitTests/fcvs21_f95 and Fortran/SNAP.
set(FP_TOLERANCE 1.0e-15)
riken_add_f2008_tests(EXCLUDE ${_exclude})
