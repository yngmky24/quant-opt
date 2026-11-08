#pragma once
#include <cmath>
#include <string>
#include <vector>


#include "global.hpp"
#include "SPEA2Individual.hpp"

using namespace std;
class FitnessEvaluation {
  private:
  double ExpectedReturn; // Maximize return (f1)
  double Risk;           // Minimize risk (f2)
  
  double InitialCapital;
  double TotalRemainingCapital;
  int CashAllocation;
  double ReturnOnInvestment;

  int SharesQuantity[MaxPortfolioSize];
  double RemainingCapital[MaxPortfolioSize];
  double TotalAssetValueAtEachDay[MaxPeriod];
  double RealizedGainLoss[MaxPeriod];
  double TrendOfExpectedReturn[MaxPeriod];

  double DailyStockPrice[MaxPortfolioSize][MaxPeriod];
  double DailyMarketValue[MaxPortfolioSize][MaxPeriod];

  vector<string> PICKED;
  int NumberOfStocks;

  void PortfolioInitialization();
  void CalculateDailyMarketValueOfEachStock();
  void CalculateDailyTotalAssetValue();
  void CalculateExpectedReturn();
  void CalculateRisk();
  void ClearParam();
  void CalculateReturnAndRisk(int NumberOfPickedStock);
  public:
  FitnessEvaluation(){}
  FitnessEvaluation(Individual& individual);
  void ReturnAndRiskEvaluation(Individual& individual);
  
};