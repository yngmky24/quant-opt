#pragma once
#include "opt/core/types.hpp"
#include <numbers>

namespace opt::benchmarks {

  struct Rastrigin {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    explicit Rastrigin(int dimension = 2, double range = 5.12) 
    : dim(dimension), 
      search_bounds(core::Bounds::uniform(dimension, -range, range)) {}

    double evaluate(const core::Vector& x) const {      
      constexpr double two_pi = 2.0 * std::numbers::pi;
      return 10.0 * dim + (x.array().square() - 10.0 * (two_pi * x.array()).cos()).sum();
    }

    const core::Bounds& bounds() const { return search_bounds; }

    int dimension() const { return dim; }
  };

} // namespace opt::benchmark
