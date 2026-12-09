"""Test that timeit --report-counters reports retired instructions and CPU
cycles, and that it does not without the flag.

Usage: test_counters.py <timeit> <program>
"""
import os
import subprocess
import sys
import tempfile

timeit = sys.argv[1]
program = sys.argv[2]


def summary_fields(*flags):
    with tempfile.NamedTemporaryFile(suffix=".time", delete=False) as f:
        summary = f.name
    try:
        result = subprocess.run([timeit, *flags, "--summary", summary, program])
        if result.returncode != 0:
            print("timeit exited with %d" % result.returncode)
            sys.exit(1)
        with open(summary) as f:
            lines = [line.split() for line in f.read().splitlines()]
        return {line[0]: line[1] for line in lines if len(line) == 2}
    finally:
        os.unlink(summary)


fields = summary_fields("--report-counters")
for name in ("instructions", "cycles"):
    if name not in fields or not fields[name].isdigit() or int(fields[name]) <= 0:
        print("%s is missing or not positive in the summary: %r" % (name, fields))
        sys.exit(1)

fields = summary_fields()
for name in ("instructions", "cycles"):
    if name in fields:
        print("%s was reported without --report-counters: %r" % (name, fields))
        sys.exit(1)
