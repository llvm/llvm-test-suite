# Copy these files to the build directory so that the tests can be run even
# without the source directory.
configure_file(test_not.py test_not.py
  COPYONLY)
configure_file(test_maxrss.py test_maxrss.py
  COPYONLY)
configure_file(test_compile_time_lists.py test_compile_time_lists.py
  COPYONLY)
configure_file(fpcmp-input1 fpcmp-input1
  COPYONLY)
configure_file(fpcmp-input2 fpcmp-input2
  COPYONLY)

llvm_test_executable_no_test(ret1 ret1.c NO_PGO)
add_dependencies(ret1 not)
llvm_test_run(EXECUTABLE "$<TARGET_FILE:not>" "$<TARGET_FILE:ret1>")
llvm_add_test_for_target(ret1)

llvm_test_executable_no_test(ret0 ret0.c NO_PGO)
add_dependencies(ret0 not)
llvm_test_run(EXECUTABLE "$<TARGET_FILE:not>" "$<TARGET_FILE:not>" "$<TARGET_FILE:ret0>")
llvm_add_test_for_target(ret0)

# Check that expected crashes are handled correctly.
llvm_test_executable_no_test(abrt abort.c NO_PGO)
add_dependencies(abrt not)
llvm_test_run(EXECUTABLE "$<TARGET_FILE:not>" "--crash" "$<TARGET_FILE:abrt>")
llvm_add_test_for_target(abrt)

# Check that not passes environment variables to the called executable.
find_package(Python COMPONENTS Interpreter)
llvm_test_executable_no_test(check_env check_env.c NO_PGO)
add_dependencies(check_env not)
llvm_test_run(EXECUTABLE ${Python_EXECUTABLE} "%b/test/test_not.py" "$<TARGET_FILE:not>" "$<TARGET_FILE:check_env>")
llvm_add_test_For_target(check_env)

# Check that timeit --report-maxrss reports a valid max RSS value.
# Not supported on z/OS.
if(TARGET timeit-target AND NOT CMAKE_SYSTEM_NAME MATCHES "OS390")
  llvm_test_executable_no_test(alloc_mem alloc_mem.c NO_PGO)
  add_dependencies(alloc_mem timeit-target)
  llvm_test_run(EXECUTABLE ${Python_EXECUTABLE} "%b/test/test_maxrss.py" "$<TARGET_FILE:timeit-target>" "$<TARGET_FILE:alloc_mem>")
  llvm_add_test_for_target(alloc_mem)
endif()

# Check that fpcmp can handle decimal numbers ending with a period correctly.
llvm_test_run(EXECUTABLE "$<TARGET_FILE:fpcmp-target>" "-a" "0.03" "-r" "0.03" "-i" "%b/test/fpcmp-input1" "%b/test/fpcmp-input2")
llvm_add_test_for_target(fpcmp-target)

# Check that the compile/link time path-list files read by compiletime.py are
# written at configure time and correctly reported by lit in an end-to-end run.
if(TEST_SUITE_COLLECT_COMPILE_TIME AND TEST_SUITE_COMPILE_TIME_LISTS AND TEST_SUITE_LIT)
  llvm_test_executable_no_test(compile_time_lists ret0.c NO_PGO)
  add_dependencies(compile_time_lists ret0)
  llvm_test_run(EXECUTABLE ${Python_EXECUTABLE} "%b/test/test_compile_time_lists.py"
                "${TEST_SUITE_LIT}"
                "%b/test/ret0.test"
                "ret0.c.o")
  llvm_add_test_for_target(compile_time_lists)
endif()
