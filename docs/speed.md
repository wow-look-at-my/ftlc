# Speed log

Each change that adds a toolchain feature is measured with `tools/bench.sh` before and after. The table below holds one block per step. Times are the median of multiple runs on the same four-core machine, in seconds.

`BENCH_CORPUS` adds SQLite 3.46.1 and Lua 5.4.7, which are not in this repository.

## Baseline: upstream 0.4.28

```
| workload                           | wall s   | cpu s    |
|------------------------------------|----------|----------|
| self-compile, all cores            |    8.633 |   18.955 |
| self-compile, one thread           |   16.851 |   16.761 |
| self-compile -O0, all cores        |    3.420 |    4.694 |
| 46 training programs, -O3          |    1.964 |    2.722 |
| hello.c                            |    0.006 |    0.006 |
| all_headers.cpp                    |    0.109 |    0.125 |
| dats/cases/language.cpp            |    0.216 |    0.241 |
| run: compiler built at -O3 (-j 1)  |   17.262 |   17.106 |
| SQLite, all cores                  |    1.048 |    2.466 |
| SQLite, one thread                 |    2.162 |    2.144 |
| SQLite -O0                         |    0.311 |    0.525 |
| run: SQLite bench.sql              |    0.825 |    0.811 |
| Lua, all cores                     |    0.334 |    0.619 |
| run: Lua bench.lua                 |    0.402 |    0.382 |
```
