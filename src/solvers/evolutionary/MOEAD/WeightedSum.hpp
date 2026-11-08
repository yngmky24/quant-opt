#pragma once
#include <vector>
using std::vector;

class WeightedSum {
  public:
  double operator()
    (
    const vector<double>& f,
    const vector<double>& lambda
    );
};