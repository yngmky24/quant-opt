#pragma once
#include "global.hpp"
#include <vector>

struct Individual {
  Individual() : Risk(0), Return(0), Portfolio(MaxPortfolioSize){};
  
  double Return; // Objective f1
  double Risk;   // Objective f2
  double FV;     // Fitness value calculated using decomposition method
  std::vector<int> Portfolio;  // Bit representation of the portfolio
  std::vector<std::pair<int,double>> Neighborhood; // Neighborhood set
};