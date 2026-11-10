#include "opt/benchmarks/singleobjective/sphere.hpp"
#include "opt/core/types.hpp"
#include "opt/solvers/evolutionary/de.hpp"
#include <ios>
#include <iostream>
#include <iomanip>

int main() {
  // 1. Create a 5-dimensional Sphere benchmark problem
  opt::benchmarks::Sphere sphere(5);

  // 2. Configure and instantiate DE solver
  opt::solvers::DE de(1000, 40, 0.8, 0.5);

  std::cout << "Running Differential Evolution on 5D Sphere problem...\n";
  
  // 3. Run DE algorithm
  opt::core::SingleObjectiveResult result = de.minimize(sphere);

  // 4. Print results
  std::cout << std::scientific << std::setprecision(6);
  std::cout << "Optimization Result:\n";
  std::cout << "Best Value: " << result.best_value << "\n";
  std::cout << "Iterations: " << result.iterations << "\n";
  std::cout << "Best Parameters: [" << result.best_params.transpose() << "]\n";
  return 0;
}
