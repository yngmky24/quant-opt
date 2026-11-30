#pragma once
#include "opt/core/random.hpp"
#include "opt/core/types.hpp"
#include <cmath>

namespace opt::stats {

  struct Gaussian{
    static constexpr double LOG_2PI = 1.8378770664093453; // std::log(2 * pi)

    static double sample(core::Random& rng, double mu = 0.0, double sigma = 1.0) {
      return rng.gaussian(mu, sigma);
    }

    static core::Vector sample_vector(core::Random& rng, int size, double mu = 0.0, double sigma = 1.0) {
      core::Vector out(size);
      for(int i = 0; i < size; i++) {
        out[i] = rng.gaussian(mu, sigma);
      }
      return out;
    }

    static double log_pdf(double z) {
      return -0.5 * (LOG_2PI + z * z);
    }

    static double log_pdf(double x, double mu, double sigma) {
      const double z = (x - mu) / sigma;
      return -0.5 * LOG_2PI - std::log(sigma) - 0.5 * z * z;
    }

    static double cdf(double z) {
      return 0.5 * std::erfc(-z / std::sqrt(2.0));
    }
  };

  
} // namespace opt::stats
