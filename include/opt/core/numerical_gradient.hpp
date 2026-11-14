#pragma once
#include "opt/core/types.hpp"

namespace opt::core {
  template<typename Problem>
  Vector numerical_gradient(const Problem& problem, const Vector& x, double h = 1e7) {
    int dim = x.size();
    Vector grad(dim);
    
    for (int d = 0; d < dim; d++) {
      double f_plus = problem.evaluate(x[d]+h);
      double f_minus = problem.evaluate(x[d]-h);
      grad[d] = (f_plus - f_minus)/2*h;
    }

    return grad;
  }
} // namespace opt::core
