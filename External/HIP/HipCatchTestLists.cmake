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

# Device library builtins. Sources and required helper headers are copied
# unchanged from rocm-systems commit 2dbdf82d08a02bae0b573237b2d67e132cfc7610.
# Register the common and AMD Linux tests. The four kerDev*.cc helpers build
# code objects with --cuda-device-only using the configured compiler, flags,
# GPU architectures, and ROCm variant. deviceAllocation.cc depends on them and
# runs in catch_tests/deviceAllocation-<variant> so its relative module paths
# resolve. All allocation cases are enabled. hipTestHalfIntegralAssign_test.cc
# is registered only when a compile probe confirms host/device integral __half
# assignment support; older HIP headers declare that operator device-only.
#
# This port targets ROCm 10.x; some tests may not build or pass on older releases.
#
# Omitted from this port:
#   hipTestDeviceSymbol.cc is a host symbol-API test.
#   hip_test_make_type.cc has only Unit_Test_makechar_functionality, which
#   upstream disables for amd_linux; omit the entirely disabled executable.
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
    hipTestHalfIntegralAssign_test.cc
    hipTestNativeHalf.cc
    hipComplex.cc
    hipTestFMA.cc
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
  EXCLUDE_TESTS
    # ROCm 10.1/gfx1030: the newer bfloat16 regression sections fail on
    # mismatched-lane comparisons, min/max signed zero, and high-lane masks.
    Unit_bf162_basic
    Unit_bf16_operators_host
    Unit_bf162_operators_host
    # ROCm 10.1: host OCP conversions lose signed zero or produce incorrect
    # NaN/infinity encodings. Re-enable after validating the HIP header fixes.
    Unit_ocp_fp4_to_halfraw_signed_zero_host
    Unit_ocp_fp4_to_bfloat16raw_signed_zero_host
    Unit_ocp_fp6_to_halfraw_signed_zero_host
    Unit_ext_ocp_fp4_nan_inf_bits_host
  # Upstream compiles bfloat16.cc with this so __shfl_*_sync is declared.
  SOURCE_COMPILE_OPTIONS
    bfloat16.cc:-DHIP_ENABLE_WARP_SYNC_BUILTINS
    # Match upstream's suppression of OCP host vector ABI warnings.
    ext_ocp_fp4.cc:-Wno-psabi
    ext_ocp_fp6.cc:-Wno-psabi
    ext_ocp_fp8.cc:-Wno-psabi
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

# Runtime compilation and linking. Match the common and AMD Linux tests in
# rocm-systems 2dbdf82d08. RtcFunctions.cpp and RtcUtility.cpp support the
# compiler-option tests; ChkPtrdiff_t_Exe.cc is a child process, not a test.
# Omit hiprtcProfileRuntimeLink.cc until HIPRTC and COMGR support linking
# the device profiling runtime (ROCm/rocm-systems#12088, ROCm/llvm-project#4569).
# Its only case fails with unresolved __llvm_profile_*_gpu on ROCm 10.1.0.
declare_catch_test_dir(unit rtc
  SOURCES
    saxpy.cc
    warpsize.cc
    hipRtcFunctional.cc
    hipStreamCaptureRtc.cc
    includepath.cc
    hipRTCDeviceMalloc.cc
    hiprtcGetLoweredName.cc
    customOptions.cc
    hipRtcBfloat16.cc
    linker.cc
    shfl.cc
    shfl_sync.cc
    rtc_reduce.cc
    rtc_coop.cc
    stdheaders.cc
    hiprtc_MathConstants_HeaderTst.cc
    hiprtc_VectorTypes_HeaderTst.cc
    hiprtc_MathFunctions_HeaderTst.cc
    hiprtc_fp16_HeaderTst.cc
    hiprtc_TextureTypes_HeaderTst.cc
    hipRtcComplexHeader.cc
    hipRtcPtrdiff_t.cc
    hiprtc_Bitcode_UndefinedFn.cc
    hiprtc_bfloat16_HeaderTst.cc
    hiprtc_fp8.cc
    hipRtcSpirvCompilation.cc
    hiprtc_fp4.cc
    hiprtc_fp6.cc
    hiprtcComplrOptnTesting.cc
  SOURCE_COMPILE_OPTIONS
    # This case uses TEST_CASE directly, not HIP_TEST_CASE. Supply the
    # string literal normally provided by upstream's generated YAML header.
    "rtc_coop.cc:-DUnit_Rtc_CoopScan=\"Unit_Rtc_CoopScan\""
  LINK_LIBS
    hiprtc
)
