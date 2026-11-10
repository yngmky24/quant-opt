#pragma once
#include <Eigen/Dense>
#include <vector>
#include <limits>


namespace opt::core {

  // Type aliases
  using Vector = Eigen::VectorXd;
  using Matrix = Eigen::MatrixXd;
  

  // Search space boundaries
  struct Bounds {
    Vector lower;
    Vector upper;
  
    // Creates uniform bounds for all dimensions
    // e.g. Bounds::uniform(10, -5.0, 5.0) for a 10D problem
    static Bounds uniform(int dim, double lower_val, double upper_val) {
      return Bounds{
        Vector::Constant(dim, lower_val),
        Vector::Constant(dim, upper_val)
      };
    }
  };

  struct SingleObjectiveResult {
    Vector best_params;
    double best_value{std::numeric_limits<double>::infinity()};
    int iterations{0};
    std::vector<double> history;
  };
  
} // namespace opt::core
