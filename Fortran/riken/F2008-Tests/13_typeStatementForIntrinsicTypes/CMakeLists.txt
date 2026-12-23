set(_exclude "")
if(NOT RIKEN_HAS_REAL128)
  list(APPEND _exclude 13_typeStatementForIntrinsicTypes_003.f90) # requires REAL128, not supported by this compiler/platform
endif()
riken_add_f2008_tests(EXCLUDE ${_exclude})
