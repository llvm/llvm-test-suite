# Auto-generated: one add_subdirectory() per riken F2008 test directory,
# plus the riken_add_f2008_tests() helper most of them call below
# instead of repeating the same handful of lines around
# llvm_singlesource() - see Fortran/riken/README.md.
#
# `_cNNN` (negative/error-case) sources aren't included in this PR at
# all (see README.md's "Error-case (`_cNNN`) tests" section), but this
# still defensively filters out any `_cNNN.f90`-pattern file name in
# case some reappear later.
function(riken_add_f2008_tests)
  cmake_parse_arguments(RIKEN "" "" "EXCLUDE" ${ARGN})

  file(GLOB _sources *.f90)
  list(FILTER _sources EXCLUDE REGEX "_c[0-9]+\\.f90$")
  foreach(_excl ${RIKEN_EXCLUDE})
    list(REMOVE_ITEM _sources ${CMAKE_CURRENT_SOURCE_DIR}/${_excl})
  endforeach()

  if(NOT _sources)
    return()
  endif()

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

  set(_sources ${_sources} PARENT_SCOPE)
endfunction()

add_subdirectory(01_submodule)
add_subdirectory(03_doConcurrent)
add_subdirectory(04_contiguousAttribute)
add_subdirectory(05_simplyContiguous)
add_subdirectory(06_maximumRank)
add_subdirectory(07_longInt)
add_subdirectory(08_recursiveAlloc)
add_subdirectory(09_impliedShape)
add_subdirectory(10_pointerInitialization)
add_subdirectory(11_dataStmtRelax)
add_subdirectory(12_kindOfForallIndex)
add_subdirectory(13_typeStatementForIntrinsicTypes)
add_subdirectory(14_typeBoundProc)
add_subdirectory(15_omitAllocComp)
add_subdirectory(16_allocShapeCopy)
add_subdirectory(17_polymorphicAlloc)
add_subdirectory(18_complexReIm)
add_subdirectory(19_pointerFunc)
add_subdirectory(20_elementalDummyArgs)
add_subdirectory(21_newunit)
add_subdirectory(22_g0EditDescriptor)
add_subdirectory(23_unlimitedFormatItem)
add_subdirectory(24_recursiveInputOutput)
add_subdirectory(25_blockConstruct)
add_subdirectory(26_exitExt)
add_subdirectory(27_stopExt)
add_subdirectory(28_IntrinsicProcMod)
add_subdirectory(29_saveModData)
add_subdirectory(30_emptyContainsSection)
add_subdirectory(31_endStatement)
add_subdirectory(32_internalProcedure)
add_subdirectory(33_absentDummyArgument)
add_subdirectory(34_pointerDummyArguments)
add_subdirectory(35_genericResolution)
add_subdirectory(36_pureProcExt)
add_subdirectory(38_semicolonAtLineStart)
