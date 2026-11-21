#pragma once
#include "opt/core/types.hpp"

namespace opt::benchmarks {

  struct Himmelblau {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    explicit Himmelblau()
    : dim(2), 
    search_bounds(core::Bounds::uniform(2, -5.0, 5.0)) {}

    double evaluate(const core::Vector& x) const {
      const double a = x[0] * x[0] + x[1] - 11.0;
      const double b = x[0] + x[1] * x[1] - 7.0;
      return a * a + b * b;
    }

    const core::Bounds& bounds() const { return search_bounds; }

    int dimension() const { return dim; }
  };

} // namespace opt::benchmark
