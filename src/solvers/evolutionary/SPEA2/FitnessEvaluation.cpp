#include "FitnessEvaluation.hpp"

// Fitness Evaluation
FitnessEvaluation::FitnessEvaluation(Individual& individual) {
  ReturnAndRiskEvaluation(individual);
}

void FitnessEvaluation::PortfolioInitialization() {
  InitialCapital = 10000000;  // 10.000.000 / Ten Million
  TotalRemainingCapital = 0;

  // Calculate cash allocation to each stock.
  CashAllocation = InitialCapital / NumberOfStocks;

  // Calculate TotalRemainingCapital after CashAllocation.
  TotalRemainingCapital = InitialCapital - (CashAllocation * NumberOfStocks);
  
  // Get daily price from CSVPriceData data array.
  for(int Stock_I = 0; Stock_I < NumberOfStocks; Stock_I++) {
    for(int Stock_J = 0; Stock_J < MaxPortfolioSize; Stock_J++) {
      if(PICKED[Stock_I] == Exchange[Stock_J]) {
        for(int Day = 0; Day < DynamicPeriod; Day++) {
          DailyStockPrice[Stock_I][Day] = PriceData[Stock_J][Day];
        }
      }
    }
  }
  
  // Calculate how many shares can be bought using allocated cash.
  for(int Stock = 0; Stock < NumberOfStocks; Stock++) {
    SharesQuantity[Stock] = static_cast<double>(CashAllocation) / DailyStockPrice[Stock][0];
  }

  // Calculate RemainingCapital after purchasing an individual stock.
  for(int Stock = 0; Stock < NumberOfStocks; Stock++) {
    RemainingCapital[Stock] = static_cast<double>(CashAllocation) - static_cast<double>(SharesQuantity[Stock])*DailyStockPrice[Stock][0];
  }
}
#include <iostream>
#include <iomanip>
void FitnessEvaluation::CalculateDailyMarketValueOfEachStock() {
  for(int Stock = 0; Stock < NumberOfStocks; Stock++) {
    // Set DailyMarketValue of a stock at Day 0 equal to CashAllocation.
    DailyMarketValue[Stock][0] = CashAllocation;
    // Calculate DailyMarketValue of a stock at Day 1 until end of Period.
    for(int Day = 1; Day < DynamicPeriod; Day++) {
      DailyMarketValue[Stock][Day] = static_cast<double>(SharesQuantity[Stock]) * DailyStockPrice[Stock][Day] + RemainingCapital[Stock];
    }
  }
}

void FitnessEvaluation::CalculateDailyTotalAssetValue() {
  // Set TotalAssetValue at Day 0 equal to InitialCapital.
  TotalAssetValueAtEachDay[0] = InitialCapital;
  // Calculate Portfolio Value at each day from Day 1 until end of Period.
  for(int Day = 1; Day < DynamicPeriod; Day++) {
    for(int Stock = 0; Stock < NumberOfStocks; Stock++) {
      TotalAssetValueAtEachDay[Day] += DailyMarketValue[Stock][Day];
    }
    TotalAssetValueAtEachDay[Day] += TotalRemainingCapital;
  }
}

void FitnessEvaluation::CalculateExpectedReturn() {
  // Calculate Daily Expected Return
  double SumOfFunction = 0;
  double SumOfPower = 0;
  // Calculate m = Sum(xi*yi - xi*n)/Sum(xi^2)
  for(int Day = 0; Day < DynamicPeriod; Day++) {
    SumOfFunction += (double((Day + 1)) * TotalAssetValueAtEachDay[Day]) - (double((Day + 1)) * InitialCapital);
    SumOfPower += pow(double((Day + 1)), 2);
  }
  ExpectedReturn = SumOfFunction / SumOfPower;
  // Calculate Yi = m*xi + n
  for(int Day = 0; Day < DynamicPeriod; Day++) {
    TrendOfExpectedReturn[Day] = (ExpectedReturn * double((Day + 1))) + InitialCapital;
  }
}

void FitnessEvaluation::CalculateRisk() {
  double SumOfFunction = 0;
   for(int Day = 0; Day < DynamicPeriod; Day++) {
      SumOfFunction += pow((TotalAssetValueAtEachDay[Day] - TrendOfExpectedReturn[Day]), 2);
  }
  Risk = sqrt(SumOfFunction / double(DynamicPeriod));
}

void FitnessEvaluation::ClearParam() {
  CashAllocation = 0;
  ExpectedReturn = 0;
  Risk = 0;

  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    SharesQuantity[Stock] = 0;
    RemainingCapital[Stock] = 0;
  }
  for(int Day = 0; Day < DynamicPeriod; Day++) {
    TotalAssetValueAtEachDay[Day] = 0;
    RealizedGainLoss[Day] = 0;
    TrendOfExpectedReturn[Day] = 0;
  }
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < DynamicPeriod; Day++) {
      DailyStockPrice[Stock][Day] = 0;
      DailyMarketValue[Stock][Day] = 0;
    }
  }
}

void FitnessEvaluation::CalculateReturnAndRisk(int NumberOfPickedStock) {
  NumberOfStocks = NumberOfPickedStock;
  ClearParam();
  PortfolioInitialization();
  CalculateDailyMarketValueOfEachStock();
  CalculateDailyTotalAssetValue();
  CalculateExpectedReturn();
  CalculateRisk();
}

void FitnessEvaluation::ReturnAndRiskEvaluation(Individual& individual) {
  PICKED.clear();
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    if(individual.Portfolio[Stock] == 1) {
      PICKED.push_back(Exchange[Stock]);
    }
  }
  CalculateReturnAndRisk(PICKED.size());
  individual.Return = ExpectedReturn;
  individual.Risk = Risk;
}
