# ReadME

# Karatsuba Multiplication: Overview

Implementation of Karatsuba multiplication for unsigned big integers stored as arrays of 64-bit limbs. A schoolbook multiplication is included as the reference and as the base case of the recursion. Every call reports its operation counts, allocations, memory peak and time, so the two algorithms can be compared on the same inputs.

## Files

| File | Content |
| --- | --- |
| `limb_buffer.hpp`, `limb_buffer.cpp` | `LimbBuffer`: owning buffer of 64-bit limbs, little-endian (`A[0]` is the least significant limb). |
| `multiply.hpp`, `multiply.cpp` | `multiply()`: schoolbook multiplication. `schoolbook_raw()`: the kernel used by Karatsuba as base case. |
| `karatsuba.hpp`, `karatsuba.cpp` | `karatsuba()`: the recursive algorithm. `kKaratsubaThreshold = 32` is the default threshold. |
| `ADS_metrics.hpp` | `heritage::MultiplicationMetrics` (counters) and `heritage::ScopedTimer` (timing). |
| `test_limb_buffer.cpp`, `test_multiply.cpp`, `test_karatsuba.cpp` | Test programs. |
| `bench_karatsuba.cpp` | Benchmark. Writes a CSV file. |
| `Makefile` | Build, test, sanitizer, benchmark and clean targets. |
| `bench.csv` | Results of the benchmark run used in the report. |

## Requirements

- g++ with C++20 support and GNU make. The `bench.csv` file was produced with gcc 12.2.0 on an x86_64 machine.
- Only the standard library is used. The code does not use `__int128`, so it compiles with `-Wpedantic`.

## Build

```sh
make                  # builds the three test programs and the benchmark
make test_karatsuba   # builds a single program
```

Compiler flags: `-std=c++20 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`. Warnings are errors.

The Makefile does not define `NDEBUG`, so the assertions are active in every build: tests, sanitizer build and benchmark.

## Tests

```sh
make test
```

Expected output (the times vary from run to run; the counters do not):

```text
./test_limb_buffer
LimbBuffer OK
./test_multiply
multiply OK
./test_karatsuba
32 x 512 limb (thr=32):
  scolastica: limb_ops=16384 alloc=1 peak_aux=4352B time=56.9us
  karatsuba : limb_ops=16384 alloc=1 peak_aux=4352B max_depth=0 time=39.9us
512 x 512 limb (thr=32):
  scolastica: limb_ops=262144 alloc=1 peak_aux=8192B time=779.7us
  karatsuba : limb_ops=116452 alloc=426 peak_aux=24608B max_depth=5 time=340.6us
karatsuba OK (164 confronti)
```

The three `OK` lines are the pass messages. The two blocks for 32 × 512 and 512 × 512 are the counters printed by `test_karatsuba`. The program exits with status 0 when all checks pass. A failing check prints `FAIL: ...`, and the program returns 1.

To run the tests with AddressSanitizer and UndefinedBehaviorSanitizer:

```sh
make san
```

It runs the same programs and prints the same messages.

### What the tests check

| Program | Checks |
| --- | --- |
| `test_limb_buffer` | Copy and move construction, move and copy assignment, self-assignment, zero capacity, and that a shrink followed by a regrow sets the new limbs to zero. |
| `test_multiply` | `(2^64 − 1)²`, multiplication by zero, one-limb by three-limb products in both orders, removal of zero high limbs, and 10 000 random one-limb products compared with an independent formula. |
| `test_karatsuba` | 20 pairs of input lengths (including empty inputs, unbalanced pairs, and pairs at and around the threshold), for thresholds 4, 5, 8 and 32, with random limbs and with all-ones limbs. Each result is compared with `multiply()` and with a check modulo 2^64 − 1. It also checks a self-product with leading zero limbs at every threshold, and prints the counters for 32 × 512 and 512 × 512. The total is 164 comparisons. |

## Benchmark

```sh
make bench
```

This runs `./bench_karatsuba bench.csv` and writes `bench.csv` in the project folder. For each pair of sizes, the benchmark multiplies the same random inputs with `multiply()` and with `karatsuba()` at the default threshold. The inputs use the fixed seed 2026. Each time is the median of several repetitions: 51 for products up to 64 × 64, 15 up to 512 × 512, 7 up to 1024 × 1024, and 5 above.

The CSV has these columns:

| Column | Meaning |
| --- | --- |
| `na`, `nb` | Lengths of the two inputs, in limbs. |
| `algo` | `schoolbook` or `karatsuba`. |
| `threshold` | Threshold used (0 for schoolbook). |
| `limb_ops`, `alloc_count`, `peak_aux_bytes`, `max_depth` | Counters, defined below. They do not depend on the machine. |
| `median_us` | Median time in microseconds. It depends on the machine. |
| `compiler`, `flags`, `cpu` | Environment of the run. |

To reproduce the report, compare the counters exactly and the times only as ratios on the same machine.

## Using the library

```cpp
#include "karatsuba.hpp"
#include "multiply.hpp"
#include "ADS_metrics.hpp"

heritage::MultiplicationMetrics m;
LimbBuffer c = karatsuba(a, b, m);            // threshold = kKaratsubaThreshold (32)
LimbBuffer d = multiply(a, b, m2);            // schoolbook
LimbBuffer e = karatsuba(a, b, m3, 64);       // custom threshold
```

- The result has no high zero limbs. A zero product has length 0.
- A threshold below 4 is raised to 4. The assertion `threshold >= 4` reports this in debug builds.
- Use a new metrics object for each measurement. `peak_aux_bytes` is kept as a maximum over the calls that share the object, and `elapsed_us` is added to, not reset.

## Metrics

The fields are defined in `ADS_metrics.hpp`, in `heritage::MultiplicationMetrics`.

- **`limb_ops`**: one for each single-limb multiplication in the schoolbook kernel, and one for each limb step of an addition or subtraction with carry or borrow. This includes the propagation loops, and the additions done by `ADD-SHIFTED`, which calls `ADD-INTO`.
- **`bit_shifts`**: defined in the struct but never incremented by this project. It is always 0.
- **`max_depth`**: deepest level reached by the recursion. The top call is level 0. The schoolbook call has depth 0.
- **`alloc_count`**: number of heap buffers created during the call. In Karatsuba, every temporary and the output count. In the schoolbook call, only the output counts.
- **`peak_aux_bytes`**: largest number of bytes held by live buffers during the call, in bytes. The output buffer is included.
- **`elapsed_us`**: wall-clock time in microseconds, measured by `heritage::ScopedTimer` with `std::chrono::steady_clock`. The timer covers the whole call, including the empty-input return.

## Limitations

- Only unsigned integers are supported. Signs, division and conversion to decimal are not implemented.
- The threshold is a parameter. The default, 32, was chosen from the benchmark. In `bench.csv` the recursion starts to pay off at about 64 limbs on the machine used.
- Timings depend on the machine, the compiler and the debug assertions, which are active in the benchmark.


## Division of work

Fill in the names before submitting.

| Part | Responsible |
| --- | --- |
| Historical paper and sources | Austeja Valiulyte |
| Historical context, notes and curiosities | Austeja Valiulyte |
| Algorithm reconstruction and pseudocode | Saja Fersi |
| Implementation | Saja Fersi |
| Correctness and testing | Saja Fersi |
| Complexity and performance analysis | Austeja Valiulyte, Hiba El hali |
| Experimental evaluation | Saja Fersi |
| Reality check, evolution and legacy | Hiba El hali |
| Documentation | Everyone |
| Reproducibility | Saja Fersi |
