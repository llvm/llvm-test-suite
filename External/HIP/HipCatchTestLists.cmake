# Test lists for the hip-tests directories under catch/, kept outside catch/ so
# that it stays a straight copy of upstream.
#
# SOURCES names the .cc files that build test executables. Upstream directories
# also hold .cc files that are not tests, such as sources fed to hiprtc as data.
# A directory without an entry here builds every .cc file it contains.
#
# EXCLUDE_TESTS names test cases to skip, normally the ones upstream disables
# for amd_linux in config/configs/unit/<subdir>.yaml. Upstream applies that
# YAML through ENABLE_YAML_TAGS, which this build does not use. Names must
# match exactly: Catch2 silently ignores one that matches nothing, so recheck
# the YAML on every sync. The name of a templated test case also covers every
# instance of it, which Catch2 registers as "<name> - <type>". A file whose
# test cases would all be excluded belongs out of SOURCES instead, because a
# run that selects no tests fails.
#
# LINK_LIBS names ROCm libraries the directory's tests need, matching the
# LINKER_LIBS of upstream's CMakeLists.txt, for example hiprtc. Each is linked
# from the ROCm installation of the variant being built.
#
# SOURCE_COMPILE_OPTIONS names extra compiler options for one source, as
# <source>:<option>. Upstream sets these with set_source_files_properties.

declare_catch_test_dir(unit compiler
  SOURCES
    hipClassKernel.cc
    hipSquare.cc
    hipSquareGenericTarget.cc
)

declare_catch_test_dir(unit device_memory
  SOURCES
    memcpy.cc
    memset.cc
  # Disabled for amd_linux (gfx94X failures) in upstream
  # config/configs/unit/device_memory.yaml
  EXCLUDE_TESTS
    Unit_Device_memcpy_Positive
  LINK_LIBS
    hiprtc
)

# Device math library: casting, intrinsics, half-precision, and math functions.
# 20 test files (10 hiprtc-free, 10 hiprtc-dependent); 23 negative-kernel .cc
# files and 25 .hh headers also live in the directory but are not in SOURCES.
# Disabled tests from upstream config/configs/unit/math.yaml (amd_linux).
declare_catch_test_dir(unit math
  SOURCES
    casting_double_funcs.cc
    casting_float_funcs.cc
    casting_half2_funcs.cc
    casting_half2int_funcs.cc
    casting_half_float_funcs.cc
    casting_int2half_funcs.cc
    casting_int_funcs.cc
    double_precision_intrinsics.cc
    half_precision_arithmetic.cc
    half_precision_comparison.cc
    half_precision_math.cc
    integer_intrinsics.cc
    log_funcs.cc
    misc_funcs.cc
    pow_funcs.cc
    remainder_and_rounding_funcs.cc
    root_funcs.cc
    single_precision_intrinsics.cc
    special_funcs.cc
    trig_funcs.cc
  EXCLUDE_TESTS
    Unit_Device_sinpi_Accuracy_Positive_double
    Unit_Device_cospi_Accuracy_Positive_double
    Unit_Device_sincospi_Accuracy_Positive_double
    Unit_Device_fma_Accuracy_Positive
    Unit_Device_fdim_Accuracy_Positive
    Unit_Device_remquo_Accuracy_Positive
    Unit_Device___fsqrt_rn_Accuracy_Positive
    Unit_Device___frsqrt_rn_Accuracy_Positive
    Unit_Device___expf_Accuracy_Positive
    Unit_Device___exp10f_Accuracy_Positive
    Unit_Device___log2f_Accuracy_Positive
    Unit_Device_ilogbf_Accuracy_Positive
    Unit_Device_ilogb_Accuracy_Positive
    Unit_Device___float2half_rd_Accuracy_Limited_Positive
    Unit_Device___float2half_ru_Accuracy_Limited_Positive
    Unit_Device___float2half_rz_Accuracy_Limited_Positive
  LINK_LIBS
    hiprtc
)

declare_catch_test_dir(unit launchBounds
  SOURCES
    launch_bounds.cc
  LINK_LIBS
    hiprtc
)

# Device library builtins. Upstream's common and AMD lists, which it builds for
# every AMD GPU. Left out of SOURCES:
#   hipTestDeviceSymbol.cc is a host symbol-API test.
#   kerDev*.cc are device inputs for code objects, not tests.
#   DynamicAllocas.cc is not in upstream's TEST_SRC.
#   AtomicAdd_*.cc, unsafeAtomicAdd_{RTC,Coherent,NonCoherent}.cc,
#   BuiltIns_fmax.cc, BuiltIns_fmin.cc, fp8_fnuz.cc and fp8_ocp.cc are built
#   upstream only for gfx90a, gfx942, gfx950 or gfx1200/gfx1201.
declare_catch_test_dir(unit deviceLib
  SOURCES
    deviceAllocation.cc
    floatMath.cc
    anyAll.cc
    ballot.cc
    clz.cc
    ffs.cc
    funnelshift.cc
    brev.cc
    popc.cc
    ldg.cc
    threadfence_system.cc
    syncthreadsand.cc
    syncthreadscount.cc
    syncthreadsor.cc
    Atomic_func.cc
    DoublePrecisionIntrinsics.cc
    DoublePrecisionMathDevice.cc
    DoublePrecisionMathHost.cc
    IntegerIntrinsics.cc
    SinglePrecisionIntrinsics.cc
    SinglePrecisionMathDevice.cc
    SinglePrecisionMathHost.cc
    SimpleAtomicsTest.cc
    hipTestAtomicAdd.cc
    hipStdComplex.cc
    hipTestClock.cc
    hip_trig.cc
    hipDeviceMemcpy.cc
    hipTestIncludeMath.cc
    hipTestDotFunctions.cc
    hipTestNew.cc
    hipThreadFence.cc
    hipTestDevice.cc
    hipTestDeviceLimit.cc
    hipTestDeviceDouble.cc
    hipTestHost.cc
    hadd.cc
    unsafeAtomicAddDevice.cc
    mbcnt.cc
    bitExtract.cc
    bitInsert.cc
    floatTM.cc
    hipMathFunctions.cc
    hmax_hmin.cc
    hipBfloat16.cc
    hipVectorTypesHost.cc
    hipVectorTypesDevice.cc
    hipTestHalf.cc
    hipTestHalfConstexpr.cc
    hipTestNativeHalf.cc
    hipComplex.cc
    hipTestFMA.cc
    hip_test_make_type.cc
    bfloat16.cc
    AtomicsWithRandomActiveLanesInWavefront.cc
    fp16_ops.cc
    fp8_host.cc
    fp8_e8m0.cc
    fp6_ocp.cc
    fp4_ocp.cc
    memcpy_async.cc
    bfloat16_atomic_test.cc
    fp16_atomic_test.cc
    ext_ocp_fp6.cc
    ext_ocp_fp8.cc
    ext_ocp_fp4.cc
  # Disabled for amd_linux in upstream config/configs/unit/deviceLib.yaml.
  EXCLUDE_TESTS
    Unit_Test_makechar_functionality
    # These cases need kerDev*.code inputs that this build does not generate.
    Unit_deviceAllocation_CodeObjects
    Unit_deviceAllocation_Malloc_MulCodeObj
    Unit_deviceAllocation_New_MulCodeObj
  # Upstream compiles bfloat16.cc with this so __shfl_*_sync is declared.
  SOURCE_COMPILE_OPTIONS
    bfloat16.cc:-DHIP_ENABLE_WARP_SYNC_BUILTINS
  LINK_LIBS
    hiprtc
)

# Kernel language features and ABI. Only the compiler files are vendored; the
# runtime launch API tests (hipConfigureCall, hipSetupArgument,
# hipExtDynDataPrefetch, hipExtLaunchKernelGGLBasic, hipGridLaunch,
# hipLaunchKernelEx) and the gfx1250/gfx1251-only hipKernelStackSize stay
# upstream. The two test cases upstream disables for amd_linux are in those
# files, so nothing is excluded here.
# Upstream also builds hipLaunchParmFunctor.cc with -DKERNEL_ARG_PREFETCH
# -mllvm -amdgpu-kernarg-preload-count=16 for a kernel-argument preload test;
# that additional build of the same source is not registered here.
declare_catch_test_dir(unit kernel
  SOURCES
    hipAutoThreadIdx.cc
    hipBlockDim3DValidation.cc
    hipDynamicShared.cc
    hipDynamicShared2.cc
    hipEmptyKernel.cc
    hipLanguageExtensions.cc
    hipLaunchBounds.cc
    hipLaunchBoundsBasic.cc
    hipLaunchParm.cc
    hipLaunchParmFunctor.cc
    hipMemFaultStackAllocation.cc
    hipPrintfKernel.cc
    hipTestConstant.cc
    hipTestGlobalVariable.cc
    hipTestMemKernel.cc
    hipTestUserSgprIncrease.cc
)
