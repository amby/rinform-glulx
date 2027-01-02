#!/bin/bash

TESTS=(test walking basic_meta_verbs ambiguity declension inflection parser_declension scoring system take_errors pronouns_parser numerals session_meta meta_debug smart_cantgo help_routines)

if [ $# -ge 1 ]; then
  pick=$1
  ok=0
  for name in "${TESTS[@]}"; do
    if [ "${name}" = "${pick}" ]; then
      ok=1
      break
    fi
  done
  if [ "${ok}" -eq 0 ]; then
    echo "Unknown test: ${pick}" >&2
    echo "Valid tests: ${TESTS[*]}" >&2
    exit 2
  fi
  TESTS=("${pick}")
fi

# A failed compile leaves the previous ${name}.ulx in place, so regtest would
# happily test a stale binary and report success. Fail before running anything.
: > test.out
set -o pipefail
for name in "${TESTS[@]}"; do
  echo "=== compile ${name} ===" | tee -a test.out
  if ! inform +../library,../libext +language_name=Russian -DG -Cu '$DICT_CHAR_SIZE=4' -Cu '$DICT_WORD_SIZE=12' -D "_Sources/${name}.inf" 2>&1 | tee -a test.out; then
    echo "Compile failed for ${name} (see test.out)." >&2
    exit 1
  fi
done
set +o pipefail

REGTEST_FAIL=0
regtest() {
  testfile=$1
  echo "" >> test.out
  echo "=== ${testfile} ===" | tee -a test.out
  # --checkclass=errcheck.py additionally fails a suite when the interpreter
  # prints a runtime error into the transcript (see LOCAL PATCH note in
  # tests/errcheck.py). PYTHONDONTWRITEBYTECODE stops Python from caching that
  # module as tests/__pycache__/errcheck.cpython-*.pyc on every run.
  if ! PYTHONDONTWRITEBYTECODE=1 python3 ./regtest.py "${testfile}" --vital --checkclass=errcheck.py >> test.out 2> >(tee -a test.out >&2); then
    REGTEST_FAIL=1
  fi
}

for name in "${TESTS[@]}"; do
  regtest "_Tests/${name}.test"
done

if [ "${REGTEST_FAIL}" -ne 0 ]; then
  echo "Regtest failed (see test.out)." >&2
  exit 1
fi

echo "All regtests passed." >&2
