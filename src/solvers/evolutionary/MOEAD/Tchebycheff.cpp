#include "Tchebycheff.hpp"
#include <cmath>
#include <cfloat>

using std::abs;

double Tchebycheff::operator()
  (
  const vector<double>& f, 
  const vector<double>& lambda, 
  const vector<double>& z
  ) 
  
{
  double tcheby = -DBL_MAX;
  for (int n = 0; n < f.size(); n++) {
    double diff = abs(f[n] - z[n]);
    double feval = lambda[n] * diff;
    if (feval > tcheby) {
      tcheby = feval;
    }
  }
  return tcheby;
}