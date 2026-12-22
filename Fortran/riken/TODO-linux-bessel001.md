# TODO (Linux session): verify 28_bessel_001.f90, add its .reference_output

Handoff note for continuing PR llvm/llvm-test-suite#471 review follow-up
on a Linux machine. This file is scratch/process state, not meant to be
part of the final PR - delete it once the task below is done and its
results are folded into the actual test files (and commit that deletion
along with them), same pattern as the now-deleted
`TODO-linux-real128.md` handoff before this one.

## Background

`28_IntrinsicProcMod/28_bessel_001.f90` fails to link on arm64 macOS
(`BESSEL_*` runtime for `REAL(4)` calls single-precision libm entry
points that don't exist in macOS's libm/libSystem). It's excluded
there via `if(APPLE)` in
`Fortran/riken/F2008-Tests/28_IntrinsicProcMod/CMakeLists.txt`
(see the comment on that `list(REMOVE_ITEM ...)` line), on the strength
of a reviewer's claim that it "builds and matches on Linux x86_64 with
real flang" - that claim has not actually been verified by anyone in
this project yet.

A second review
([llvm/llvm-test-suite#471 discussion_r5006688738](https://github.com/llvm/llvm-test-suite/pull/471#discussion_r5006688738))
pointed out the consequence: since it's enabled (not excluded) on
non-Apple platforms but has no `.reference_output`, lit doesn't
actually check its output or exit status there - it just confirms the
binary runs without crashing. The file still has its original 7
`! CHECK:`/`! CHECK-NEXT:` lines left over from before it was wired
into this integration (see `Fortran/riken/README.md`'s Naming
convention section for the "enabled sources don't keep `! CHECK:`
lines, excluded ones do" rule - this is the one instance of that
inconsistency from the same audit that hasn't been fixed yet).

Current `! CHECK:` lines in the file (for reference, **not to be
trusted as ground truth without actually running it** - that's the
whole point of this task):
```
! CHECK:      0.76520
! CHECK-NEXT:  0.0
! CHECK-NEXT:  0.1621632
! CHECK-NEXT:  -0.6211363797488479
! CHECK-NEXT:  0.6711327442643628
! CHECK-NEXT:  -0.44005057 0.1149035
! CHECK-NEXT:  -0.6211363797488479 -1.2633108028086102
```

## What to do

1. `git clone`/`fetch` this repo (`RIKEN-RCCS/llvm-test-suite`, branch
   `riken-f2008`) on the Linux box, with a real flang build on x86_64
   (the one built for the REAL128 task, or a fresh one - either way,
   confirm it actually links `28_bessel_001.f90` successfully; that's
   the specific thing that fails on macOS).
2. Configure/build per `CLAUDE.md`:
   ```bash
   mkdir build && cd build
   cmake -G Ninja .. \
     -DTEST_SUITE_SUBDIRS=Fortran \
     -DTEST_SUITE_FORTRAN=ON \
     -DCMAKE_Fortran_COMPILER=<path-to-flang>
   ninja 28_bessel_001
   ```
   Confirm the link succeeds (the thing that fails on macOS) and run
   the binary directly a couple of times to eyeball the output before
   going further.
3. Run it through `llvm-lit` specifically (not just the raw binary),
   since this test-suite's environment (`Fortran/lit.local.cfg`'s
   `NO_STOP_MESSAGE`, `timeit-target`, etc.) has mattered for other
   tests in this subtree before:
   ```bash
   llvm-lit -sv Fortran/riken/F2008-Tests/28_IntrinsicProcMod/28_bessel_001.test
   ```
   Capture the actual combined stdout+stderr and exit status.
4. Compare that actual output against the 7 `! CHECK:`/`! CHECK-NEXT:`
   lines above. If they match: write a `.reference_output` file with
   the real captured output (not a transcription of the `! CHECK:`
   lines - capture it directly from the actual run, the same way every
   other `.reference_output` in this subtree was produced) plus an
   `exit N` line, then delete all 7 `! CHECK:`/`! CHECK-NEXT:` lines
   from `28_bessel_001.f90` (per the enabled-sources rule). If they
   *don't* match, or the link/run fails in some other way: stop and
   report back rather than forcing a match - this needs its own
   investigation, same spirit as every other finding in this README.
5. Delete this file (`Fortran/riken/TODO-linux-bessel001.md`) in the
   same commit as the `.reference_output` addition and `! CHECK:` line
   removal.
6. Commit (`Co-Authored-By: Claude Sonnet 5 <noreply@anthropic.com>`)
   and push to `riken-f2008`, same as every other fix this round.
