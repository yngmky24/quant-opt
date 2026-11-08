#pragma once
#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "globalHeader.hpp"

using namespace std;
using namespace chrono;

// Generic parameters
#define MaxPeriod           300
#define MaxPortfolioSize    30

// Optimizer
#define Individual          100
#define SetGeneration       1000
#define MaxExperimentCount  1
#define CrossoverRate       0.9
#define MutationRate        (1.0/static_cast<double>(MaxPortfolioSize))

struct PopulationType {
  int n; // Domination counter
  int rank; 
  double Distance[2]; // Crowding distance for 2 objective
  double CrowdingDistance; // Final crowding distance
  double Return; // Objective function 1(max)
  double Risk;  // Objective function 2(min)
  int Portfolio[MaxPortfolioSize];

  vector<int> S; // Keep track of dominated solutions index.
};

vector<PopulationType> P;       // Parent 
vector<PopulationType> P_Next;  // Next generation Parent
vector<PopulationType> Q;       // Offspring
vector<PopulationType> R;       // Union of Parent and Offspring

struct SolutionSet {
  vector<PopulationType> Solution;
};
vector<SolutionSet> Front;

class SMS_EMOA {
  private:
  double PriceData[MaxPortfolioSize][MaxPeriod];
  int CurrentGeneration;
  int CurrentExperiment;
  friend class Recombination;
  friend class FitnessEvaluation;

  FitnessEvaluation evalAgent;
 
  public:
  SMS_EMOA(double CSVPriceData[MaxPortfolioSize][MaxPeriod]); // Constructor 
  void Optimize();

  void Initialize(vector<PopulationType> InitialPopulation);
  vector<PopulationType> GenerateOffspring(vector<PopulationType>& ParentPop);
  vector<PopulationType> ReducePopulation(vector<PopulationType> ParentPop, vector<PopulationType> OffspringPop);
  void RecordPop(vector<PopulationType>& Pop);
};


class Recombination {
  private:
  SMS_EMOA* Algorithm; // Pointer to access SMS_EMOA instance
  vector<PopulationType> newOffspring;
  public:
  // Constructor to accept an SMS_EMOA instance
  Recombination::Recombination(vector<PopulationType>& ParentPop);
  vector<PopulationType> Selection(vector<PopulationType>& selP);
  vector<PopulationType> Crossover(vector<PopulationType>& TournamentResult);
  vector<PopulationType> Mutation(vector<PopulationType>& Offspring);
  vector<PopulationType> SetNewOffspring();
};

class Reduce {
  private:
  vector<PopulationType> ReducedPopulation;
  public:
  Reduce(vector<PopulationType> CombinedPop);
  vector<PopulationType> Reduce::ArgMin(vector<SolutionSet> Front);
  vector<PopulationType> GetReducedPopulation();
};

bool CrowdedComparisonOperator(const PopulationType& a,const PopulationType& b);

class NonDominatedSort {
  public:
  NonDominatedSort::NonDominatedSort();
  void FastNonDominatedSorting(vector<PopulationType> CombinedPop);
};

class FitnessEvaluation {
  private:
  SMS_EMOA* Algorithm; // Pointer to access SMS_EMOA instance

  double ExpectedReturn; // Maximize return (f1)
  double Risk;           // Minimize risk (f2)
  
  double InitialCapital;
  double TotalRemainingCapital;
  int CashAllocation;
  double ReturnOnInvestment;
  double ExpectedReturn;
  double Risk;

  int SharesQuantity[MaxPortfolioSize];
  double RemainingCapital[MaxPortfolioSize];
  double TotalAssetValueAtEachDay[MaxPeriod];
  double RealizedGainLoss[MaxPeriod];
  double TrendOfExpectedReturn[MaxPeriod];
  // vector<double> DailyReturn(MaxPeriod);
  
  double DailyStockPrice[MaxPortfolioSize][MaxPeriod];
  double DailyMarketValue[MaxPortfolioSize][MaxPeriod];

  void PortfolioInitialization();
  void CalculateDailyMarketValueOfEachStock();
  void CalculateDailyTotalAssetValue();
  void CalculateExpectedReturn();
  void CalculateRisk();
  void ClearParam();
  void CalculateReturnAndRisk(int NumberOfPickedStock);
  public:
  void ReturnAndRiskEvaluation(PopulationType& Population);
};