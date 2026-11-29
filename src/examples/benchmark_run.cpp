#include "opt/benchmarks/singleobjective/ackley.hpp"
#include "opt/benchmarks/singleobjective/himmelblau.hpp"
#include "opt/benchmarks/singleobjective/rastrigin.hpp"
#include "opt/benchmarks/singleobjective/rosenbrock.hpp"
#include "opt/benchmarks/singleobjective/sphere.hpp"
#include "opt/core/types.hpp"
#include "opt/solvers/evolutionary/de.hpp"
#include "opt/solvers/evolutionary/pso.hpp"
#include "opt/solvers/evolutionary/sa.hpp"
#include "opt/solvers/gradient/adam.hpp"
#include "opt/solvers/gradient/gradient_descent.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;

std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

template <typename Solver, typename Problem>
std::pair<opt::core::SingleObjectiveResult, double>
run_timed(Solver& solver, Problem& problem) {
    const auto start = Clock::now();
    auto result = solver.minimize(problem);
    const auto end = Clock::now();
    const double elapsed_ms =
        std::chrono::duration<double, std::milli>(end - start).count();
    return {result, elapsed_ms};
}

void print_detailed_result(const std::string& solver_name,
                           const std::string& problem_name,
                           int dim,
                           const opt::core::SingleObjectiveResult& result,
                           double elapsed_ms) {
    std::cout << "\n========================================\n";
    std::cout << "Solver  : " << solver_name << "\n";
    std::cout << "Problem : " << problem_name << " (" << dim << "D)\n";
    std::cout << "========================================\n";
    std::cout << std::scientific << std::setprecision(6);
    std::cout << "Best Value      : " << result.best_value << "\n";
    std::cout << "Iterations      : " << result.iterations << "\n";
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Elapsed Time    : " << elapsed_ms << " ms\n";
    std::cout << std::scientific << std::setprecision(4);
    std::cout << "Best Parameters : [" << result.best_params.transpose() << "]\n";

    if (!result.history.empty()) {
        std::cout << "\nConvergence History:\n";
        const int total = static_cast<int>(result.history.size());
        const int step = std::max(1, total / 5);
        for (int i = 0; i < total; i += step) {
            std::cout << "  Iter " << std::setw(4) << i
                      << " : " << result.history[i] << "\n";
        }
        std::cout << "  Iter " << std::setw(4) << total
                  << " : " << result.best_value << "\n";
    }
}

template <typename Problem>
void compare_all_solvers(Problem& problem, const std::string& problem_name) {
    struct Row {
        std::string name;
        opt::core::SingleObjectiveResult result;
        double ms;
    };

    std::vector<Row> rows;

    {
        opt::solvers::DE solver(1000, 40, 0.8, 0.5);
        auto [res, ms] = run_timed(solver, problem);
        rows.push_back({"Differential Evolution", res, ms});
    }
    {
        opt::solvers::PSO solver;
        auto [res, ms] = run_timed(solver, problem);
        rows.push_back({"Particle Swarm (PSO)", res, ms});
    }
    {
        opt::solvers::SimulatedAnnealing solver(1000, 50, 1000.0, 0.98, 0.1);
        auto [res, ms] = run_timed(solver, problem);
        rows.push_back({"Simulated Annealing", res, ms});
    }
    {
        opt::solvers::GradientDescent solver(500, 0.01);
        auto [res, ms] = run_timed(solver, problem);
        rows.push_back({"Gradient Descent", res, ms});
    }
    {
        opt::solvers::ADAM solver(500, 0.1);
        auto [res, ms] = run_timed(solver, problem);
        rows.push_back({"ADAM", res, ms});
    }

    std::cout << "\n=== Comparison on " << problem_name
              << " (" << problem.dimension() << "D) ===\n";
    std::cout << std::left << std::setw(26) << "Solver"
              << std::right << std::setw(16) << "Best Value"
              << std::setw(12) << "Iters"
              << std::setw(12) << "Time (ms)" << "\n";
    std::cout << std::string(66, '-') << "\n";

    for (const auto& row : rows) {
        std::cout << std::left << std::setw(26) << row.name
                  << std::right << std::scientific << std::setprecision(4)
                  << std::setw(16) << row.result.best_value
                  << std::setw(12) << row.result.iterations
                  << std::fixed << std::setprecision(2)
                  << std::setw(12) << row.ms << "\n";
    }
}

template <typename Problem>
bool dispatch_solver(Problem& problem,
                     const std::string& problem_name,
                     const std::string& solver_key) {
    if (solver_key == "de" || solver_key == "1") {
        opt::solvers::DE solver(1000, 40, 0.8, 0.5);
        auto [res, ms] = run_timed(solver, problem);
        print_detailed_result("Differential Evolution (DE)", problem_name, problem.dimension(), res, ms);
    } else if (solver_key == "pso" || solver_key == "2") {
        opt::solvers::PSO solver;
        auto [res, ms] = run_timed(solver, problem);
        print_detailed_result("Particle Swarm Optimization (PSO)", problem_name, problem.dimension(), res, ms);
    } else if (solver_key == "sa" || solver_key == "3") {
        opt::solvers::SimulatedAnnealing solver(1000, 50, 1000.0, 0.98, 0.1);
        auto [res, ms] = run_timed(solver, problem);
        print_detailed_result("Simulated Annealing (SA)", problem_name, problem.dimension(), res, ms);
    } else if (solver_key == "gd" || solver_key == "4") {
        opt::solvers::GradientDescent solver(500, 0.01);
        auto [res, ms] = run_timed(solver, problem);
        print_detailed_result("Gradient Descent (GD)", problem_name, problem.dimension(), res, ms);
    } else if (solver_key == "adam" || solver_key == "5") {
        opt::solvers::ADAM solver(500, 0.1);
        auto [res, ms] = run_timed(solver, problem);
        print_detailed_result("ADAM", problem_name, problem.dimension(), res, ms);
    } else if (solver_key == "all" || solver_key == "6") {
        compare_all_solvers(problem, problem_name);
    } else {
        std::cerr << "Unknown solver: " << solver_key << "\n";
        return false;
    }
    return true;
}

bool dispatch_problem(const std::string& solver_key,
                      const std::string& problem_key,
                      int dim) {
    if (problem_key == "sphere" || problem_key == "1") {
        opt::benchmarks::Sphere problem(dim);
        return dispatch_solver(problem, "Sphere", solver_key);
    } else if (problem_key == "rastrigin" || problem_key == "2") {
        opt::benchmarks::Rastrigin problem(dim);
        return dispatch_solver(problem, "Rastrigin", solver_key);
    } else if (problem_key == "rosenbrock" || problem_key == "3") {
        if (dim < 2) {
            std::cerr << "Rosenbrock requires dimension >= 2 (using 2).\n";
            dim = 2;
        }
        opt::benchmarks::Rosenbrock problem(dim);
        return dispatch_solver(problem, "Rosenbrock", solver_key);
    } else if (problem_key == "ackley" || problem_key == "4") {
        opt::benchmarks::Ackley problem(dim);
        return dispatch_solver(problem, "Ackley", solver_key);
    } else if (problem_key == "himmelblau" || problem_key == "5") {
        opt::benchmarks::Himmelblau problem;
        return dispatch_solver(problem, "Himmelblau", solver_key);
    } else {
        std::cerr << "Unknown problem: " << problem_key << "\n";
        return false;
    }
}

void print_usage() {
    std::cout << "Usage:\n"
              << "  ./benchmark_run                          (interactive menu)\n"
              << "  ./benchmark_run <solver> <problem> [dim] (CLI mode)\n\n"
              << "Solvers : de | pso | sa | gd | adam | all\n"
              << "Problems: sphere | rastrigin | rosenbrock | ackley | himmelblau\n";
}

} // namespace

int main(int argc, char* argv[]) {
    // CLI mode: ./benchmark_run <solver> <problem> [dim]
    if (argc >= 3) {
        const std::string solver_key = to_lower(argv[1]);
        const std::string problem_key = to_lower(argv[2]);
        const int dim = (argc >= 4) ? std::stoi(argv[3]) : 5;
        return dispatch_problem(solver_key, problem_key, dim) ? 0 : 1;
    }

    if (argc == 2 && (std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help")) {
        print_usage();
        return 0;
    }

    // Interactive mode
    std::string problem_choice;
    std::string solver_choice;
    int dim = 5;

    std::cout << "=== Quant-Opt Single-Objective Benchmark Runner ===\n\n";
    std::cout << "Select Problem:\n"
              << "  1. Sphere\n"
              << "  2. Rastrigin\n"
              << "  3. Rosenbrock\n"
              << "  4. Ackley\n"
              << "  5. Himmelblau (2D)\n"
              << "Choice (number or name): ";
    std::cin >> problem_choice;
    problem_choice = to_lower(problem_choice);

    if (problem_choice != "5" && problem_choice != "himmelblau") {
        std::cout << "Enter dimension (e.g. 2, 5, 10): ";
        std::cin >> dim;
        if (dim < 1) dim = 2;
    }

    std::cout << "\nSelect Solver:\n"
              << "  1. Differential Evolution (DE)\n"
              << "  2. Particle Swarm Optimization (PSO)\n"
              << "  3. Simulated Annealing (SA)\n"
              << "  4. Gradient Descent (GD)\n"
              << "  5. ADAM\n"
              << "  6. Compare ALL Solvers\n"
              << "Choice (number or name): ";
    std::cin >> solver_choice;
    solver_choice = to_lower(solver_choice);

    return dispatch_problem(solver_choice, problem_choice, dim) ? 0 : 1;
}
