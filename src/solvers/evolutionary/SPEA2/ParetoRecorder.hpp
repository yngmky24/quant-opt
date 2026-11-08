#pragma once
#include <string>
#include <vector>

// Pareto Front Recorder
extern struct ParetoFront {
  std::vector<double> ER;        // Expected Return
  std::vector<double> R;         // Risk
  std::vector<std::string> Content;   // Stocks in the portfolio
  std::vector<int> Size;         // Number of stocks in the portfolio
  std::vector<int> AtExperiment; // Portfolio found at experiment ...
  std::vector<int> AtGeneration; // Portfolio found at generation ...
} Recorder;