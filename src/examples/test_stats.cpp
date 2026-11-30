#include "opt/core/random.hpp"
#include "opt/core/types.hpp"
#include "opt/stats/distributions.hpp"
#include "opt/stats/stats.hpp"

#include <cmath>
#include <iomanip>
#include <iostream>

int main() {
  opt::core::Random rng(24);

  // 1. Generate synthetic Gaussian log-returns and reconstruct price series
  const int n_returns = 250;
  const double true_mu = 0.0005;
  const double true_sigma = 0.02;

  const opt::core::Vector simulated_returns =
      opt::stats::Gaussian::sample_vector(rng, n_returns, true_mu, true_sigma);

  opt::core::Vector prices(n_returns + 1);
  prices[0] = 100.0;
  for (int t = 1; t < prices.size(); ++t) {
    prices[t] = prices[t - 1] * std::exp(simulated_returns[t - 1]);
  }

  // 2. Recover log-returns from prices and compute sample statistics
  const opt::core::Vector returns = opt::stats::log_returns(prices);
  const double recovery_err = (returns - simulated_returns).norm();

  const double sample_mean = opt::stats::avg(returns);
  const double sample_var = opt::stats::var(returns);
  const double sample_std = std::sqrt(sample_var);

  // 3. Compute Gaussian log-likelihood, AIC, and BIC (k = 2: mu, sigma^2)
  double log_likelihood = 0.0;
  for (Eigen::Index i = 0; i < returns.size(); ++i) {
    log_likelihood += opt::stats::Gaussian::log_pdf(returns[i], sample_mean, sample_std);
  }

  const int num_params = 2;
  const int n_obs = static_cast<int>(returns.size());
  const double aic_val = opt::stats::aic(log_likelihood, num_params);
  const double bic_val = opt::stats::bic(log_likelihood, num_params, n_obs);

  // 4. Print results & quick sanity checks
  std::cout << std::fixed << std::setprecision(6);
  std::cout << "=== Stats & Distributions Sanity Check ===\n";
  std::cout << "Observations        : " << n_obs << "\n";
  std::cout << "First 5 Log-Returns : [" << returns.head(5).transpose() << "]\n";
  std::cout << "Log-Return Err Norm : " << std::scientific << recovery_err << std::fixed << "\n\n";

  std::cout << "Sample Mean         : " << sample_mean << " (true: " << true_mu << ")\n";
  std::cout << "Sample Variance     : " << sample_var << " (true: " << true_sigma * true_sigma << ")\n";
  std::cout << "Sample Std Dev      : " << sample_std << " (true: " << true_sigma << ")\n\n";

  std::cout << "Gaussian Log-Lik    : " << log_likelihood << "\n";
  std::cout << "AIC (k = " << num_params << ")         : " << aic_val << "\n";
  std::cout << "BIC (k = " << num_params << ")         : " << bic_val << "\n\n";

  std::cout << "Gaussian CDF(0.0)   : " << opt::stats::Gaussian::cdf(0.0) << " (expected: 0.500000)\n";
  std::cout << "Student-t(df=5.0)   : " << rng.student_t(5.0) << "\n";

  return 0;
}
