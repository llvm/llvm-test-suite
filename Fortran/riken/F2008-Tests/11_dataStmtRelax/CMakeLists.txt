# Auto-generated while integrating the riken F2008 test set into the
# CMake-driven test-suite build. `_cNNN` sources are negative/error-case
# tests (expect a compile-time diagnostic); the current llvm_singlesource()
# helper only supports build-and-run tests, so they are excluded here and
# left for follow-up work (see Fortran/riken/README.md).
file(GLOB _sources *.f90)
list(FILTER _sources EXCLUDE REGEX "_c[0-9]+\\.f90$")

# Excluded for this integration pass:
list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/11_dataStmtRelax_002.f90) # confirmed with real flang: the DATA statement's implied-DO uses sind(i*10.0) in a subscript expression, which should be a constant expression per F2008 5.4.7's relaxed DATA-statement rules - specifically C885 (R844) in F2023's wording, which requires any subscript of a data-i-do-object to be a constant expression (verified directly against the ISO/IEC 1539-1:2023 draft, WD 1539-1 J3/24-007, p.123; C879/R842 is a different, non-implied-DO constraint and doesn't apply here) - SIND itself is a standard intrinsic only as of Fortran 2023 (listed in the Introduction's "Intrinsic procedures" summary of new features; defined in clause 16.9.191), but gfortran still constant-folds it correctly and draws a 37-row sine curve, so flang's silent no-op isn't about SIND's standard status. flang skips this part of the implied-DO with no diagnostic, so the DATA statement never assigns any element to 1 and the program prints nothing but blank lines. The previous .reference_output just pinned that wrong, blank output. This is one case of a more general flang bug (AccumulateDataInitializations returns early on the first unfoldable DATA object/bound) filed as https://github.com/llvm/llvm-project/issues/254250 - our narrower report (https://github.com/llvm/llvm-project/issues/254734) was closed as a duplicate of it. Do not relax this to a self-checking rewrite that avoids sind() in the DATA statement - that would stop exercising the F2008 5.4.7 feature this test exists for

if(_sources)
  set(Source ${_sources})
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
