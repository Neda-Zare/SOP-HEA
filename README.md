# SOP-HEA

### A Hybrid Evolutionary Algorithm for the Set Orienteering Problem

A C++ implementation of a **Hybrid Evolutionary Algorithm (HEA)** for the **Set Orienteering Problem (SOP)**, based on the memetic framework described in:

> Y. Lu, U. Benlic, Q. Wu, *"An effective hybrid evolutionary algorithm for the set orienteering problem"*, Information Sciences, 654 (2024) 119813. [https://doi.org/10.1016/j.ins.2023.119813](https://doi.org/10.1016/j.ins.2023.119813)

This is an independent re-implementation for study and experimentation purposes and is **not** the authors' original source code.

---

## Table of Contents

- [Problem Overview](#problem-overview)
- [Algorithm Overview](#algorithm-overview)
- [Project Structure](#project-structure)
- [Dependencies](#dependencies)
- [Building the Project](#building-the-project)
- [Input File Format](#input-file-format)
- [Running the Solver](#running-the-solver)
- [Parameters](#parameters)
- [Output](#output)
- [Known Limitations / Roadmap](#known-limitations--roadmap)
- [Citation](#citation)
- [License](#license)

---

## Problem Overview

The **Set Orienteering Problem (SOP)** is a variant of the classic Orienteering Problem. Given:

- A complete weighted graph with a depot vertex and a set of customer vertices,
- Vertices partitioned into disjoint **clusters**, each associated with a **profit**,
- A maximum travel time budget `T_max`,

the goal is to find a tour — starting and ending at the depot — that **maximizes the total collected profit**, where a cluster's profit is collected **at most once**, as soon as **any one vertex** belonging to that cluster is visited, subject to the total tour duration not exceeding `T_max`.

## Algorithm Overview

The implemented HEA follows the general **memetic algorithm** framework and combines:

1. **Population Initialization** — a randomized greedy constructive procedure (RGCP) that:
   - Builds a partial solution by solving a GTSP instance (on a random 20% subset of clusters) using **GLKH**.
   - Greedily completes the solution by inserting non-visited clusters in decreasing order of `profit / insertion-cost`.
2. **Cluster-Based Crossover** — produces two offspring by inheriting the clusters common to both parents (in their respective orders), then greedily completing the rest.
3. **Randomized Mutation** — applied when offspring lack diversity from their parents (>80% shared clusters), performing a sequence of random `Add` / `Interchange` moves.
4. **Two-Phase Local Refinement (Tabu Search)**:
   - **Feasible phase** — explores only feasible solutions using `Add`, `Delete`, and `Interchange` neighborhoods.
   - **Infeasible phase** — relaxes the time constraint via a self-adjusting penalty function, allowing controlled exploration of infeasible solutions.
   - Both phases periodically call a **Tour Improvement** step (Dynamic Programming re-optimization of vertex choice within clusters + **LKH** for re-ordering).
5. **Population Update Rule** — replaces the worst population member when a new offspring has strictly better profit, or equal profit with a shorter duration.

---

## Project Structure

```
.
├── data.h / data.cpp                     # Core data structures (Vertex, Cluster, Solution) and solution evaluation
├── SOPParser.h / SOPParser.cpp           # Parser for TSPLIB-style .sop instance files
├── GTSPSolver.h / GTSPSolver.cpp         # Interfaces with GLKH to solve GTSP sub-instances for population init
├── initializer.h / initializer.cpp       # Population initialization (RGCP) and greedy completion
├── operators.h / operators.cpp           # Add / Delete / Interchange move operators (deterministic, best-move variants)
├── mutation.h / mutation.cpp             # Randomized mutation operator (random Add/Delete/Interchange moves)
├── crossover.h / crossover.cpp           # Cluster-based crossover operator
├── localSearch.h / localSearch.cpp       # Feasible / infeasible tabu search phases (Algorithm 3 & 4)
├── tourImprovement.h / tourImprovement.cpp # Dynamic Programming re-optimization + calls into LKH
├── LKH.h / LKH.cpp                       # Interface with LKH for TSP re-ordering within the local search
└── main.cpp                              # Entry point: runs the full HEA loop over multiple instances/runs
```

---

## Dependencies

This project relies on two external TSP/GTSP solvers, which must be built and available on the system:

| Tool | Purpose | Source |
|------|---------|--------|
| **LKH** (Lin-Kernighan Heuristic) | Re-orders vertices within a tour during local refinement | [http://akira.ruc.dk/~keld/research/LKH/](http://akira.ruc.dk/~keld/research/LKH/) |
| **GLKH** (Generalized LKH) | Solves GTSP sub-instances during population initialization | [http://akira.ruc.dk/~keld/research/GLKH/](http://akira.ruc.dk/~keld/research/GLKH/) |

Both are invoked as external processes via `system()` calls, using temporary `.tsp` / `.gtp` / `.par` files. You will need to:

1. Download and compile LKH and GLKH separately.
2. Update the hard-coded paths in `LKH.cpp` and `GTSPSolver.cpp` (e.g. `/home/neda/LKH-2.0.11/LKH`, `/home/neda/GLKH-1.1/GLKH`) to point to your local binaries.

> **TODO:** these paths should ideally be moved to a config file or CMake variable instead of being hard-coded — see [Known Limitations](#known-limitations--roadmap).

### Build tools

- A C++17-compatible compiler (g++ / clang++)
- CMake ≥ 3.15
- Tested on WSL (Ubuntu) — should also work on native Linux; Windows/MSVC not tested.

---

## Building the Project

```bash
git clone https://github.com/<your-username>/SOP-HEA.git
cd SOP-HEA
mkdir build && cd build
cmake ..
make
```

This produces an executable (e.g. `HEA`) in the `build` directory.

---

## Input File Format

Instances follow an extended **TSPLIB / GTSP** format used in the SOP benchmark set introduced by Archetti et al. (2018) and Peniçka et al. (2019):

```
NAME: 80rd400_T40_p1
TYPE: TSP
DIMENSION: 400
TMAX: 2544
SETS: 81
EDGE_WEIGHT_TYPE: CEIL_2D
NODE_COORD_SECTION
1 4.35841e+02 5.87522e+02
2 6.02539e+02 8.01704e+02
...
GTSP_SET_SECTION: set_id set_profit id-vertex-list
0 0 1
1 4 292 322 351 374
...
```

- **DIMENSION**: total number of vertices (including the depot).
- **TMAX**: maximum travel time budget.
- **SETS**: number of clusters (including the depot's singleton cluster, ID `0`).
- **EDGE_WEIGHT_TYPE**: distances are computed accordingly (`CEIL_2D` = Euclidean distance rounded up).
- **GTSP_SET_SECTION**: each line lists `cluster_id cluster_profit vertex_1 vertex_2 ... vertex_k` (1-based vertex IDs).

Benchmark instances (192 large + small instances, `w ∈ {0.4, 0.6, 0.8, 1.0}`) are derived from the GTSP instances of Fischetti et al. (1997) — see the original SOP paper for the full generation procedure and download links.

---

## Running the Solver

Currently the instance path and parameters are set directly in `main.cpp`:

```cpp
std::string current_sop_filename = "80rd400_T40_p1.sop";
std::string path = "/mnt/c/Users/admin/Downloads/InstancesSOP/";
```

Update these to point to your local instance directory, rebuild, then run:

```bash
./HEA
```

Results (best profit and wall-clock time per run) are appended to `result.txt` in the working directory.

> **TODO:** replace hard-coded paths with command-line arguments, e.g. `./HEA <instance_path> <num_runs> <population_size> ...`.

---

## Parameters

| Parameter | Symbol | Description | Default (per paper) |
|-----------|--------|-------------|----------------------|
| Population size | `p` | Number of individuals in the population | 5 |
| Local search depth | `L` | Max. consecutive non-improving iterations before stopping local refinement | 400 |
| Tabu tenure factor | `α` | Scales the tabu tenure relative to the number of clusters | 0.05 |
| Tour improvement frequency | `u_c` | Iterations between calls to the DP + LKH tour improvement step | 30 |
| Penalty update frequency | `u_p` | Iterations between adjustments of the infeasible-phase penalty factor `φ` | 5 |
| Mutation strength | `η` | Number of random moves applied during mutation | 5 |
| Time limit | — | `n × m / 1000` seconds (per instance), where `n` = #vertices, `m` = #clusters | — |

These values were originally tuned via the F-race procedure in the reference paper on a subset of 24 large instances.

---

## Output

For each run, the program prints:

- The two randomly selected parents and their profiles.
- The generated offspring (before/after mutation, before/after local refinement).
- The updated best-known solution whenever an improvement is found.

At the end of each run, a summary line is appended to `result.txt`:

```
File: 80rd400_T40_p1.sop, run 1, Best Profit: 209, Total Time: 32.61
```

---

## Known Limitations / Roadmap

This is a work-in-progress re-implementation. Known issues / open items:

- [ ] External solver paths (LKH, GLKH) are hard-coded and should be made configurable.
- [ ] Instance path and algorithm parameters should be exposed via CLI arguments or a config file, instead of being edited directly in `main.cpp`.
- [ ] No automated test suite comparing results against the reference paper's published best-known solutions (Tables 2–5 in the paper).
- [ ] The `EDGE_WEIGHT_TYPE` parsing currently assumes `CEIL_2D` for all instances; other TSPLIB weight types (`EUC_2D`, `ATT`, etc.) are not yet auto-detected.
- [ ] Verbose debug logging (`std::cout` per iteration) should be gated behind a `--verbose` flag for large-scale experiments.

Contributions and bug reports are welcome via Issues / Pull Requests.

---

## Citation

If you use this code, please cite the original paper this implementation is based on:

```bibtex
@article{lu2024effective,
  title   = {An effective hybrid evolutionary algorithm for the set orienteering problem},
  author  = {Lu, Yongliang and Benlic, Una and Wu, Qinghua},
  journal = {Information Sciences},
  volume  = {654},
  pages   = {119813},
  year    = {2024},
  doi     = {10.1016/j.ins.2023.119813}
}
```

## License

Specify a license for your repository (e.g. MIT) — see [choosealicense.com](https://choosealicense.com/) if you're unsure which one fits your needs.
