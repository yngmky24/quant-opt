#include "global.hpp"

int DynamicPeriod;
std::vector<std::string> Exchange;
double PriceData[MaxPortfolioSize][MaxPeriod];

void WINDOWS_srand(int seed) {
  state = seed;
}

int WINDOWS_rand() {
  state = (state * 214013 + 2531011) & 0xFFFFFFFF;
  return (state >> 16)&0x7FFF;
}