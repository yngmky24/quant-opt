#pragma once
#include "opt/core/types.hpp"
#include "opt/core/numerical_gradient.hpp"
#include "opt/core/random.hpp"
#include <vector>

namespace opt::solvers {
  class ADAM {
  private:
    int max_iter; // maximum number of iterations
    double alpha; // step length (alpha)
    double beta;  // momentum decay rate
    double gamma; // squared gradient decay rate
    
    enum class init_method { Random, Zeros };
    init_method method;
    
    double epsilon;
    
    core::Random rng; // random number generator

    double f_x;

  public:
    ADAM(
      int max_iter = 500,
      double alpha = 0.001,
      double beta = 0.9,
      double gamma = 0.999,
      init_method method  = ADAM::init_method::Random,
      double epsilon = 1e-8,
      int seed = 24
    ):
    max_iter(max_iter),
    alpha(alpha),
    beta(beta),
    gamma(gamma),
    method(method),
    epsilon(epsilon),
    rng(seed) {}

    template<typename Problem>
    opt::core::SingleObjectiveResult minimize(const Problem& problem) {
      opt::core::SingleObjectiveResult result;
      result.history.reserve(max_iter);

      int dim = problem.dimension();
      opt::core::Bounds bounds = problem.bounds();

      // Initialization
      core::Vector x(dim); // position vector 
      method==init_method::Random ? x = rng.uniform_vector(bounds) : x.setZero(); // set initial position
      core::Vector m = core::Vector::Zero(dim); // 1st moment vector (momentum)
      core::Vector v = core::Vector::Zero(dim); // 2nd moment vector (squared gradient scaling)

      for(int iter = 0; iter < max_iter; iter++) {       
        // Compute gradient
        core::Vector gradient = core::numerical_gradient(problem, x);

        // Update biased 1st moment estimate
        m = (beta * m) + (1 - beta) * gradient;
        
        // Update biased 2nd raw moment estimate
        v = (gamma * v) + (1 - gamma) * gradient.cwiseProduct(gradient);
        
        // Bias correction
        double bias1 = 1.0 - std::pow(beta, iter + 1);
        double bias2 = 1.0 - std::pow(gamma, iter + 1);
        // Compute bias-corrected 1st moment estimate
        core::Vector m_hat = m / bias1;
        // Compute bias-corrected 2nd raw moment estimate
        core::Vector v_hat = v / bias2;
        
        // Update position
        x = x.array() - (alpha * (m_hat.array() / (v_hat.array().sqrt() + epsilon)));

        // Clamp to bounds
        x = x.cwiseMax(bounds.lower).cwiseMin(bounds.upper);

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
