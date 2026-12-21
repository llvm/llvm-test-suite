# TODO (Linux session): verify REAL128-gated tests, update README

Handoff note for continuing PR llvm/llvm-test-suite#471 review follow-up
on a Linux machine. This file is scratch/process state, not meant to be
part of the final PR — delete it once the task below is done and its
results are folded into README.md (and commit that deletion along with
the README update).

## Background

`eugeneepshteyn`'s review of PR #471 (comment on `Fortran/riken/README.md`)
pointed out that the four `REAL128`-gated tests have only been exercised
on arm64 macOS, where `RIKEN_HAS_REAL128` probes `false` and they're
excluded, and suggested the README can now say they're verified on
x86_64 Linux once someone actually runs them there with a real flang
that supports `REAL(16)`/`REAL128`.

The four affected files (see `if(NOT RIKEN_HAS_REAL128)` blocks in):
- `Fortran/riken/F2008-Tests/13_typeStatementForIntrinsicTypes/CMakeLists.txt`
  → `13_typeStatementForIntrinsicTypes_003.f90`
- `Fortran/riken/F2008-Tests/28_IntrinsicProcMod/CMakeLists.txt`
  → `28_constants_002.f90`, `28_selectedRealKind_001.f90`,
    `28_ieeeSelectedRealKind_001.f90`

`RIKEN_HAS_REAL128` itself is probed once, via `CheckFortranSourceCompiles`,
in `Fortran/riken/CMakeLists.txt`.

Current README wording to be corrected (in the "Platform-specific (not
expected to reproduce on Linux)" section of `Fortran/riken/README.md`):
> `28_selectedRealKind_001.f90` / `28_ieeeSelectedRealKind_001.f90` are in
> the same group: their `(33, 4931)` case returns `16` only when a
> quad-precision kind exists (this flang returns `-3`); their
> `.reference_output` records the quad-precision result (`16`, as in the
> original `CHECK` lines) and **has not been verified on such a platform
> yet**.

## What to do

1. `git clone`/`fetch` this repo (`RIKEN-RCCS/llvm-test-suite`,
   branch `riken-f2008`) on the Linux box; get a real flang build that
   supports `REAL(16)` on x86_64 (a distro package, a Homebrew-on-Linux
   build, or a from-source `llvm-project` build with
   `-DLLVM_ENABLE_PROJECTS="clang;flang;mlir"
   -DLLVM_ENABLE_RUNTIMES="flang-rt"` the way this session did on macOS —
   see the git history of this branch around commit range
   `1f1dae07e..9f951395d` for exact flags/gotchas, notably that `flang-rt`
   is a separate `LLVM_ENABLE_RUNTIMES` entry, not part of
   `LLVM_ENABLE_PROJECTS`, and the intrinsic module files need the
   `flang-rt-mod` target built explicitly inside
   `<build>/runtimes/runtimes-bins`).
2. Configure per `CLAUDE.md`:
   ```bash
   mkdir build && cd build
   cmake -G Ninja .. \
     -DTEST_SUITE_SUBDIRS=Fortran \
     -DTEST_SUITE_FORTRAN=ON \
     -DCMAKE_Fortran_COMPILER=<path-to-flang>
   ```
   Check the CMake configure log for `Performing Test RIKEN_HAS_REAL128`
   — confirm it reports `Success` on this machine/compiler (if it's
   `Failed` here too, this task can't proceed on this particular flang
   build; find/build one where `REAL(16)` works).
3. `ninja` (or `ninja <target>` for just the four tests above), then:
   ```bash
   llvm-lit -sv Fortran/riken/F2008-Tests/13_typeStatementForIntrinsicTypes/13_typeStatementForIntrinsicTypes_003.test
   llvm-lit -sv Fortran/riken/F2008-Tests/28_IntrinsicProcMod/28_constants_002.test
   llvm-lit -sv Fortran/riken/F2008-Tests/28_IntrinsicProcMod/28_selectedRealKind_001.test
   llvm-lit -sv Fortran/riken/F2008-Tests/28_IntrinsicProcMod/28_ieeeSelectedRealKind_001.test
   ```
   (or just `llvm-lit Fortran/riken` for the whole subtree). All four
   should now be *built* automatically (not excluded) since
   `RIKEN_HAS_REAL128` is true; confirm all four *pass* against the
   existing `.reference_output` files (in particular that the `(33,
   4931)` case really does print `16`, not `-3`).
4. If they pass: update the "Platform-specific" bullet in
   `Fortran/riken/README.md` to say these four were verified on x86_64
   Linux (name the flang version/build used), instead of "has not been
   verified on such a platform yet". If anything differs from the
   expected output, stop and report back rather than editing
   `.reference_output` to match — that would need its own investigation
   (same spirit as every other finding in this README).
5. Delete this file (`Fortran/riken/TODO-linux-real128.md`) in the same
   commit as the README update.
6. Commit (`Co-Authored-By: Claude Sonnet 5 <noreply@anthropic.com>`)
   and push to `riken-f2008`, same as every other fix this round.
