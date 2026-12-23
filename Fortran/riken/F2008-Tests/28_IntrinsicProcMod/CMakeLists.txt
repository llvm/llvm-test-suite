# Auto-generated while integrating the riken F2008 test set into the
# CMake-driven test-suite build. `_cNNN` sources are negative/error-case
# tests (expect a compile-time diagnostic); the current llvm_singlesource()
# helper only supports build-and-run tests, so they are excluded here and
# left for follow-up work (see Fortran/riken/README.md).
file(GLOB _sources *.f90)
list(FILTER _sources EXCLUDE REGEX "_c[0-9]+\\.f90$")

# Excluded for this integration pass:
list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_executeCommandLine_001.f90) # checks side-effect files via `ls`, not just stdout; needs custom verify
list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_executeCommandLine_002.f90) # checks side-effect files via `ls`, not just stdout; needs custom verify
list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_addModProc_001.f90) # asserts COMPILER_OPTIONS()/COMPILER_VERSION() text, which is inherently tied to the exact compiler invocation and not portable across builds
if(APPLE)
  list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_bessel_001.f90) # confirmed with real flang: link fails with undefined symbols _j0f/_j1f/_jnf/_y0f. flang's BESSEL_* runtime for REAL(4) calls single-precision libm entry points (the glibc `*f` variants) that do not exist in macOS's libm/libSystem. This is a macOS-specific runtime gap (see llvm/llvm-project#240694); builds and matches on Linux x86_64 with real flang, so only excluded here on Apple platforms
endif()

if(NOT RIKEN_HAS_REAL128)
  list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_constants_002.f90) # requires REAL128, not supported by this compiler/platform
  list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_selectedRealKind_001.f90) # SELECTED_REAL_KIND(33, 4931) only returns 16 when a quad-precision real kind exists; otherwise it returns -3
  list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/28_ieeeSelectedRealKind_001.f90) # same as 28_selectedRealKind_001, for IEEE_SELECTED_REAL_KIND(33, 4931)
endif()

if(_sources)
  set(Source ${_sources})
  # 28_bessel_001.f90 prints BESSEL_* results to 16 decimal places; the
  # last digit can differ by one ulp across compilers/architectures
  # (e.g. observed between flang on x86_64 and gfortran on aarch64
  # Linux). Apply a tight relative tolerance directory-wide via fpcmp
  # rather than an exact diff, matching the pattern already used in
  # Fortran/UnitTests/fcvs21_f95 and Fortran/SNAP.
  set(FP_TOLERANCE 1.0e-15)
  llvm_singlesource()

  # Several riken test files reuse the same module name as a sibling
  # test in this directory (e.g. `module m`). llvm_singlesource() builds
  # every source in this directory's shared CMAKE_CURRENT_BINARY_DIR, so
  # without this, parallel builds race on the same .mod file. Give each
  # target its own module directory, mirroring gfortran_make_working_dir()
  # in Fortran/gfortran/CMakeLists.txt.
  foreach(_src ${_sources})
    get_filename_component(_name ${_src} NAME_WE)
    file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${_name}.mod_dir)
    set_target_properties(${_name} PROPERTIES
      Fortran_MODULE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/${_name}.mod_dir)
  endforeach()

  file(COPY lit.local.cfg DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")
endif()
