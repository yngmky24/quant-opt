# quant-opt

A modern **C++20 header-only** library for numerical optimization, evolutionary metaheuristics, and quantitative statistics, built on top of [Eigen](https://eigen.tuxfamily.org/).

> **Status: Active Development** — This repository is an ongoing modernization and unification of C++ optimization algorithms I originally implemented as a research assistant in evolutionary and multi-objective optimization. Legacy standalone implementations in `src/solvers/evolutionary/` are being progressively refactored into the unified header-only `opt::` API under `include/opt/`.

---

## Features

### Modern Header-Only Library (`include/opt/`)
- **Core (`opt::core`)**
  - Eigen-backed `Vector` / `Matrix` type aliases, `Bounds`, and `SingleObjectiveResult`
  - Seeded random number generator (`Random`) with uniform and Gaussian sampling
  - Central-difference numerical gradient (`numerical_gradient`)
- **Gradient-Based Solvers (`opt::solvers`)**
  - Gradient Descent (`GradientDescent`)
  - Adam (`ADAM`)
- **Evolutionary & Metaheuristic Solvers (`opt::solvers`)**
  - Differential Evolution (`DE`)
  - Particle Swarm Optimization (`PSO`)
  - Simulated Annealing (`SimulatedAnnealing`)
- **Single-Objective Benchmarks (`opt::benchmarks`)**
  - `Sphere`, `Rastrigin`, `Rosenbrock`, `Ackley`, `Himmelblau`
- **Statistics (`opt::stats`)**
  - `Gaussian` distribution (`sample`, `sample_vector`, `log_pdf`, `cdf`)
  - Time-series and model-selection utilities (`log_returns`, `avg`, `var`, `aic`, `bic`)

### Legacy Research Implementations (`src/solvers/evolutionary/`)
Standalone pre-refactor C++ implementations (not yet integrated into the CMake targets or unified `opt::` API):
- Multi-objective portfolio optimization: **NSGA-II**, **MOEA/D**, **SPEA2**, **SMS-EMOA**
- Single-objective metaheuristics: **GA**, **WOA**, **WOAmM**, plus earlier standalone versions of **DE**, **PSO**, and **SA**

---

## Requirements

- C++20-compatible compiler (Clang or GCC)
- CMake ≥ 3.20
- [Eigen](https://eigen.tuxfamily.org/) 5.0.1 (bundled under `external/eigen-5.0.1`)

---

## Quick Start

### Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

This builds the example executables (`benchmark_run`, `test_stats`, `test_eigen`) in `build/`.

### Run the Benchmark CLI

Run interactively:

```bash
./build/benchmark_run
```

Or directly via CLI arguments (`./benchmark_run <solver> <problem> [dim]`):

```bash
./build/benchmark_run all rastrigin 5
```

Example output:

```text
=== Comparison on Rastrigin (5D) ===
Solver                          Best Value       Iters   Time (ms)
------------------------------------------------------------------
Differential Evolution          0.0000e+00        1000        4.86
Particle Swarm (PSO)            1.9899e+00        1000        5.50
Simulated Annealing             1.1028e+01        1000        6.16
Gradient Descent                8.2482e+01         500        0.20
ADAM                            3.3828e+01         500        0.24
```

Available solvers: `de`, `pso`, `sa`, `gd`, `adam`, `all`  
Available problems: `sphere`, `rastrigin`, `rosenbrock`, `ackley`, `himmelblau`

---

## Library Usage

`opt_core` is an `INTERFACE` (header-only) CMake target. Link against it and include the headers you need:

```cpp
#include "opt/benchmarks/singleobjective/rosenbrock.hpp"
#include "opt/solvers/evolutionary/de.hpp"
#include <iostream>

int main() {
    opt::benchmarks::Rosenbrock problem(5);
    opt::solvers::DE solver(/*max_gen=*/1000, /*pop=*/40, /*cr=*/0.8, /*f=*/0.5);

    auto result = solver.minimize(problem);

    std::cout << "Best value  : " << result.best_value << "\n";
    std::cout << "Best params : " << result.best_params.transpose() << "\n";
    std::cout << "Iterations  : " << result.iterations << "\n";
    return 0;
}
```

Any custom problem works with all single-objective solvers as long as it provides:
- `int dimension() const`
- `const opt::core::Bounds& bounds() const`
- `double evaluate(const opt::core::Vector& x) const`

---

## Project Structure

```text
quant-opt/
├── CMakeLists.txt
├── external/
│   └── eigen-5.0.1/          # Bundled Eigen headers (MPL-2.0)
├── include/opt/
│   ├── core/                 # Types, Bounds, RNG, numerical gradient
│   ├── solvers/
│   │   ├── gradient/         # Gradient Descent, Adam
│   │   └── evolutionary/     # DE, PSO, Simulated Annealing
│   ├── benchmarks/
│   │   └── singleobjective/  # Ackley, Himmelblau, Rastrigin, Rosenbrock, Sphere
│   └── stats/                # Gaussian distribution & descriptive/TS stats
├── src/
│   ├── examples/             # benchmark_run, test_stats, test_eigen
│   └── solvers/evolutionary/ # Legacy standalone implementations (to be refactored)
└── tests/                    # Planned unit test suite
```

---

## Roadmap

- [x] Core types, seeded RNG, and numerical gradient (`opt::core`)
- [x] Single-objective gradient solvers (Gradient Descent, Adam)
- [x] Single-objective evolutionary solvers (DE, PSO, Simulated Annealing)
- [x] Single-objective benchmark suite & unified comparison CLI
- [x] Basic statistics and Gaussian distribution utilities (`opt::stats`)
- [ ] Unit test suite under `tests/` and CI workflow
- [ ] Refactor multi-objective evolutionary algorithms (NSGA-II, MOEA/D, SPEA2, SMS-EMOA) into `include/opt/`
- [ ] Multi-objective benchmark problems (e.g., ZDT / DTLZ suites)
- [ ] Quantitative finance & portfolio optimization models (`src/models/`, `src/finance/`)

---

## References

All algorithms in this repository are independent C++ implementations based on the following published works:

- **Differential Evolution (DE):** R. Storn and K. Price, *"Differential Evolution – A Simple and Efficient Heuristic for Global Optimization over Continuous Spaces,"* Journal of Global Optimization, vol. 11, pp. 341–359, 1997.
- **Particle Swarm Optimization (PSO):** J. Kennedy and R. Eberhart, *"Particle Swarm Optimization,"* Proc. IEEE International Conference on Neural Networks (ICNN), vol. 4, pp. 1942–1948, 1995.
- **Simulated Annealing (SA):** S. Kirkpatrick, C. D. Gelatt Jr., and M. P. Vecchi, *"Optimization by Simulated Annealing,"* Science, vol. 220, no. 4598, pp. 671–680, 1983.
- **Adam:** D. P. Kingma and J. Ba, *"Adam: A Method for Stochastic Optimization,"* Proc. International Conference on Learning Representations (ICLR), 2015.
- **NSGA-II** *(legacy)*: K. Deb, A. Pratap, S. Agarwal, and T. Meyarivan, *"A Fast and Elitist Multiobjective Genetic Algorithm: NSGA-II,"* IEEE Transactions on Evolutionary Computation, vol. 6, no. 2, pp. 182–197, 2002.
- **MOEA/D** *(legacy)*: Q. Zhang and H. Li, *"MOEA/D: A Multiobjective Evolutionary Algorithm Based on Decomposition,"* IEEE Transactions on Evolutionary Computation, vol. 11, no. 6, pp. 712–731, 2007.
- **SPEA2** *(legacy)*: E. Zitzler, M. Laumanns, and L. Thiele, *"SPEA2: Improving the Strength Pareto Evolutionary Algorithm,"* TIK-Report No. 103, ETH Zurich, 2001.
- **SMS-EMOA** *(legacy)*: N. Beume, B. Naujoks, and M. Emmerich, *"SMS-EMOA: Multiobjective Selection Based on Dominated Hypervolume,"* European Journal of Operational Research, vol. 181, no. 3, pp. 1653–1669, 2007.
- **Whale Optimization Algorithm (WOA)** *(legacy)*: S. Mirjalili and A. Lewis, *"The Whale Optimization Algorithm,"* Advances in Engineering Software, vol. 95, pp. 51–67, 2016.
- **WOAmM** *(legacy)*: S. Chakraborty, A. K. Saha, S. Sharma, S. Mirjalili, and R. Chakraborty, *"A Novel Enhanced Whale Optimization Algorithm for Global Optimization,"* Computers & Industrial Engineering, vol. 153, 107086, 2021 (mutualism phase inspired by Symbiotic Organisms Search: M.-Y. Cheng and D. Prayogo, *Computers & Structures*, vol. 139, pp. 98–112, 2014).

---

## Third-Party Libraries & License

- **Eigen** (`external/eigen-5.0.1`) is primarily licensed under the **Mozilla Public License 2.0 (MPL-2.0)**; see `external/eigen-5.0.1/COPYING.README` for details.
- **quant-opt**: *(Add a `LICENSE` file—such as MIT or Apache-2.0—to specify the license for your own code.)*
