#pragma once
#include "opt/core/types.hpp"
#include "opt/core/numerical_gradient.hpp"
#include "opt/core/random.hpp"

namespace opt::solvers {
  class GradientDescent {
  private:
    int max_iter; // maximum number of iterations
    double alpha; // step length (alpha)
    
    enum class init_method { Random, Zeros };
    init_method method;

    core::Random rng; // random number generator

    double f_x;
  public:
    GradientDescent(
      int max_iter = 500,
      double alpha = 0.01,
      init_method method  = GradientDescent::init_method::Random,
      int seed = 24
    ):max_iter(max_iter), 
    alpha(alpha), 
    method(method), 
    rng(seed) {}

    template<typename Problem>
    opt::core::SingleObjectiveResult minimize(const Problem& problem) {
      opt::core::SingleObjectiveResult result;
      result.history.reserve(max_iter);

      int dim = problem.dimension();
      opt::core::Bounds bounds = problem.bounds();

      // ----- Gradient descent method -----
      // x_(k+1) = x_(k) - [alpha * f'(x_k)]
      // -----------------------------------
      core::Vector x(dim);
      core::Vector x_new(dim);

      // Initialization
      method==init_method::Random ? x = rng.uniform_vector(bounds) : x.setZero();

      for(int iter = 0; iter < max_iter; iter++) {        
        x_new = x - (alpha * opt::core::numerical_gradient(problem, x));
        x = x_new;

        f_x = problem.evaluate(x);
        result.history.push_back(f_x);
      }
      // return final solution
      result.best_params = x;
      result.best_value = f_x;
      result.iterations = max_iter;
      return result;
    } // opt::core::SingleObjectiveResult minimize()
  };
} // namespace opt::solvers
