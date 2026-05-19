#!/usr/bin/env python3
import itertools
import random
import subprocess
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BIN = ROOT / "build" / "hackathon_squad"


def brute_force(weights, edges):
    n = len(weights)
    best_weight = -1
    best_subset = []
    edge_set = {tuple(sorted(edge)) for edge in edges}

    for mask in range(1 << n):
        valid = True
        total = 0
        subset = []
        for i in range(n):
            if not (mask & (1 << i)):
                continue
            total += weights[i]
            subset.append(i + 1)
        for u, v in edge_set:
            if (mask & (1 << (u - 1))) and (mask & (1 << (v - 1))):
                valid = False
                break
        if valid and total > best_weight:
            best_weight = total
            best_subset = subset
    return best_weight, best_subset


def run_solver(weights, edges):
    n = len(weights)
    input_lines = [f"{n} {len(edges)}", " ".join(map(str, weights))]
    input_lines.extend(f"{u} {v}" for u, v in edges)
    proc = subprocess.run(
        [str(BIN)],
        input="\n".join(input_lines) + "\n",
        text=True,
        capture_output=True,
        check=True,
    )
    lines = [line.strip() for line in proc.stdout.splitlines() if line.strip()]
    weight = int(lines[0])
    subset = list(map(int, lines[1].split())) if len(lines) > 1 else []
    return weight, subset


def is_valid(subset, edges):
    chosen = set(subset)
    return all(u not in chosen or v not in chosen for u, v in edges)


def main():
    if not BIN.exists():
        raise SystemExit("Build the solver first with `make build` or `cmake --build build`.")

    rng = random.Random(42)
    for case_id in range(250):
        n = rng.randint(1, 18)
        weights = [rng.randint(1, 30) for _ in range(n)]
        edges = []
        for u, v in itertools.combinations(range(1, n + 1), 2):
            if rng.random() < 0.22:
                edges.append((u, v))

        expected_weight, _ = brute_force(weights, edges)
        actual_weight, subset = run_solver(weights, edges)
        if actual_weight != expected_weight or not is_valid(subset, edges):
            print("Mismatch found")
            print("weights:", weights)
            print("edges:", edges)
            print("expected:", expected_weight)
            print("actual:", actual_weight, subset)
            raise SystemExit(1)

    print("Stress test passed")


if __name__ == "__main__":
    main()
