#pragma once
#include <string>
#include <vector>

#define MaxPortfolioSize    30
#define MaxPeriod           300

extern int DynamicPeriod; // Record the number of days 
extern std::vector<std::string> Exchange; 
extern double PriceData[MaxPortfolioSize][MaxPeriod];