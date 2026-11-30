#pragma once
#include "opt/core/types.hpp"
#include <cmath>

namespace opt::stats {

  inline core::Vector log_returns(const core::Vector& prices) {
    const auto n = prices.size();
    return (prices.tail(n - 1).array() / prices.head(n - 1 ).array()).log().matrix();
  }

  inline double avg(const core::Vector& data) {
    return data.mean();
  }

  inline double var(const core::Vector& data, int ddof = 1) {
    const double m = avg(data);
    return (data.array() - m).square().sum() / static_cast<double>(data.size() - ddof);
  }

  inline double aic(double log_likelihood, int p) {
    return -2.0*log_likelihood + 2 * p;
  }

  inline double bic(double log_likelihood, int p, int N) {
    return -2.0*log_likelihood + p * std::log(static_cast<double>(N));
  }

} // namespace opt::stats
