#pragma once
#include "Eigen/Core"
#include "opt/core/types.hpp"
#include <cmath>
#include <numbers>

namespace opt::benchmarks {

  struct Rastrigin {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    Rastrigin(int dimension = 2, double range = 5.12) 
    : dim(dimension), 
      search_bounds(core::Bounds::uniform(dimension, -range, range)) {}

    double evaluate(const core::Vector& x) const {      
      constexpr double two_pi = 2.0 * std::numbers::pi;
      return 10.0 * dim + (x.array().square() - 10.0 * (two_pi * x.array()).cos()).sum();
    }

    core::Bounds bounds() const{
      return search_bounds;
    }

    int dimension() const{
      return dim;
    }
  };

} // namespace opt::benchmark
