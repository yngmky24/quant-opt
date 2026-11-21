#pragma once
#include "opt/core/types.hpp"
#include <numbers>

namespace opt::benchmarks {

  struct Ackley {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    explicit Ackley(const int dimension = 2, double range = 5.0) 
    : dim(dimension),
    search_bounds(core::Bounds::uniform(dimension, -range, range)) {}

    double evaluate(const core::Vector& x) const {
      constexpr double a = 20.0;
      constexpr double b = 0.2;
      constexpr double c = 2.0 * std::numbers::pi;
      const double inv_d = 1.0 / static_cast<double>(x.size());

      const double term1 = -a * std::exp(-b * std::sqrt(inv_d * x.squaredNorm()));
      const double term2 = -std::exp(inv_d * (c * x.array()).cos().sum());

      return term1 + term2 + a + std::numbers::e;
    }

    const core::Bounds& bounds() const { return search_bounds; }

    int dimension() const { return dim; }
  };

} // namespace opt::benchmark
