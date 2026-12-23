riken_add_f2008_tests()

if(CMAKE_Fortran_COMPILER_ID STREQUAL "GNU")
  foreach(_src ${_sources})
    get_filename_component(_name ${_src} NAME_WE)
    target_compile_options(${_name} PRIVATE -fno-backtrace)
  endforeach()
endif()
