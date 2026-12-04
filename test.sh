#!/bin/sh
# Solves a subset of the CNF files and checks that every file shows up in
# solve_output.txt with the expected result (uf100 are satisfiable, uuf100 are not).
set -e
cd "$(dirname "$0")"

sat=$(ls cnf/uf100-01*.cnf | wc -l)
unsat=$(ls cnf/uuf100-01*.cnf | wc -l)

./solve cnf/uf100-01*.cnf cnf/uuf100-01*.cnf > /dev/null

got_sat=$(grep -c '^Satisfiable: SAT$' solve_output.txt || true)
got_unsat=$(grep -c '^Satisfiable: UNSAT$' solve_output.txt || true)
got_vars=$(grep -c '^Variables: 100$' solve_output.txt || true)

echo "SAT: $got_sat/$sat, UNSAT: $got_unsat/$unsat"
[ "$got_sat" -eq "$sat" ] && [ "$got_unsat" -eq "$unsat" ] && [ "$got_vars" -eq $((sat + unsat)) ]
