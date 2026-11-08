#pragma once
#include "global.hpp"
#include <vector>

struct Individual {
  Individual() : Risk(0), Return(0), Portfolio(MaxPortfolioSize){};
  
  double Return; // Objective f1
  double Risk;   // Objective f2
  double raw_fitness; 
  double strength; // Strength value of the individual
  double density;  // Density value of the individual
  double Fitness; // Fitness value of the individual
  std::vector<int> Portfolio;  // Bit representation of the portfolio
};