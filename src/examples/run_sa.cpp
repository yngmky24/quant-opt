#include "opt/benchmarks/singleobjective/rastrigin.hpp"
#include "opt/benchmarks/singleobjective/sphere.hpp"
#include "opt/core/types.hpp"
#include "opt/solvers/evolutionary/sa.hpp"
#include <ios>
#include <iostream>
#include <iomanip>

int main() {
  // 1. Create a 5-dimensional Sphere benchmark problem
  opt::benchmarks::Sphere sphere(1);
    // Create a 5-dimensional Rastrigin benchmark problem
  opt::benchmarks::Rastrigin rastrigin(1);

  // 2. Configure and instantiate DE solver
  opt::solvers::SimulatedAnnealing solver(1000,50,1000,0.98,0.1);

  std::cout << "Running Simulated Annealing on 5D Rastrigin problem...\n";
  
  // 3. Run DE algorithm
  opt::core::SingleObjectiveResult result = solver.minimize(rastrigin);

  // 4. Print results
  std::cout << std::scientific << std::setprecision(6);
  std::cout << "Optimization Result:\n";
  std::cout << "Best Value: " << result.best_value << "\n";
  std::cout << "Iterations: " << result.iterations << "\n";
  std::cout << "Best Parameters: [" << result.best_params.transpose() << "]\n";
  std::cout << "Convergence History:\n";
  for (int gen = 0; gen < result.iterations; gen+=100) {
    std::cout << "Gen " << std::setw(4) << gen << ": Best = " << result.history[gen] << "\n";
  }
  std::cout << "Gen " << std::setw(4) << result.iterations << ": Best = " << result.best_value << "\n";
  return 0;
}
