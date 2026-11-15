#!/bin/bash
# Project: Implementation of a compiler for the imperative language IFJ26
#
# File: run_tests.sh
#
# Authors:
#   Jakub Jastrabík (xjastrj00)
#   Matej Nunhardt (xnunham00)
#
# usage: make test_codegen (run from the project root, interpreter in the root)

IC=${IC:-./ic26int-linux-x86_64}
pass=0; fail=0

check() {   # check <test id> <expected stdout> <expected exit code>
  ./test_codegen "$1" > "/tmp/t$1.code" || { echo "FAIL $1: codegen crashed"; fail=$((fail+1)); return; }
  out=$($IC "/tmp/t$1.code" < /dev/null 2>/dev/null)
  rc=$?
  if [ "$out" == "$2" ] && [ "$rc" == "$3" ]; then
    echo "ok   $1"; pass=$((pass+1))
  else
    echo "FAIL $1: got '$out' rc=$rc, expected '$2' rc=$3"; fail=$((fail+1))
  fi
}

check 1  "5"   0
check 2  "5"   0
check 3  "65"  0
check 4  "-1"  0
check 5  "-1"  0
check 6  "bc"  0
check 7  ""    40
check 8  "B"   0
check 9  "A"   0
check 10 "012" 0
check 11 "yes" 0
check 12 "8"   0
check 13 "120" 0
check 14 "024" 0
check 15 "7"   0
check 16 "A"   0
check 17 "5"   0

echo "passed: $pass, failed: $fail"
[ "$fail" -eq 0 ]