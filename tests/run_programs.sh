#!/bin/bash
# Project: Implementation of a compiler for the imperative language IFJ26
#
# File: run_programs.sh
#
# AI-generated code:
# Prompt: "Make me a script that runs all our test programs through the
# compiler and the interpreter and checks the outputs and exit codes."
# (+ attached the IFJ26 specification and tests/run_tests.sh)
#
# Usage (from the root of the repository, after make build):
#   bash tests/run_programs.sh            # all tests
#   bash tests/run_programs.sh 03_*       # only tests matching a pattern
#   bash tests/run_programs.sh e4_*       # only tests matching a pattern

COMPILER=${COMPILER:-./ifj26}
IC=${IC:-./ic26int-linux-x86_64}
DIR=tests/programs
PATTERN=${1:-*}

pass=0
fail=0

code=$(mktemp)
out=$(mktemp)
trap 'rm -f "$code" "$out"' EXIT

if [ ! -x "$COMPILER" ]; then
  echo "compiler $COMPILER not found, run make build first"
  exit 1
fi

for src in $DIR/$PATTERN.ifj; do
  [ -e "$src" ] || continue
  name=${src%.ifj}
  test=$(basename "$name")

  if [ ! -f "$name.rc" ]; then
    echo "FAIL $test  (missing $test.rc)"
    fail=$((fail + 1))
    continue
  fi
  expected_rc=$(tr -d '[:space:]' < "$name.rc")

  # 1. compile, the compiler reads the program from stdin
  "$COMPILER" < "$src" > "$code" 2> /dev/null
  rc=$?

  if [ "$rc" -ne "$expected_rc" ]; then
    echo "FAIL $test  (compiler exit $rc, expected $expected_rc)"
    fail=$((fail + 1))
    continue
  fi

  # an error test ends here, the exit code was correct
  if [ "$expected_rc" -ne 0 ]; then
    echo "ok   $test  (exit $rc)"
    pass=$((pass + 1))
    continue
  fi

  # 2. run the generated code
  input=/dev/null
  [ -f "$name.in" ] && input="$name.in"
  "$IC" "$code" < "$input" > "$out" 2> /dev/null
  irc=$?

  expected_irc=0
  [ -f "$name.irc" ] && expected_irc=$(tr -d '[:space:]' < "$name.irc")

  if [ "$irc" -ne "$expected_irc" ]; then
    echo "FAIL $test  (interpreter exit $irc, expected $expected_irc)"
    fail=$((fail + 1))
    continue
  fi

  # 3. compare the output, one extra character is an error
  if ! diff -q "$out" "$name.out" > /dev/null; then
    echo "FAIL $test  (wrong output, < got  > expected)"
    diff "$out" "$name.out" | head -10 | sed 's/^/       /'
    fail=$((fail + 1))
    continue
  fi

  echo "ok   $test"
  pass=$((pass + 1))
done

echo
echo "passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]
