# os-ipc-sat-solver

First assignment (TP1) for Operating Systems (Sistemas Operativos) at ITBA, second semester of 2019, written in C.

An application process distributes CNF files among several slave processes, each of which runs `minisat` on the files
it receives and sends back the number of variables, the number of clauses, the processing time and whether the formula is
satisfiable. The application writes every result to `solve_output.txt` and also publishes it in shared memory, where a
separate view process can read and print it while the run is in progress. The processes communicate through named pipes
(application and slaves), POSIX shared memory and named semaphores (application and view). The report is in
`Informe.pdf` (Spanish).

Authors: Agustín Roca ([@AgustinRoca](https://github.com/AgustinRoca)), Nicolás Britos
([@nicobritos](https://github.com/nicobritos)) and [@igrasso98](https://github.com/igrasso98).

## Requirements

- Linux (it uses `mremap` and POSIX shared memory and semaphores)
- gcc and make
- `minisat` on the `PATH` (`sudo apt-get install minisat` on Debian/Ubuntu)

## Build and run

```bash
make
./solve cnf/*.cnf                 # results go to solve_output.txt
./solve cnf/*.cnf | ./src/view    # same, and the view prints them as they arrive
```

Run it from the repository root: the application starts the slaves as `./src/slave`. The application prints its PID on
standard output, which is how the view finds it; the view can also be started from another terminal with
`./src/view <pid>`.

`make test` solves a subset of the files and checks the results. `make clean` removes the build outputs and any FIFOs
left in `/tmp`.

## Contents

- `src/application.c`: application process (distributes files, collects results, shared memory for the view).
- `src/slave.c`: slave process (runs `minisat` and parses its output).
- `src/view.c`: view process.
- `src/utils/`: shared helpers and data structures.
- `cnf/`: test formulas, uniform random 3-SAT with 100 variables from SATLIB (`uf100-*` satisfiable, `uuf100-*`
  unsatisfiable).

## Status

Finished coursework, not maintained.

## License

[MIT](LICENSE), except the files in `cnf/`, which come from SATLIB.
