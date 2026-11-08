#include "WeightedSum.hpp"

double WeightedSum::operator()
  (
  const vector<double>& f,
  const vector<double>& lambda
  )

{
  double ws = f[0] * lambda[0] - f[1] * lambda[1];
  return ws;
}