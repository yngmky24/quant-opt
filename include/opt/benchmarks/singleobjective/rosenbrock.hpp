#pragma once
#include "opt/core/types.hpp"

namespace opt::benchmarks {

  struct Rosenbrock {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    explicit Rosenbrock(int dimension = 2, double range = 5.0) 
    : dim(dimension), 
      search_bounds(core::Bounds::uniform(dimension, -range, range)) {}

    double evaluate(const core::Vector& x) const {     
      double running_sum = 0.0;
      for (int i = 0; i < x.size()-1; i++) {
        const double a = x[i + 1] - x[i] * x[i];
        const double b = 1.0 - x[i];
        running_sum += 100.0 * a * a + b * b;
      }
      return running_sum;
    }

    const core::Bounds& bounds() const { return search_bounds; }

    int dimension() const { return dim; }
  };

} // namespace opt::benchmark
