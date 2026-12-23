riken_add_f2008_tests(EXCLUDE
  24_recursiveInputOutput_001.f90 # missing input2.dat fixture
  24_recursiveInputOutput_002.f90 # missing input2.dat fixture
  24_recursiveInputOutput_003.f90 # checks a file the program writes, not just stdout; needs custom verify
  24_recursiveInputOutput_004.f90 # checks a file the program writes, not just stdout; needs custom verify
  24_recursiveInputOutput_005.f90 # checks a file the program writes, not just stdout; needs custom verify
  24_recursiveInputOutput_006.f90 # checks a file the program writes, not just stdout; needs custom verify
)
