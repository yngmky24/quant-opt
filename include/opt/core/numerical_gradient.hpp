#pragma once
#include "opt/core/types.hpp"

namespace opt::core {
  template<typename Problem>
  Vector numerical_gradient(const Problem& problem, const Vector& x, double h = 1e-7) {
    int dim = x.size();
    Vector grad(dim);
    Vector x_temp = x;
    
    for (int d = 0; d < dim; d++) {
      x_temp[d] = x[d] + h;
      double f_plus = problem.evaluate(x_temp);

      x_temp[d] = x[d] - h;
      double f_minus = problem.evaluate(x_temp);

      grad[d] = (f_plus - f_minus) / (2 * h);

      x_temp[d] = x[d];
    }
    return grad;
  }
} // namespace opt::core
