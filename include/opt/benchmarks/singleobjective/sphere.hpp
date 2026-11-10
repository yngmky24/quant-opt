#pragma once
#include "opt/core/types.hpp"


namespace opt::benchmarks {

  struct Sphere {
    int dim;
    core::Bounds search_bounds;

    // Constructor
    Sphere(int dimension = 2, double range = 5.12) 
    : dim(dimension), 
      search_bounds(core::Bounds::uniform(dimension, -range, range)) {}

    double evaluate(const core::Vector& x) const {
      return x.squaredNorm();
    }

    core::Bounds bounds() const{
      return search_bounds;
    }

    int dimension() const{
      return dim;
    }
  };

} // namespace opt::benchmark
