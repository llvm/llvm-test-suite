# Fortran Test (F2008)

## Overview
This directory contains RIKEN's Fortran conformance tests (mainly F2008
features). They are wired into the test-suite's normal CMake + lit build,
the same way as `Fortran/cray` and `Fortran/UnitTests`: each test source
file is compiled at build time with `CMAKE_Fortran_COMPILER`, run at test
time, and its combined stdout/stderr is compared against a
`.reference_output` file.

---

## Origin
This test set is derived from
[RIKEN-RCCS/Fortran_tests](https://github.com/RIKEN-RCCS/Fortran_tests)
(`F2008-Tests/`), a standalone lit/FileCheck-based suite that checks both
flang and gfortran. It is not a mirror of that repository: the tests have
been adapted to the test-suite's CMake + `.reference_output` model and to a
single compiler (`CMAKE_Fortran_COMPILER`), and some of them are excluded or
gated here (see Status below). The two are maintained separately, and
changes are carried over by hand when they are relevant here.

- Based on commit `7acf3bb631eb56c34359833273d8cb706e5ff7e9` of
  RIKEN-RCCS/Fortran_tests.
- Fixes from its
  [PR #3](https://github.com/RIKEN-RCCS/Fortran_tests/pull/3) (merge commit
  `3a97df2faa073d856d7ad20afafb2515e535d104`) have since been incorporated.

Beyond that one-time import and the `! RUN:`/`! CHECK:` stripping
described below, a handful of `_NNN` sources have local-only
test-content edits not present in RIKEN-RCCS/Fortran_tests:
- `25_blockConstruct_001.f90` / `_007.f90`: dropped a `print` of an
  uninitialized local array before any assignment to it (an
  undefined-behavior read whose printed value happened to match
  `.reference_output` by luck); `.reference_output` updated to match.
- `25_blockConstruct_011.f90` / `_012.f90`: gave each test its own
  `data.bin`-equivalent filename instead of sharing one, since
  `llvm_singlesource()` builds every target in a directory into the
  same shared `CMAKE_CURRENT_BINARY_DIR` (also each test's `WORKDIR`),
  so the two tests' original `open(..., file="data.bin", ...)` calls
  raced under parallel `lit` runs.
- `25_blockConstruct_002.f90` / `_003.f90` / `_005.f90` / `_006.f90` and
  `35_genericResolution_005.f90`: see "Other test-content fixes found
  in PR review" and "Previously reported as flang issues, now fixed as
  test bugs" below.

`_NNN` sources have their `! RUN:`/`! CHECK:` lines removed (the expected
output lives in `.reference_output` instead), so a change to `CHECK`
lines in the original repository has to be translated into the
`.reference_output` file rather than applied as is. The `_NNN` sources
excluded from the build (see Status below) have only their `! RUN:`
lines removed; their `! CHECK:` lines are kept as the record of the
expected output until they are wired up.

**Whenever a source's enabled/excluded status changes, its `! CHECK:`
lines have to change with it** - this was gotten wrong four times in
this PR, two caught in review and two more found by then auditing
every other source for the same mistake: `11_dataStmtRelax_002.f90`'s
`! CHECK:` lines were left stripped after it got excluded (restored -
excluded sources keep them); `28_bitProcesssing_007.f90`'s,
`28_constants_003.f90`'s, and `35_genericResolution_005.f90`'s were
left in place after each got re-enabled (removed - enabled sources
don't keep them). Concretely:
- Disabling a source (adding it to a `list(REMOVE_ITEM ...)`): restore
  its `! CHECK:` lines (and delete its `.reference_output`, if it has
  one) - don't just delete the `.reference_output` and leave the
  source with neither.
- Enabling a source (removing it from a `list(REMOVE_ITEM ...)`):
  remove its `! CHECK:` lines (and add a `.reference_output`, if it
  doesn't have one yet) - don't just add the `.reference_output` and
  leave the old `! CHECK:` lines sitting below it.
- Either way, grep the file for `! CHECK` after the change and check
  the result matches which state you just put it in.

(Separately, that audit also found `28_addModProc_002.f90` and
`28_findloc_002.f90` still had a few `! CHECK=NEXT:` lines - note the
`=` instead of `-`, so FileCheck never treated these as real
directives even upstream, meaning those two tests were only ever
checking their first printed line there and silently skipping the
rest. Fixed the typo upstream (RIKEN-RCCS/Fortran_tests commit
`d51faca`, verified with FileCheck against real flang output that all
lines are now actually matched) and removed the leftover lines here,
same as the other now-enabled sources above.)

`_cNNN` sources (negative/error tests - see Naming convention below)
are not included in this PR at all; see "Error-case (`_cNNN`) tests:
prior art and future plan" below for why, and for where to get them
back when someone picks up that work.

## Directory Structure
```
F2008-Tests/
├── CMakeLists.txt                     # add_subdirectory() for every test dir below
├── 06_maximumRank/
│   ├── CMakeLists.txt                 # llvm_singlesource() for this dir
│   ├── lit.local.cfg                  # traditional_output/single_source flags
│   ├── 06_maximumRank_001.f90         # _NNN: normal test case
│   ├── 06_maximumRank_001.reference_output
│   └── ...
└── ...
```
(`_cNNN` sources, e.g. `06_maximumRank_c001.f90`, would sit alongside the
`_NNN` sources above per the naming convention below, but none are
currently present in this directory tree - see "Error-case (`_cNNN`)
tests" below.)

## Naming convention
- `_NNN` (e.g. `_001.f90`): a normal test that is expected to build and run
  successfully; its expected combined stdout+stderr (plus the process exit
  status, as `exit N`) is recorded in the matching `.reference_output` file.
- `_cNNN` (e.g. `_c001.f90`): a negative/error test that is expected to fail
  to compile. **None of these 221 sources are included in this PR** (not
  just excluded from the build, as `_NNN` sources are when needed - the
  files themselves aren't here), because `llvm_singlesource()` only
  supports build-and-run tests, so they'd do nothing but add to the diff
  while contributing no coverage. See "Error-case (`_cNNN`) tests: prior
  art and future plan" below for how this should be wired up (and the
  files brought back from RIKEN-RCCS/Fortran_tests) when someone picks
  it up.

## Status
This has now been validated end-to-end against both gfortran and a real
`flang` (Homebrew flang 22.1.8, arm64 macOS; re-run with Homebrew flang
23.1.4 after incorporating RIKEN-RCCS/Fortran_tests PR #3; re-verified
2026-12-17 against both a from-source git-main build, commit `83144b1`,
and Homebrew flang 23.1.7): 179 of the 194
`_NNN` sources build, run, and produce stable output matching their
`.reference_output` with `CMAKE_Fortran_COMPILER=flang`. The remaining 15 are excluded (see the
`list(REMOVE_ITEM ...)` / `if(NOT RIKEN_HAS_REAL128)` lines with comments in
the affected `CMakeLists.txt`), for the reasons below.

### Confirmed real flang gap (filed upstream, left disabled)
This was re-tested directly against flang, not just inferred from
gfortran, so it's a real finding rather than an open question, and is
tracked as an llvm-project issue rather than just noted here:
- `11_dataStmtRelax_002.f90`: the `DATA` statement's implied-DO uses
  `sind(i*10.0)` in a subscript expression, which should be a constant
  expression under F2008 5.4.7's relaxed DATA-statement rules -
  specifically C885 (R844) in F2023's wording, which requires any
  subscript of a `data-i-do-object` to be a constant expression
  (verified directly against the ISO/IEC 1539-1:2023 draft, WD 1539-1
  J3/24-007, p.123; C879/R842 is a different, non-implied-DO constraint
  and doesn't apply here). `SIND` itself is a standard intrinsic only
  as of Fortran 2023 (listed in the Introduction's "Intrinsic
  procedures" summary of new features; defined in clause 16.9.191), but
  gfortran still constant-folds it correctly, producing a 37-row ASCII
  sine curve, so flang's behavior below isn't really about `SIND`'s
  standard status. flang instead
  silently no-ops that part of the implied-DO with no diagnostic, so the
  `DATA` statement never assigns any element to `1` and the program
  prints nothing but blank lines. The previous `.reference_output` had
  simply pinned that wrong, blank output as if it were correct - the
  test was "passing" without checking anything. This was specifically a
  mistake in this integration, not in the original test: RIKEN-RCCS/
  Fortran_tests' own `! CHECK:` lines for this file correctly expect 37
  lines of a single `*` each (the real sine curve, matching gfortran),
  so whoever captured this file's `.reference_output` when wiring it
  into CMake must have done so by running the already-buggy flang
  binary directly rather than translating those `! CHECK:` lines - the
  same mistake the `27_stopExt_004.reference_output` note below warns
  about, just for a different reason. Those `! CHECK:` lines have since
  been restored in the source (matching the "excluded `_NNN` sources
  keep their `! CHECK:` lines" convention in the Naming convention
  section above). Disabled rather than rewritten to avoid `sind()` in
  the `DATA` statement, since doing that would stop exercising the
  F2008 5.4.7 feature this test exists for. This turned out to be one
  case of a more general flang bug - `AccumulateDataInitializations`
  returns early on the first `DATA` object/bound it can't fold, instead
  of diagnosing it - filed upstream as
  [llvm/llvm-project#254250](https://github.com/llvm/llvm-project/issues/254250);
  our narrower report,
  [llvm/llvm-project#254734](https://github.com/llvm/llvm-project/issues/254734),
  was closed as a duplicate of it.

### Platform-specific (not expected to reproduce on Linux)
- `28_bessel_001.f90`: link fails with undefined symbols `_j0f`/`_j1f`/
  `_jnf`/`_y0f`. flang's `BESSEL_*` runtime for `REAL(4)` arguments calls the
  single-precision (`*f`-suffixed) libm entry points, which exist in glibc
  but not in macOS's libm/libSystem (see
  [llvm/llvm-project#240694](https://github.com/llvm/llvm-project/issues/240694)).
  The exclusion in `CMakeLists.txt` is guarded by `if(APPLE)`, so this
  test builds automatically on non-Apple platforms. Verified 2026-12-22
  on x86_64 Linux (Ubuntu 24.04) with flang 23.1.7 built from source
  (`llvmorg-23.1.7`, commit `6532c21`): it links (against glibc's
  `jnf`/`y0f`), and its output under `llvm-lit` matches the test's
  original `CHECK` lines; that captured output is now its
  `.reference_output`. This test prints `BESSEL_*` results to 16
  decimal places, and the last digit of some values can differ by one
  ulp across compilers/architectures (observed between flang on x86_64
  and gfortran on aarch64 Linux); `28_IntrinsicProcMod/CMakeLists.txt`
  now sets `FP_TOLERANCE 1.0e-15` directory-wide before calling
  `llvm_singlesource()` (same mechanism already used in
  `Fortran/UnitTests/fcvs21_f95` and `Fortran/SNAP`) so `fpcmp` applies
  a tight relative tolerance there instead of an exact diff; verified
  this doesn't mask anything - all other tests in the directory still
  match their `.reference_output` exactly.
- `13_typeStatementForIntrinsicTypes_003.f90` / `28_constants_002.f90`: need
  `REAL(16)`/`REAL128`, which the flang builds used on arm64 macOS do not
  support. `28_selectedRealKind_001.f90` /
  `28_ieeeSelectedRealKind_001.f90` are in the same group: their
  `(33, 4931)` case returns `16` only when a quad-precision kind exists
  (flang returns `-3` on arm64 macOS). All four are gated behind the
  `RIKEN_HAS_REAL128` CMake cache variable (probed once in
  `Fortran/riken/CMakeLists.txt` via `CheckFortranSourceCompiles`), so they
  build automatically wherever the configured compiler does support it.
  Verified 2026-12-21 on x86_64 Linux (Ubuntu 24.04) with flang 23.1.7
  built from source (`llvmorg-23.1.7`, commit `6532c21`):
  `RIKEN_HAS_REAL128` probes true, and all four build and match their
  `.reference_output` under `llvm-lit`, including `16` for the
  `(33, 4931)` case. Note that a from-source flang on x86_64 only enables
  `REAL(16)` when configured with
  `-DFLANG_RUNTIME_F128_MATH_LIB=libquadmath`; without it, the four tests
  are excluded there too.

### Previously reported as a flang issue, now fixed upstream
- `28_constants_003.f90`: previously, referencing `iso_fortran_env`'s
  `CHARACTER_KINDS` array failed to link with an undefined symbol for
  `__QMiso_fortran_envECcharacter_kinds` on flang 23.1.4. Re-verified
  2026-12-17: links and runs cleanly, printing `character_kinds: OK`
  (confirmed stable across 10 runs both directly and through lit's
  `timeit-target` wrapper), on both a from-source git-main build (commit
  `83144b1`) and Homebrew flang 23.1.7. Fixed upstream somewhere between
  23.1.4 and 23.1.7; re-enabled in `CMakeLists.txt`.

### Previously reported as flang issues, now fixed as test bugs
- `35_genericResolution_005.f90`: previously filed as
  [llvm/llvm-project#253580](https://github.com/llvm/llvm-project/issues/253580)
  on the theory that flang and gfortran both rejecting this generic
  (distinguished only by `ALLOCATABLE` vs. `POINTER`) might be a shared
  conformance gap. [Comment on that
  issue](https://github.com/llvm/llvm-project/issues/253580#issuecomment-7821326543)
  (2026-12-17) identified the actual rule: F2008 12.4.3.4.5 p3 made
  `ALLOCATABLE`/`POINTER` unconditionally distinguishable as first
  published, but Interpretation F08/0001 (F2008 Corrigendum 1; see F2023
  15.4.3.4.5 p3) added "and not the `INTENT(IN)` attribute" - because an
  `INTENT(IN)` `POINTER` dummy also accepts a non-pointer `TARGET` actual
  (F2023 15.5.2.8 p2), so `func_b`'s `POINTER, INTENT(IN)` dummy and
  `func_a`'s `ALLOCATABLE, INTENT(IN)` dummy really can both match the
  same actual argument. The rejection by flang, gfortran, NAG, and ifx is
  correct per the corrected text; the test predated Corrigendum 1. Fixed
  by dropping `INTENT(IN)` from `func_b`'s dummy (making it a plain
  `POINTER` dummy, which remains distinguishable from `func_a`'s
  `ALLOCATABLE, INTENT(IN)` under the amended rule); verified to compile
  and run correctly on a from-source git-main flang build, Homebrew flang
  23.1.7, and gfortran. Re-enabled in `CMakeLists.txt`. Issue #253580 has
  been closed.
- `28_bitProcesssing_007.f90`: filed as
  [llvm/llvm-project#253579](https://github.com/llvm/llvm-project/issues/253579)
  - originally reported here as flang reading uninitialized memory,
  then corrected to flang silently treating an out-of-range shift as
  poison instead of diagnosing it (see the commit history of this
  README for that correction; this section no longer covers it, since
  it's the only entry left here now). Separately from that diagnostic
  gap, the test itself had a bug: its `maskl(i64, int32)` call reused
  `i64` from the previous line's `maskl(i64, int64)` call (`i64 = 60`),
  which is valid for a 64-bit result but out of range for the 32-bit
  result this line asks for. Changed that one assignment to `i64 = 28`
  (in range; `MASKL(28, int32)` is still `-16` - the leftmost 28 of 32
  bits set - so the expected value is unchanged, though
  `.reference_output` itself is new in this revision, since this test
  was previously excluded and had none). Re-enabled in
  `CMakeLists.txt`; verified stable across 30 runs (direct shell and
  through lit's `timeit-target` wrapper, in both cases where `I=60`
  had been unstable). flang's missing diagnostic for a genuinely
  out-of-range constant is still real, so #253579 stays open for that.

RIKEN-RCCS/Fortran_tests PR #3 showed that two entries this README used to
list as "confirmed flang issues" were actually defects in the tests
themselves:
- `01_submodule_001.f90`: the submodule definitions of `second`/`third`
  lacked the `module` prefix (F2008 11.2.3, 12.6.2.5), so they did not
  implement the separate module procedures declared in the interface.
  flang's link error was correct; gfortran accepts it as an extension. With
  the fix, the test passes on flang and is enabled again.
- `28_selectedRealKind_001.f90` / `28_ieeeSelectedRealKind_001.f90`: the
  zero-argument call breaks the "at least one argument shall be present"
  rule (F2008 13.7.147 / 14.11.18), so flang was right to reject it. That
  case has moved to the new negative tests `28_selectedRealKind_c005.f90` /
  `28_ieeeSelectedRealKind_c005.f90`.

PR #3 also deleted `28_storageSize_c002.f90`, which required a segfault for
a case whose behavior the standard leaves unspecified, and fixed
`FLANG:`/`GFORT:` lines in `28_bitProcesssing_c005/c006/c009.f90`. Its
`07_longInt_002.f90` change only touched a `CHECK` line, which this
integration had already stripped, so nothing needed to change here.

### Other test-content fixes found in PR review
- `25_blockConstruct_002/003/005/006.f90`: each has a `real, save`
  array (`b`, and also `c` in `_005` / a shadowing inner `b` in `_006`)
  that is printed (`"...:before ="`) before any assignment on the
  procedure's/block's first entry, with no explicit initializer - the
  same class of bug already fixed for `25_blockConstruct_001.f90` /
  `25_blockConstruct_007.f90`. Unlike those two, the arrays here persist
  across calls via `SAVE` and the *second*-call "before" print is
  meaningful (it demonstrates the value survived from the first call),
  so instead of deleting the prints, each array now has an explicit
  `= 0.0` initializer; this keeps the existing `.reference_output`
  files unchanged (their first-call "before" line was already all
  zeros) while making that value well-defined instead of an
  uninitialized-memory read.
- `38_semicolonAtLineStart_001.f90`: a line consisting of just `;` (or
  starting with it) is only a legal continuation line, not a freestanding
  one, per Interpretation F08/0127 (F2008 Corrigendum 4) - flang warns
  about this under `-pedantic`. Added a trailing `&` to the preceding
  line in both cases so the `;` lines are proper continuations; output
  is unchanged and the `-pedantic` warning is gone.
- `23_unlimitedFormatItem_007/009.f90` and `29_saveModData_002.f90`: the
  `WRITE` statements had an extra comma between the parenthesized
  io-control-spec-list and the output-item-list (e.g.
  `write(*, 100), x, rarray`), which isn't standard syntax - WRITE,
  unlike `PRINT`, doesn't take a comma there. Removed it; output is
  unchanged.

### Structural gaps (not compiler-specific)
- `24_recursiveInputOutput_001/002.f90`: reference a fixture file
  (`input2.dat`) that is missing from the checked-in test data.
- `24_recursiveInputOutput_003/004/005/006.f90` and
  `28_executeCommandLine_001/002.f90`: verify a side-effect file the program
  writes (or its existence), not just stdout; this needs a custom
  `llvm_test_verify()` step beyond what `llvm_singlesource()` provides.
  The `! RUN:` lines that described those checks (e.g.
  `FileCheck --input-file=data3.txt ... -check-prefix=EXE` or
  `ls test-001.txt`) have been removed from these sources along with the
  `gfortran` invocations; the original lines are in the same files at
  commit `7acf3bb` of RIKEN-RCCS/Fortran_tests.
- `28_addModProc_001.f90`: asserts the text of `COMPILER_OPTIONS()` /
  `COMPILER_VERSION()`, which is inherently tied to the exact compiler
  invocation used to build it and isn't a portable, pinnable expectation.
- `_cNNN` sources (221 files, not included in this PR at all): negative/
  error tests expecting a compile-time diagnostic; `llvm_singlesource()`
  only supports build-and-run tests (see the Naming convention section
  above, and the dedicated section below).

Separately, `27_stopExt`'s `CMakeLists.txt` conditionally adds
`-fno-backtrace` (only for `CMAKE_Fortran_COMPILER_ID STREQUAL "GNU"`)
because gfortran's runtime prints a non-deterministic address backtrace on
`ERROR STOP` unless told not to; flang has no such behavior so this does not
affect a real flang build. All 5 `27_stopExt` `_NNN` tests are confirmed
passing against real flang under `llvm-lit` (see the `NO_STOP_MESSAGE` note
below - that's the environment they need to pass in).

`27_stopExt_004.reference_output` needed a fix after it was independently
verified end-to-end via `llvm-lit`: `Fortran/lit.local.cfg` sets
`config.environment["NO_STOP_MESSAGE"] = "1"` for everything under
`Fortran/` (see `Fortran/Readme.txt` for the rationale), and flang's runtime
only honors that variable for a plain `STOP '<character message>'` - it
drops the `Fortran STOP: ` prefix in that one case, but still prints it for
`STOP <integer code>` and for `ERROR STOP` (character or integer). The
original reference_output for `27_stopExt_004.f90` (`stop msg` with a
character stop-code) was captured by running the built binary directly,
bypassing lit's environment, so it recorded `Fortran STOP: Err999` instead
of the `Err999` that actually appears once `NO_STOP_MESSAGE=1` is in effect.
The other four `27_stopExt` tests (`_001`/`_002`: integer `STOP`; `_003`:
integer `ERROR STOP`; `_005`: character `ERROR STOP`) are unaffected, since
`NO_STOP_MESSAGE` doesn't change their output. Lesson: for anything that
touches `STOP`/`ERROR STOP` message text, generate and verify
`.reference_output` by actually running the test through `llvm-lit`, not by
executing the built binary standalone - the lit environment (here,
`NO_STOP_MESSAGE`) can change the output.

Also worth noting: `22_g0EditDescriptor_001.reference_output` was originally
hand-transcribed from the test's `! FLANG:`-prefixed `CHECK` comments (see
below), but running it against real flang turned up one place where that
transcription (i.e. the original test author's own assumption about flang's
behavior) didn't match reality - `nan(f0.0)` actually prints `NaN` on this
flang, not empty. The `.reference_output` now reflects the real, verified
flang output.

### Error-case (`_cNNN`) tests: prior art and future plan
Per review feedback on llvm/llvm-test-suite#471 (the 221 `_cNNN` sources
were adding a third of that PR's diff while being completely inert -
`llvm_singlesource()` never builds them, so they contributed no
coverage), this PR doesn't carry the `_cNNN` source files at all; they
aren't just build-excluded the way some `_NNN` sources are. They're
still available at commit `7acf3bb` of RIKEN-RCCS/Fortran_tests (with
RIKEN-RCCS/Fortran_tests#3's fixes layered on top, per the Origin
section above) whenever someone picks this up.

[A review comment on that
PR](https://github.com/llvm/llvm-test-suite/pull/471#discussion_r4981415494)
(eugeneepshteyn, 2026-12-18, flagged on GitHub as an AI-generated
analysis - not independently verified here, so check the permalink
before relying on any item) compiled all 221 `_cNNN` files with flang
(commit `c7b30fbc`, x86_64 Linux) and `gfortran -std=f2008 -c` (13.3):
flang rejected 188 and accepted 33. It sorted problem cases into:
- Compiles and runs; keep as an execute test or drop:
  `24_recursiveInputOutput_c001`, `28_bessel_c004`, `28_bessel_c005`,
  `28_errorGamma_c005`, `28_errorGamma_c006`, `28_errorGamma_c011`,
  `28_errorGamma_c012`, `28_executeCommandLine_c006`,
  `28_ieeeSelectedRealKind_c004`, `28_selectedRealKind_c004`,
  `28_trigHyperbolic_c009`.
- Expects a runtime crash the standard doesn't require; drop:
  `28_storageSize_c003` (cites F2023 16.9.200 p3),
  `24_recursiveInputOutput_c002` (cites F2023 12.12 p2).
- Conforming code (shouldn't be a negative test at all):
  `22_g0EditDescriptor_c001` (cites F2023 12.6.3, 13.4 p9),
  `16_allocShapeCopy_c007` (cites F2023 9.7.1.2 p8),
  `28_norm_c006` (cites F2023 15.5.2.13).
- Fails, but at the expected line for the wrong reason:
  `25_blockConstruct_c004` (`IMPLICIT` after a declaration),
  `25_blockConstruct_c009` (an unrelated bad bound hides the intended
  `VALUE` error), `16_allocShapeCopy_c001` (`int64` used without
  `use iso_fortran_env`).
- Valid since Fortran 2018, fails only under an F2008-specific check:
  `27_stopExt_c009`, `27_stopExt_c010` (non-constant stop codes).
- Wrong filename in its own expected diagnostic:
  `23_unlimitedFormatItem_c004` (its `FLANG:` line names `_c002`).
- Only a warning, not a hard error - a "some diagnostic" helper would
  need to match warning text at the expected line instead:
  `04_contiguousAttribute_c001/c002/c003`, `14_typeBoundProc_c004`,
  `25_blockConstruct_c005`, `25_blockConstruct_c007`, and
  `23_unlimitedFormatItem_c004` again.

That per-file breakdown (and any later comments on the same PR
refining it) is worth starting from when this is picked up, rather
than redoing the flang/gfortran sweep over all 221 files from scratch.

Before designing a "compile is expected to fail" helper for the 221 `_cNNN`
sources, it's worth looking at how `Fortran/gfortran` itself resolved the
exact same question when it was first integrated -
[discourse.llvm.org/t/add-gfortran-tests-to-llvm-test-suite/69408](https://discourse.llvm.org/t/add-gfortran-tests-to-llvm-test-suite/69408).
That thread is directly relevant, not just a loose analogy: it's the design
discussion for the very `gfortran_add_compile_test()` helper this README
already points to.

Key takeaways from that thread:
- gfortran's own "compile" tests (i.e. tests that check the compiler's
  diagnostic output, as opposed to "execute" tests that check runtime
  behavior) were **deliberately left out** of the initial integration, and
  as of this writing (the thread is from 2023) still are - only "execute"
  tests were ever wired up. lenary (who did the equivalent GCC C torture
  suite integration): *"For C, we did not, because the test suite is really
  about compilation+execution. We did say we'd revisit this and never got
  around to it."*
- Precise diagnostic-message checking was considered and consciously
  deferred, not because it's impossible, but because it wasn't judged worth
  the effort relative to execute tests: *"I think it's fine we don't check
  error messages, to be honest ... Maybe this is something for later, and
  it's best to start with just the execution tests which have a clearer
  path to pass/fail."*
- The actual `gfortran_add_compile_test()` that got merged reflects this: it
  does **not** use `FileCheck` or match diagnostic text at all. It only
  checks whether the compiler's diagnostic output is empty or non-empty
  (`llvm_test_verify(%b/not ${DIFFPROG} <empty-file> <captured-diagnostics>)`
  for the `expect_error` case) - i.e. "did *some* error get reported", not
  "did the *right* error get reported".
- lenary also noted a structural limitation of this test-suite: *"LLVM test
  suite isn't set up to differentiate between 'compile failure' and
  'execute failure'"* - both just show up as a failed lit test either way.

**Implication for `_cNNN`**: the current "skip these for now" stance in this
integration isn't an ad hoc shortcut - it reproduces the same conclusion the
authors of `Fortran/gfortran` itself reached when they hit the identical
question. When this is picked up, the recommended approach is:
1. Reuse the `gfortran_add_compile_test()` pattern as-is (build-time
   compile via `add_custom_command`, a shared dummy executable as the "thing
   lit runs", `llvm_test_verify()` diffing the captured diagnostics against
   an empty reference). Don't build a new FileCheck-based, exact-message
   verifier - that was explicitly weighed and passed over upstream, and it
   also matches this integration's own earlier decision not to do dual
   `%flang`/`%gfortran` checking.
2. The original `! RUN:`/`! CHECK-FLANG:`/`! CHECK-GFORT:` lines in `_cNNN`
   sources can be stripped the same way they already were for `_NNN`
   sources when wiring them into CMake - they're lit/FileCheck-era
   directives that a `gfortran_add_compile_test()`-style helper doesn't
   consume, and (unlike the GCC/gfortran torture suites, which are
   GPL-licensed upstream sources lenary was careful not to modify) these are
   RIKEN's own test sources, so there's no license reason to keep them
   byte-for-byte identical to the original.
3. When actually building each `_cNNN` file against real flang, sort the
   result into the same two buckets this README already uses for `_NNN`:
   flang produces *some* diagnostic (wire it up as a normal expect-error
   pass), or flang unexpectedly *accepts* the code (a real conformance gap -
   file it alongside the "Confirmed real flang issues" entries above rather
   than silently treating it as a pass).

This is not urgent: the upstream `Fortran/gfortran` "compile tests" work has
sat untouched for the ~2+ years since that thread, suggesting execute-only
coverage is considered acceptable in practice. Revisit `_cNNN` opportunistically,
not as a blocker for the rest of this integration.

## Running the tests
Configure the test-suite with Fortran enabled and point
`CMAKE_Fortran_COMPILER` at flang, then build and run lit as usual, e.g.:

```bash
cmake -G Ninja <path-to-test-suite> \
  -DTEST_SUITE_SUBDIRS=Fortran \
  -DCMAKE_Fortran_COMPILER=flang
ninja
llvm-lit Fortran/riken
```
