# Homework 3 — Parallel Game of Life

Read the accompanying assignment PDF first. Requires Linux, GCC, POSIX threads
and OpenMP. Run `make`, then `./life test seq` as you complete Task 1.
The supplied simulation functions intentionally return LIFE_TODO until implemented.

Edit only `simulation.c`; put any additional private helpers and types there.
Do not change public signatures in `life.h` or the supplied driver/Makefile.
`make test` runs public fixtures for all four modes. These are not exhaustive.

`./life bench 256 256 50 4 3 12345` runs all four modes, checks each result
against the sequential implementation, and emits CSV medians and speedup.
The driver rejects a mode that returns an error or disagrees with the baseline.

Submit `simulation.c` and `report.pdf`, as specified in the assignment.
