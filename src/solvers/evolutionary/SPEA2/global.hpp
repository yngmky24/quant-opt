#pragma once
#include <string>
#include <vector>

#define MaxPortfolioSize    30
#define MaxPeriod           300

extern int DynamicPeriod; // Record the number of days 
extern std::vector<std::string> Exchange; 
extern double PriceData[MaxPortfolioSize][MaxPeriod];

// Windows' Random Environment
#define WINDOWS_RAND_MAX 32767.0f
static int state;
void WINDOWS_srand(int seed);
int WINDOWS_rand();