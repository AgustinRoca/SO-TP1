#!/bin/sh
# Solves a subset of the CNF files and checks every file's result in solve_output.txt (uf100 files are satisfiable,
# uuf100 files are not). Then checks the error paths: a missing file, a run started from another directory and an
# interrupted run.
set -e
cd "$(dirname "$0")"

./solve cnf/uf100-01*.cnf cnf/uuf100-01*.cnf > /dev/null

expected=$( (for f in cnf/uf100-01*.cnf; do echo "$f SAT"; done; for f in cnf/uuf100-01*.cnf; do echo "$f UNSAT"; done) | sort)
got=$(awk '/^Filename: /{f=$2} /^Satisfiable: /{print f, $2}' solve_output.txt | sort)
echo "SAT: $(echo "$got" | grep -c ' SAT$')/$(ls cnf/uf100-01*.cnf | wc -l), UNSAT: $(echo "$got" | grep -c ' UNSAT$')/$(ls cnf/uuf100-01*.cnf | wc -l)"
[ "$got" = "$expected" ]
[ "$(grep -c '^Variables: 100$' solve_output.txt)" -eq "$(echo "$expected" | wc -l)" ]

# A file minisat can't read is reported as an error, not as a result
./solve cnf/missing.cnf > /dev/null 2>&1
grep -q '^Satisfiable: ERROR$' solve_output.txt
echo "Missing file: reported as ERROR"

# Started from another directory it can't find ./src/slave: it must fail instead of hanging (timeout exits with 124)
status=0
(cd src && timeout 10 ../solve ../cnf/uf100-01.cnf > /dev/null 2>&1) || status=$?
rm -f src/solve_output.txt
[ "$status" -ne 0 ] && [ "$status" -ne 124 ]
echo "Wrong directory: fails with status $status"

# An interrupted run removes its FIFOs, semaphores and shared memory
./solve cnf/*.cnf > /dev/null &
pid=$!
sleep 1
kill -TERM "$pid" 2> /dev/null || true
wait "$pid" || true
leftovers=$(ls /tmp /dev/shm | grep -c "tp1.*$pid" || true)
[ "$leftovers" -eq 0 ]
echo "Interrupted run: no leftovers"
