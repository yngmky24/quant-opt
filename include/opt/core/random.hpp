#pragma once
#include "opt/core/types.hpp"
#include <random>

namespace opt::core{
  class Random {
  private:
    std::mt19937_64 engine;
  
  public:
    explicit Random(unsigned int seed = 24): engine(seed) {}

    // 1. Uniform double in [min, max)
    double uniform(double min = 0.0, double max = 1.0) {
      std::uniform_real_distribution<double> dist(min, max);
      return dist(engine);
    }

    // 2. Uniform integer in [min, max]
    int uniform_int(int min, int max) {
      std::uniform_int_distribution<int> dist(min, max);
      return dist(engine);
    }

    // 3. Generate a random Vector within problem bounds
    Vector uniform_vector(const Bounds& bounds) {
      int dim = bounds.lower.size();
      Vector v(dim);
      for (int d = 0; d < dim; d++) {
        v[d] = uniform(bounds.lower[d], bounds.upper[d]);
      }
      return v;
    } 

    // 4. Generate random number from distribution
    double gaussian(double mu = 0.0, double sigma = 1.0) {
      std::normal_distribution<double> dist(mu, sigma);
      return dist(engine);
    }

    double student_t(double df) {
      std::student_t_distribution<double> dist(df);
      return dist(engine);
    }
  };
} // namespace opt::core
