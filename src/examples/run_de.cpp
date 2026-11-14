#include "opt/benchmarks/singleobjective/rastrigin.hpp"
#include "opt/benchmarks/singleobjective/sphere.hpp"
#include "opt/core/types.hpp"
#include "opt/solvers/evolutionary/de.hpp"
#include <ios>
#include <iostream>
#include <iomanip>

int main() {
  // 1. Create a 5-dimensional Sphere benchmark problem
  opt::benchmarks::Sphere sphere(5);
    // Create a 5-dimensional Rastrigin benchmark problem
  opt::benchmarks::Rastrigin rastrigin(5);

  // 2. Configure and instantiate solver
  opt::solvers::DE solver(1000, 40, 0.8, 0.5);

  std::cout << "Running Differential Evolution on 5D Rastrigin problem...\n";
  
  // 3. Run algorithm
  opt::core::SingleObjectiveResult result = solver.minimize(rastrigin);

  // 4. Print results
  std::cout << std::scientific << std::setprecision(6);
  std::cout << "Optimization Result:\n";
  std::cout << "Best Value: " << result.best_value << "\n";
  std::cout << "Iterations: " << result.iterations << "\n";
  std::cout << "Best Parameters: [" << result.best_params.transpose() << "]\n";
  std::cout << "Convergence History:\n";
  for (int gen = 0; gen < result.iterations; gen+=200) {
    std::cout << "Gen " << std::setw(4) << gen << ": Best = " << result.history[gen] << "\n";
  }
  std::cout << "Gen " << std::setw(4) << result.iterations << ": Best = " << result.best_value << "\n";
  return 0;
}
