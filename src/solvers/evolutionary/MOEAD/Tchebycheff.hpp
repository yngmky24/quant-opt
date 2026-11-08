#pragma once
#include <vector>
using std::vector;

class Tchebycheff {
  public:
  double operator()
    (
    const vector<double>& f, 
    const vector<double>& lambda, 
    const vector<double>& z
    );
};