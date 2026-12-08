# PQ-MPSI star-network benchmark simulator

This project simulates the Bloom-filter and star-network flow from Debnath and
Choudhury's PQ-MPSI paper. It is intended for protocol-flow experiments only.

> **Not cryptographic software.** The simulated ciphertexts contain their
> plaintext values, the Bloom-filter hashing is non-cryptographic, and no
> threshold-LWE, PRF, or network transport is implemented. Timings do not
> measure cryptographic work. Communication values are estimates derived from
> fixed illustrative ciphertext/share sizes (512 and 64 bytes, respectively),
> not measured network traffic. Do not use this simulator to protect data or
> claim post-quantum security.

The designated party is party 1. Other parties encode their sets into Bloom
filters initialized to 1 and set the corresponding hash positions to 0.
Party 1 tests its elements against every other party's filter. As with the
paper, the Bloom-filter false-positive setting can add non-intersection
candidates, but correctly inserted common elements are not false negatives.
The configured false-positive rate applies to each filter; combined-query
probability depends on the number of other parties and is not guaranteed to
equal that rate.

## Build and test

Requires CMake 3.16+ and a C++17 compiler. No external libraries are required.

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

With the default Visual Studio generator, the executable is
`build\Release\pqmpsi_benchmark.exe`; single-configuration generators place it
at `build\pqmpsi_benchmark`.

## Run a benchmark

```powershell
.\build\Release\pqmpsi_benchmark.exe `
  --parties 5 `
  --set-size 10000 `
  --intersection-size 1000 `
  --false-positive-rate 0.01 `
  --runs 3 `
  --output results\raw\benchmark.csv
```

Options:

| Option | Default | Meaning |
|---|---:|---|
| `--parties` | 3 | Number of parties, including designated party 1 |
| `--set-size` | 1000 | Elements in each generated party set |
| `--intersection-size` | 100 | Shared elements |
| `--false-positive-rate` | 0.01 | Per-filter Bloom-filter target rate |
| `--runs` | 1 | Repetitions |
| `--output` | `results/raw/benchmark.csv` | Append results to this CSV |

Generated test sets contain the requested shared elements and disjoint
party-specific elements. CSV includes per-party compute times, total computation
time, wall time, Bloom-filter dimensions, output size, and estimated request,
response, and decryption-share byte counts. Party 1's compute time covers
candidate checks; each other party's time covers Bloom-filter creation and
simulated encoding. The simulator executes sequentially, not as concurrent
networked parties.

## Experiment sweep and analysis

```powershell
python scripts\run_experiment.py `
  --executable build\Release\pqmpsi_benchmark.exe `
  --parties 3 5 10 `
  --set-sizes 1000 10000 `
  --intersection-size 100 `
  --runs 3 `
  --output results\raw\benchmark.csv

python scripts\analyze_results.py results\raw\benchmark.csv `
  --output results\processed\summary.csv
```
