# HACKATHON_SQUAD

High-performance C++17 solution for the "Hackathon Squad" team-selection challenge.

## Problem

Each coder is a vertex with a positive skill value. Each rivalry pair is an edge.  
We must output a conflict-free subset of coders with the largest possible total skill.

This is the **Maximum Weight Independent Set** problem on a general graph, which is NP-hard, so a strong contest-ready solution needs a mix of exact methods and scalable heuristics.

## Approach

The solver combines three layers:

1. **Exact on easy structure**
   - Isolated components: take everyone.
   - Tree components: exact tree DP.
   - Small components (up to 40 vertices): exact meet-in-the-middle search.

2. **Heuristic on large hard components**
   - Multi-start dynamic greedy construction.
   - Several scoring functions based on weight, degree, and neighborhood pressure.
   - Incremental graph updates for fast large-instance handling.

3. **Local improvement**
   - Beneficial 1-for-1 swaps.
   - Beneficial 1-for-2 swaps.
   - Greedy augmentation back to a maximal independent set.

This gives a valid, optimized solution quickly even on large sparse instances while still being exact on many practical subcases.

## Build

### CMake

```bash
cmake -S . -B build
cmake --build build --config Release
```

### Make

```bash
make build
```

## Run

```bash
./build/hackathon_squad < input.txt
```

Output:

- Line 1: maximum total skill found by the solver
- Line 2: selected coder indices in ascending order

## Included Files

- `src/main.cpp`: full solver
- `tests/sample1.in`: smoke-test input
- `tests/sample1.out`: expected output for the sample
- `tests/stress_test.py`: randomized verifier against brute force on small graphs
- `.github/workflows/build.yml`: CI compile + sample run
- `.vscode/tasks.json`: build/run tasks for VS Code

## Verification

```bash
make sample
make stress
```

The solver also performs an internal validity check before printing:

- verifies the claimed score matches the chosen set
- verifies no conflicting pair appears in the output
