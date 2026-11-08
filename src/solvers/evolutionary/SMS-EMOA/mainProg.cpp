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

using namespace std;
using namespace chrono;

ofstream debugstream;

// Generic parameters
#define MaxPeriod           300
#define MaxPortfolioSize    30

// Optimizer
#define Individual          10
#define SetGeneration       1000
#define MaxExperimentCount  1
#define CrossoverRate       0.9
#define MutationRate        (1.0/static_cast<double>(MaxPortfolioSize))

double PriceData[MaxPortfolioSize][MaxPeriod];
int CurrentGeneration;
int CurrentExperiment;

int dynamicPeriod;
vector<string> ExchangePool;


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

// Pareto Front Recorder
struct ParetoFront {
  vector<double> ER;        // Expected Return
  vector<double> R;         // Risk
  vector<string> Content;   // Stocks in the portfolio
  vector<int> Size;         // Number of stocks in the portfolio
  vector<int> AtExperiment; // Portfolio found at experiment ...
  vector<int> AtGeneration; // Portfolio found at generation ...
  // vector<int> IndividualNumber; // Which individual holds the PF portfolio
  vector<int> Rank;
  vector<int> n;
  vector<double> CD; // crowding distance
} Recorder;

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
  void ReturnAndRiskEvaluation(PopulationType& Population);
};

class SMS_EMOA {
  private:
  FitnessEvaluation evalAgent;
 
  public:
  SMS_EMOA(
    double CSVPriceData[MaxPortfolioSize][MaxPeriod],
    int Period,
    vector<string> Exchange
  ); // Constructor 
  void Optimize();

  void Initialize(vector<PopulationType> &InitialPopulation);
  vector<PopulationType> GenerateOffspring(vector<PopulationType>& ParentPop);
  void DeleteDuplicate(vector<PopulationType>& Pop);
  vector<PopulationType> ReducePopulation(vector<PopulationType> &ParentPop, vector<PopulationType> &OffspringPop);
  void RecordPop(vector<PopulationType>& Pop);
};

class Recombination {
  private:
  vector<PopulationType> newOffspring;
  FitnessEvaluation evalAgent;
  public:
  // Constructor to accept an SMS_EMOA instance
  Recombination(vector<PopulationType>& ParentPop);
  vector<PopulationType> Selection(vector<PopulationType>& selP, int& MaxFront);
  vector<PopulationType> Crossover(vector<PopulationType>& TournamentResult);
  vector<PopulationType> Mutation(vector<PopulationType>& Offspring);
  vector<PopulationType> SetNewOffspring();
};

class Reduce {
  private:
  vector<PopulationType> ReducedPopulation;
  PopulationType WorstSolutionInWorstFront;
  public:
  Reduce(vector<PopulationType> &CombinedPop);
  PopulationType ArgMin(vector<PopulationType> &WorstRankedFront);
  vector<PopulationType> GetReducedPopulation();
};

bool CrowdedComparisonOperator(const PopulationType& a,const PopulationType& b);

class NonDominatedSort {
  public:
  NonDominatedSort(vector<PopulationType> &CombinedPop);
  void FastNonDominatedSorting(vector<PopulationType> &CombinedPop);
};

class Hypervolume {
  double MinReturn;
  double MinRisk;
  double MaxReturn;
  double MaxRisk;
  vector<PopulationType> copyPop;
  public:
  Hypervolume(vector<PopulationType> &RefPop, vector<PopulationType> &Pop);
  Hypervolume(vector<PopulationType> &Pop);
  void SetReferencePoints(vector<PopulationType> &Pop);
  double CalculateHypervolume(vector<PopulationType> &Pop);
  double CalculateContribution(const int &SolutionIndex);
};

SMS_EMOA::SMS_EMOA(
    double CSVPriceData[MaxPortfolioSize][MaxPeriod],
    int Period,
    vector<string> Exchange
  ) { // Constructor  
  // Copy CSVPriceData to PriceData
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < MaxPeriod; Day++) {
      PriceData[Stock][Day] = CSVPriceData[Stock][Day];
    }
  }
  dynamicPeriod = Period;
  ExchangePool = Exchange;

  CurrentGeneration = 0;
  CurrentExperiment = 0;

  P.resize(Individual);
  P_Next.resize(Individual);
  Q.resize(Individual);
  R.resize(Individual*2);

  Front.resize(Individual*2);
}

void SMS_EMOA::Optimize() {
  for(int Experiment = 0; Experiment < MaxExperimentCount; Experiment++) {
    srand(114);
    CurrentExperiment = Experiment;
    // Initialize parent population P
    Initialize(P);
    // begin the generation loop until condition met
    while(CurrentGeneration < SetGeneration) {
      CurrentGeneration++;
      Q = GenerateOffspring(P);
      P_Next = ReducePopulation(P, Q);
      P = P_Next;
    }
    RecordPop(P);
  }
}

void SMS_EMOA::Initialize(vector<PopulationType> &InitialPopulation) {
  // First Generation Parent Population Initialization
  for(int IndividualI = 0; IndividualI < Individual; IndividualI++) {
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      double Probability = static_cast<double>(rand())/static_cast<double>(RAND_MAX);
      if(Probability > 0.5) {
        InitialPopulation[IndividualI].Portfolio[Stock] = 1;
      }
      else {
        InitialPopulation[IndividualI].Portfolio[Stock] = 0;
      }
    }
    // Calculate objective functions value of parent individual
    evalAgent.ReturnAndRiskEvaluation(InitialPopulation[IndividualI]);
  }
  NonDominatedSort nds(InitialPopulation);
}

vector<PopulationType> SMS_EMOA::GenerateOffspring(vector<PopulationType>& ParentPop) {
  Recombination RecombinationOperator(ParentPop);
  return RecombinationOperator.SetNewOffspring();
}

void SMS_EMOA::DeleteDuplicate(vector<PopulationType>& Pop) {
  for (int IndividualI = 0; IndividualI < Pop.size(); IndividualI++) {
    for (int IndividualJ = 0; IndividualJ < IndividualI; IndividualJ++) {
      if (Pop[IndividualI].Return == Pop[IndividualJ].Return && Pop[IndividualI].Risk == Pop[IndividualJ].Risk) {
        // delete the duplicate
        Pop.erase(Pop.begin() + IndividualJ);
        break;
      }
    }
  }
}

vector<PopulationType> SMS_EMOA::ReducePopulation(vector<PopulationType> &ParentPop, vector<PopulationType> &OffspringPop) {
  // Combine Parent and Offspring population and store it in dataset R
  R.clear();
  R.insert(R.end(), ParentPop.begin(), ParentPop.end());
  R.insert(R.end(), OffspringPop.begin(), OffspringPop.end());
  
  Reduce ReduceOperator(R);
  return ReduceOperator.GetReducedPopulation();
}

void SMS_EMOA::RecordPop(vector<PopulationType>& Pop) {
  Recorder.ER.clear();
  Recorder.R.clear();
  Recorder.AtExperiment.clear();
  Recorder.AtGeneration.clear();
  Recorder.Content.clear();
  Recorder.Size.clear();
  Recorder.Rank.clear(); 
  Recorder.n.clear();
  Recorder.CD.clear();
  
  NonDominatedSort nds(Pop);
  
  for (int IndividualI = 0; IndividualI < Pop.size(); IndividualI++) {
    bool isDuplicate = false;
    for (int IndividualJ = 0; IndividualJ < IndividualI; IndividualJ++) {
      if (Pop[IndividualI].Return == Pop[IndividualJ].Return && Pop[IndividualI].Risk == Pop[IndividualJ].Risk) {
        isDuplicate = true;
        break;
      }
    }
    if (isDuplicate) {
      continue; // Skip recording if it's a duplicate
    }
    
    // Add new elements
    Recorder.ER.push_back(Pop[IndividualI].Return);
    Recorder.R.push_back(Pop[IndividualI].Risk);
    Recorder.CD.push_back(Pop[IndividualI].CrowdingDistance);
    Recorder.Rank.push_back(Pop[IndividualI].rank);
    Recorder.n.push_back(Pop[IndividualI].n);  
    Recorder.AtExperiment.push_back(CurrentExperiment + 1);
    Recorder.AtGeneration.push_back(CurrentGeneration);

    // Record contents
    int PortfolioSize = 0;
    stringstream PortfolioContent;
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      if(Pop[IndividualI].Portfolio[Stock] == 1) {
        PortfolioSize++;
        PortfolioContent << ExchangePool[Stock] << "(" << Stock << ")";
        if(Stock < MaxPortfolioSize - 1) PortfolioContent << "; ";
      }
    }
    Recorder.Content.push_back(PortfolioContent.str());
    Recorder.Size.push_back(PortfolioSize);
  }
}

bool CompareSolutions(const PopulationType& a, const PopulationType& b) {
    // Compare fields that uniquely identify a solution
    return a.Return == b.Return &&
           a.Risk == b.Risk &&
           std::equal(std::begin(a.Portfolio), std::end(a.Portfolio), std::begin(b.Portfolio));
}

// Recombination
Recombination::Recombination(vector<PopulationType>& ParentPop) {
  // Do non-dominated sorting to determine the rank of each solution
  // It will be used in the selection process
  NonDominatedSort nds(ParentPop);
  int MaxFront = 0;
  for(MaxFront = 0; MaxFront < Front.size(); MaxFront++) {
    if(Front[MaxFront].Solution.size() == 0) {
      break;
    }
  }
  vector<PopulationType> TournamentResult(2);
  vector<PopulationType> Offspring(Individual);
  int OffspringSize = 0;
  while(OffspringSize < Individual) {
    TournamentResult = Selection(ParentPop, MaxFront);
    vector<PopulationType> CrossoverResult = Crossover(TournamentResult);
    Offspring[OffspringSize] = CrossoverResult[0];
    Offspring[OffspringSize+1] = CrossoverResult[1];
    OffspringSize += 2; // In each iteration, two offsprings will be produced.
  }
  newOffspring = Mutation(Offspring);
}

vector<PopulationType> Recombination::Selection(vector<PopulationType>& selP, int &MaxFront) {
  const int SizeOfParentPopType = 2; // 2 parents
  vector<PopulationType> Parent(SizeOfParentPopType);
  for(int ParentNum = 0; ParentNum < SizeOfParentPopType; ParentNum++) {
    int randRankI = rand()%MaxFront;
    int randIndividualI = rand()%Front[randRankI].Solution.size();
    int randRankJ = rand()%MaxFront;
    int randIndividualJ = rand()%Front[randRankJ].Solution.size();
    while(randRankI == randRankJ && randIndividualI == randIndividualJ) {
      randRankJ = rand()%MaxFront;
      randIndividualJ = rand()%Front[randRankJ].Solution.size();
    }

    // Compare NDS rank first
    if(randRankI < randRankJ) {
      Parent[ParentNum] = Front[randRankI].Solution[randIndividualI];
    }
    else if(randRankI > randRankJ) {
      Parent[ParentNum] = Front[randRankJ].Solution[randIndividualJ];
    }
    else {
      // Compare Hypervolume Contribution
      int TargetFront = randRankI;
      Hypervolume TargetFrontHV(Front[TargetFront].Solution);
      if(TargetFrontHV.CalculateContribution(randIndividualI) < 0 || TargetFrontHV.CalculateContribution(randIndividualJ) < 0) {
        cerr << "Negative HV Contribution" << endl;
      }
      if(TargetFrontHV.CalculateContribution(randIndividualI) > TargetFrontHV.CalculateContribution(randIndividualJ)) {
        Parent[ParentNum] = Front[TargetFront].Solution[randIndividualI];
      }
      else {
        Parent[ParentNum] = Front[TargetFront].Solution[randIndividualJ];
      }
    }
  }
  return Parent;
}

vector<PopulationType> Recombination::Crossover(vector<PopulationType>& TournamentResult) {
  double Probability = static_cast<double>(rand())/static_cast<double>(RAND_MAX);
  vector<PopulationType> Offspring(2);
  if(Probability > CrossoverRate) {
    Offspring = TournamentResult;
  }
  else {
    // Using random single point crossover
    int CrossoverPoint = rand()%MaxPortfolioSize;
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      if(Stock < CrossoverPoint) {
        Offspring[0].Portfolio[Stock] = TournamentResult[0].Portfolio[Stock];
        Offspring[1].Portfolio[Stock] = TournamentResult[1].Portfolio[Stock];  
      }
      else {
        Offspring[0].Portfolio[Stock] = TournamentResult[1].Portfolio[Stock];
        Offspring[1].Portfolio[Stock] = TournamentResult[0].Portfolio[Stock];
      }
    }
    evalAgent.ReturnAndRiskEvaluation(Offspring[0]);
    evalAgent.ReturnAndRiskEvaluation(Offspring[1]);
  }
  return Offspring;
}

vector<PopulationType> Recombination::Mutation(vector<PopulationType>& Offspring) {
  vector<PopulationType> MutatedOffspring(Individual);
  for(int IndividualI = 0; IndividualI < Individual; IndividualI++) {
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      double Probability = static_cast<double>(rand())/static_cast<double>(RAND_MAX);
      if(Probability < MutationRate) {
        MutatedOffspring[IndividualI].Portfolio[Stock] = abs(1 -  Offspring[IndividualI].Portfolio[Stock]);
      }
      else {
        MutatedOffspring[IndividualI].Portfolio[Stock] = Offspring[IndividualI].Portfolio[Stock];
      }
    }
    evalAgent.ReturnAndRiskEvaluation(MutatedOffspring[IndividualI]);
  }
  return MutatedOffspring;
}

vector<PopulationType> Recombination::SetNewOffspring() {
  return newOffspring;
}

// Reduce
Reduce::Reduce(vector<PopulationType> &CombinedPop) {
  ReducedPopulation.clear();
  
  if(CombinedPop.size() < Individual) {
    ReducedPopulation = CombinedPop;
    return;
  }

  NonDominatedSort nds(CombinedPop);

  // Reduce main procedure
  int CurrentFront = 0;
  while(ReducedPopulation.size() + Front[CurrentFront].Solution.size() < Individual) {
    ReducedPopulation.insert(ReducedPopulation.end(), Front[CurrentFront].Solution.begin(), Front[CurrentFront].Solution.end());
    CurrentFront++;
  }

  ReducedPopulation.insert(ReducedPopulation.end(), Front[CurrentFront].Solution.begin(), Front[CurrentFront].Solution.end());
  vector<PopulationType> WorstFront = Front[CurrentFront].Solution;
  while(ReducedPopulation.size() > Individual) {
    WorstSolutionInWorstFront = ArgMin(WorstFront);
    
    // Remove from ReducedPopulation
    auto it = std::find_if(ReducedPopulation.begin(), ReducedPopulation.end(),
              [&](const PopulationType& Solution) {
                  return CompareSolutions(Solution, WorstSolutionInWorstFront);
              });
    if (it != ReducedPopulation.end()) {
        ReducedPopulation.erase(it);
    }
    // Remove from WorstFront
    auto itWorstFront = std::find_if(WorstFront.begin(), WorstFront.end(),
                        [&](const PopulationType& Solution) {
                            return CompareSolutions(Solution, WorstSolutionInWorstFront);
                        });
    if (itWorstFront != WorstFront.end()) {
        WorstFront.erase(itWorstFront);
    }
  }
}

PopulationType Reduce::ArgMin(vector<PopulationType> &WorstRankedFront) {
  vector<PopulationType> ArgMinPopulation = WorstRankedFront;
  PopulationType WorstSolution;
  // Delta = HV(ArgMinPopulation) - HV(ArgMinPopulation\{Solution})
  double MinimumDelta = DBL_MAX; // Initialize with maximum value

  Hypervolume ContributionCalculator(WorstRankedFront);
  for(int Solution = 1; Solution < WorstRankedFront.size() - 1; Solution++) {
    double Delta = 0;

    // Efficient HV Contribution Calculation
    Delta = ContributionCalculator.CalculateContribution(Solution);

    // Update MinimumDelta
    if(Delta < MinimumDelta) {
      MinimumDelta = Delta;
      WorstSolution = WorstRankedFront[Solution];
    }
  }
  if(WorstRankedFront.size() == 2) {
    double Contribution0 = ContributionCalculator.CalculateContribution(0);
    double Contribution1 = ContributionCalculator.CalculateContribution(1);
    if(Contribution0 < Contribution1) {
      WorstSolution = WorstRankedFront[0];
    }
    else WorstSolution = WorstRankedFront[1];
  }
  return WorstSolution;
}

vector<PopulationType> Reduce::GetReducedPopulation() {
  return ReducedPopulation;
}

// Crowded Comparison Operator
bool CrowdedComparisonOperator(const PopulationType& a,const PopulationType& b) {
  return (a.rank <= b.rank) && (a.CrowdingDistance > b.CrowdingDistance);
}

// Non-Dominated Sorting
NonDominatedSort::NonDominatedSort(vector<PopulationType> &CombinedPop) {
  FastNonDominatedSorting(CombinedPop);
}

void NonDominatedSort::FastNonDominatedSorting(vector<PopulationType> &CombinedPop) {
  // Reinitialize Front
  Front.clear();
  Front.resize(MaxPortfolioSize);
  for(int IndividualP = 0; IndividualP < CombinedPop.size(); IndividualP++) {
    CombinedPop[IndividualP].S.clear();
    CombinedPop[IndividualP].n = 0;
    for(int IndividualQ = 0; IndividualQ < CombinedPop.size(); IndividualQ++) {
      // If p dominates q
      if(CombinedPop[IndividualP].Return > CombinedPop[IndividualQ].Return && CombinedPop[IndividualP].Risk < CombinedPop[IndividualQ].Risk) {
          // Add q to the set of solutions dominated by p
          CombinedPop[IndividualP].S.push_back(IndividualQ);
      }
      else if(CombinedPop[IndividualP].Return < CombinedPop[IndividualQ].Return && CombinedPop[IndividualP].Risk > CombinedPop[IndividualQ].Risk) {
          CombinedPop[IndividualP].n++; // Increment the domination counter of p
      }
    }
    if(CombinedPop[IndividualP].n == 0) { // p belongs to the first front
      // Add to the first front
      CombinedPop[IndividualP].rank = 0;
      Front[0].Solution.push_back(CombinedPop[IndividualP]);
    }
  }
  int FrontLevel = 0;
  int MaxFrontLevel = FrontLevel + 1;
  while(FrontLevel < MaxFrontLevel) {
    int SizeOfSolutionsInFrontI = Front[FrontLevel].Solution.size();
    for(int IndividualP = 0; IndividualP < SizeOfSolutionsInFrontI; IndividualP++) {
      int SizeOfSolutionsDominatedByIndividualP = Front[FrontLevel].Solution[IndividualP].S.size();
      for(int IndividualQ = 0; IndividualQ < SizeOfSolutionsDominatedByIndividualP; IndividualQ++) {
        int checkIndexInCombined = Front[FrontLevel].Solution[IndividualP].S[IndividualQ];
        CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].n--;
        // If domination count becomes zero, add the solution to the next front
        if(CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].n == 0) {
          CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].rank = FrontLevel + 1;
          Front[FrontLevel + 1].Solution.push_back(CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]]);
        }
      }
    }
    FrontLevel++;
    if(Front[FrontLevel].Solution.size() != 0) {
      MaxFrontLevel++;
    }
  }
  for(int FrontLevel = 0; FrontLevel < MaxFrontLevel; FrontLevel++) {
    std::sort(Front[FrontLevel].Solution.begin(), 
              Front[FrontLevel].Solution.end(), 
              [](const PopulationType& a, const PopulationType& b) {
                return a.Return < b.Return;
              });
  }
}


// HV calculation
Hypervolume::Hypervolume(vector<PopulationType> &RefPop, vector<PopulationType> &Pop) {
  MinReturn = DBL_MAX;
  MinRisk = DBL_MAX;
  MaxReturn = -DBL_MAX;
  MaxRisk = -DBL_MAX;
  SetReferencePoints(RefPop);
  CalculateHypervolume(Pop);
}

// Constructor for Hypervolume Contribution Calculation
Hypervolume::Hypervolume(vector<PopulationType> &Pop) {
  MinReturn = DBL_MAX;
  MinRisk = DBL_MAX;
  MaxReturn = -DBL_MAX;
  MaxRisk = -DBL_MAX;
  SetReferencePoints(Pop);
  copyPop = Pop;
  sort(copyPop.begin(), copyPop.end(), [](const PopulationType& a, const PopulationType& b) {
  return a.Risk < b.Risk;
  });
}

void Hypervolume::SetReferencePoints(vector<PopulationType> &refPop) {
  vector<PopulationType> copyPop = refPop;

  sort(copyPop.begin(), copyPop.end(), [](const PopulationType& a, const PopulationType& b) {
    return a.Return < b.Return;
  });
  // Set reference points (return)
  int x = CurrentGeneration;
  MinReturn = copyPop[0].Return - 1.0;
  MaxReturn = copyPop[copyPop.size() - 1].Return + 1.0;

  sort(copyPop.begin(), copyPop.end(), [](const PopulationType& a, const PopulationType& b) {
    return a.Risk < b.Risk;
  });
  // Set reference points (risk)
  MinRisk = copyPop[0].Risk - 1.0;
  MaxRisk = copyPop[copyPop.size() - 1].Risk + 1.0;
}

double Hypervolume::CalculateHypervolume(vector<PopulationType> &Pop) {
  double HV = 0;
  double width, height = 0;
  for(int Solution = 0; Solution < Pop.size(); Solution++) {
    width = MaxRisk - Pop[Solution].Risk;

    if (Solution == 0) {
      height = MinReturn - Pop[Solution].Return;
    }
    else {
      height = Pop[Solution].Return - Pop[Solution -  1].Return;
    }

    HV += fabs(width * height);
  }

  double HVNormalized = HV / ((MaxReturn - MinReturn) * (MaxRisk - MinRisk));
  return HVNormalized;
}

double Hypervolume::CalculateContribution(const int &SolutionIndex) {
  if(SolutionIndex == 0) {
    return (copyPop[SolutionIndex + 1].Risk - copyPop[SolutionIndex].Risk) * (copyPop[SolutionIndex].Return - MinReturn);
  }
  else if(SolutionIndex == copyPop.size() - 1) {
    return (MaxRisk - copyPop[SolutionIndex].Risk) * (copyPop[SolutionIndex].Return - copyPop[SolutionIndex - 1].Return);
  }
  else {
    int x = CurrentGeneration;
    return (copyPop[SolutionIndex + 1].Risk - copyPop[SolutionIndex].Risk) * (copyPop[SolutionIndex].Return - copyPop[SolutionIndex - 1].Return);
  }
}

// Fitness Evaluation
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
      if(PICKED[Stock_I] == ExchangePool[Stock_J]) {
        for(int Day = 0; Day < dynamicPeriod; Day++) {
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

void FitnessEvaluation::CalculateDailyMarketValueOfEachStock() {
  for(int Stock = 0; Stock < NumberOfStocks; Stock++) {
    // Set DailyMarketValue of a stock at Day 0 equal to CashAllocation.
    DailyMarketValue[Stock][0] = CashAllocation;
    // Calculate DailyMarketValue of a stock at Day 1 until end of Period.
    for(int Day = 1; Day < dynamicPeriod; Day++) {
      DailyMarketValue[Stock][Day] = static_cast<double>(SharesQuantity[Stock]) * DailyStockPrice[Stock][Day] + RemainingCapital[Stock];
    }
  }
}

void FitnessEvaluation::CalculateDailyTotalAssetValue() {
  // Set TotalAssetValue at Day 0 equal to InitialCapital.
  TotalAssetValueAtEachDay[0] = InitialCapital;
  // Calculate Portfolio Value at each day from Day 1 until end of Period.
  for(int Day = 1; Day < dynamicPeriod; Day++) {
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
  for(int Day = 0; Day < dynamicPeriod; Day++) {
    SumOfFunction += (double((Day + 1)) * TotalAssetValueAtEachDay[Day]) - (double((Day + 1)) * InitialCapital);
    SumOfPower += pow(double((Day + 1)), 2);
  }
  ExpectedReturn = SumOfFunction / SumOfPower;
  // Calculate Yi = m*xi + n
  for(int Day = 0; Day < dynamicPeriod; Day++) {
    TrendOfExpectedReturn[Day] = (ExpectedReturn * double((Day + 1))) + InitialCapital;
  }
}

void FitnessEvaluation::CalculateRisk() {
  double SumOfFunction = 0;
   for(int Day = 0; Day < dynamicPeriod; Day++) {
      SumOfFunction += pow((TotalAssetValueAtEachDay[Day] - TrendOfExpectedReturn[Day]), 2);
  }
  Risk = sqrt(SumOfFunction / double(dynamicPeriod));
}

void FitnessEvaluation::ClearParam() {
  CashAllocation = 0;
  ExpectedReturn = 0;
  Risk = 0;

  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    SharesQuantity[Stock] = 0;
    RemainingCapital[Stock] = 0;
  }
  for(int Day = 0; Day < dynamicPeriod; Day++) {
    TotalAssetValueAtEachDay[Day] = 0;
    RealizedGainLoss[Day] = 0;
    TrendOfExpectedReturn[Day] = 0;
  }
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < dynamicPeriod; Day++) {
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

void FitnessEvaluation::ReturnAndRiskEvaluation(PopulationType& Population) {
  PICKED.clear();
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    if(Population.Portfolio[Stock] == 1) {
      PICKED.push_back(ExchangePool[Stock]);
    }
  }
  CalculateReturnAndRisk(PICKED.size());
  Population.Return = ExpectedReturn;
  Population.Risk = Risk;
}


// MAIN FILE

// Input file parameters
const string IN_DJIA    = "";
const string IN_TSX     = "";
const string IN_NIKKEI  = "";
const string OUT_DJIA   = "";
const string OUT_TSX    = "";
const string OUT_NIKKEI = "";
string Directory;
string FileName;
string FileSource;
string OutDirectory;
string OutFileName;

// Output stream
ofstream ParetoStream;

// Record the number of days
int DynamicPeriod;

// Input number of combinations
int DesiredMaxPortfolioSize;

// Initialize Begin and End period.
int BeginYYYY = 0;
int BeginQ    = 0;
int BeginMM   = 0;
int EndYYYY   = 0;
int EndQ      = 0;
int EndMM     = 0;

// Input preferences
string SlidingWindow; // H#, H2H, H2M, H2Q, M#, M2M, Q#, Q2M, Q2Q, Y2H, Y2M, Y2Q, Y2Y
char StockMarket;     // U.S.(A), (C)anada, (J)apan

// Execution Time
string ExecutionTime;

// Stock Market 
vector<string> Exchange;
// S&P/TSX Composite Index
vector<string> TSX = {
  "RY.TO","TD.TO","CNR.TO","ENB.TO","CP.TO","BAM-A.TO","CNQ.TO","BMO.TO","BNS.TO","TRI.TO",
  "ATD.TO","BCE.TO","NTR.TO","TRP.TO","SU.TO","CM.TO","CVE.TO","WCN.TO","MFC.TO","CSU.TO",
  "IMO.TO","T.TO","ABX.TO","L.TO","FNV.TO","SLF.TO","IFC.TO","RCI-B.TO","NA.TO","AEM.TO"
};

// NIKKEI 225
vector<string> NIKKEI = {
  "7203.T","6758.T","9432.T","8306.T","9984.T","9433.T","9983.T","4568.T","8035.T","4063.T",
  "6501.T","6367.T","8058.T","8316.T","8001.T","4502.T","4519.T","8031.T","6902.T","8766.T",
  "7267.T","2914.T","3382.T","8411.T","6954.T","4503.T","6702.T","5108.T","7733.T","9022.T"
};

// Dow Jones Industrial Average
vector<string> DJIA = {
  "AAPL", "MSFT", "UNH", "JNJ", "V", "WMT", "JPM", "PG", "CVX", "HD",
  "MRK", "KO", "CSCO", "MCD", "NKE", "DIS", "VZ", "AMGN", "HON", "IBM",
  "CRM", "GS", "CAT", "INTC", "AXP", "BA", "MMM", "TRV", "DD", "WBA"
};

// global variable
double CSVPriceData[MaxPortfolioSize][MaxPeriod];

void ReadCSV(const string& CSV_FILE, const string& TICKER, double Destination[]) {
  ifstream file(CSV_FILE);
  if(!file.is_open()) {
    cerr << "Error opening file : " << CSV_FILE << endl;
    return;
  }
  string line;
  int ColumnIndex = -1;
  int ArrayIndex = 0;

  // Search for stock's ticker in the file

  if(getline(file, line)) {
    stringstream header_ss(line);
    string header;
    int CurrentIndex = 0;
    while(getline(header_ss, header, ',')) {
      if(header == TICKER) {
        ColumnIndex = CurrentIndex;
        break;
      }
      CurrentIndex++;
    }
  }

  // If not found then close the file

  if(ColumnIndex == -1) {
    cerr << "TICKER : " << TICKER << " not found." << endl;
    file.close();
    return;
  }

  // If found then proceed to read the data

  while(getline(file, line)) {
    vector<double> data;
    stringstream ss(line);
    string item;
    int CurrentIndex = 0;
    while(getline(ss, item, ',')) {
      if(CurrentIndex == ColumnIndex) {
        double value = stod(item);
        data.push_back(value);
        break;
      }
      CurrentIndex++;
    }

    if(!data.empty()) {
      Destination[ArrayIndex++] = data.front();
    }
  }
  DynamicPeriod = ArrayIndex;
  file.close();
}

void GetFileSource(string SW) {
  stringstream ss;
  ss << "train_";

  // H
  if(SW == "H#" || SW == "H2H") {
    ss << BeginYYYY << "_" << "Q" << BeginQ << "-" << "Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
  }
  else if(SW == "H2M") {
    if(BeginMM + 5 > 12) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 5 - 12 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 5 << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "H2Q") {
    if(BeginQ + 1 > 4) {
      ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ + 1 - 4 << "(" << BeginYYYY << " Q1)";
     }
    else {
      ss << BeginYYYY << "_Q" << BeginQ << "-Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
    }
  }
  // M
  else if(SW == "M#" || SW == "M2M") {
    ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "(" << BeginYYYY << " Q1)";
  }
  // Q
  else if(SW == "Q#" || SW == "Q2Q") {
    ss << BeginYYYY << "_" << "Q" << BeginQ << "(" << BeginYYYY << " Q1)";
  }
  else if(SW == "Q2M") {
    if(BeginMM + 2 > 12) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 2 - 12 << "(" << BeginYYYY << " Q1)"; 
    }
    else {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 2 << "(" << BeginYYYY << " Q1)"; 
    }
  }
  // Y
  else if(SW == "Y2H") {
    if(BeginQ == 3) {
      ss << BeginYYYY << "_Q3~" << BeginYYYY + 1 << "_Q2(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2Q") {
    if(BeginQ != 1) {
      ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ - 1 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2M") {
    if(BeginMM != 1) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM - 1 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2Y") {
    ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
  }

  FileName.append(ss.str());
  FileSource = Directory + SW + "/" + FileName + ".csv";

  cout << "Processing : " << FileName << endl;
}

void GetCSVData(double Destination[MaxPortfolioSize][MaxPeriod]) {
  // Clear CSVPriceData before inputing.
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < MaxPeriod; Day++){
      Destination[Stock][Day] = 0;
    }
  }

  GetFileSource(SlidingWindow);
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    ReadCSV(FileSource, Exchange[Stock], Destination[Stock]);
  }
}

// Period Incrementor
void PeriodIncrementor(string SW) {
  // H#, H2H, Y2H
  if(SW == "H#" || SW == "H2H" || SW == "Y2H") {
    if(BeginQ == 1) {
      BeginQ = 3;
    }
    else if(BeginQ == 3) {
      BeginQ = 1;
      BeginYYYY += 1;
    }
  }
  // H2M, M#, M2M, Q2M, Y2M
  else if(SW == "H2M" || SW == "M#" || SW == "M2M" || SW == "Q2M" || SW == "Y2M") {
    BeginMM +=1;
      if(BeginMM > 12) {
        BeginMM -= 12;
        BeginYYYY +=1;
      }
  }
  // H2Q, Q#, Q2Q, Y2Q
  else if(SW == "H2Q" || SW == "Q#" || SW == "Q2Q" || SW == "Y2Q") {
    BeginQ += 1;
    if(BeginQ > 4) {
      BeginQ -= 4;
      BeginYYYY += 1;
    }
  }
  // Y2Y
  else if(SW == "Y2Y") {
    BeginYYYY += 1;
  }
}

// Execution Time
void GetExecutionTime(const steady_clock::time_point& start, const steady_clock::time_point& end) {
  stringstream ss;
  ss << "Execution time : ," 
  << duration_cast<milliseconds>(end-start).count() << "ms" << ","
  << duration_cast<seconds>(end-start).count() << "s" << ","
  << duration_cast<minutes>(end-start).count() << "mins" << ",,,";
  ExecutionTime = ss.str();
}

// SetOutputFileName
void SetOutputFileName() {
  OutFileName.clear();
  OutFileName.append("SMS-EMOA_");
  if(StockMarket == 'A') {
    OutFileName.append("DJIA_");
  }
  else if(StockMarket == 'C') {
    OutFileName.append("TSX_");
  }
  else if(StockMarket == 'J') {
    OutFileName.append("NIKKEI_");
  }
  OutFileName += SlidingWindow + "_" + FileName;

  // Clear FileName, to be used for the next Period.
  FileName.clear();
}

// Recording function
void InitializeParetoRecorder() {
  // ParetoStream filename
  string out_loc = OutDirectory + OutFileName + "ParetoFront.csv";
  ParetoStream.open(out_loc);
  ParetoStream << "EXP,GEN,Risk,Return,CD,Rank,n,#Portfolio,Portfolio\n";
  // ParetoRecorder
  Recorder.ER.resize(0);
  Recorder.R.resize(0);
  Recorder.Content.resize(0);
  Recorder.Size.resize(0);
  Recorder.AtExperiment.resize(0);
  Recorder.AtGeneration.resize(0);
  Recorder.Rank.resize(0);
  Recorder.n.resize(0);
  Recorder.CD.resize(0);

  Recorder.ER.push_back(-DBL_MAX);
  Recorder.R.push_back(DBL_MAX);
  Recorder.Content.push_back("");
  Recorder.Size.push_back(0);
  Recorder.AtExperiment.push_back(-1);
  Recorder.AtGeneration.push_back(-1);
  Recorder.Rank.push_back(-1);
  Recorder.n.push_back(-1);
  Recorder.CD.push_back(-1.0);
}

void RecordParetoFront() {
  if(Recorder.ER.size() == 1 && Recorder.ER[0] == (-DBL_MAX)) {
    Recorder.ER.resize(0);
    Recorder.R.resize(0);
    Recorder.Content.resize(0);
    Recorder.Size.resize(0);
    Recorder.AtExperiment.resize(0);
    Recorder.AtGeneration.resize(0);
    Recorder.Rank.resize(0);
    Recorder.n.resize(0);
    Recorder.CD.resize(0);
  }
  /*
  // Sort by Risk, for plotting use.
  // Sort from min to max.
  for(int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
    for(int RecorderIndex2 = RecorderIndex + 1; RecorderIndex2 < Recorder.ER.size(); RecorderIndex2++) {
      if(Recorder.R[RecorderIndex] > Recorder.R[RecorderIndex2]) {
      swap(Recorder.ER[RecorderIndex], Recorder.ER[RecorderIndex2]);
      swap(Recorder.R[RecorderIndex], Recorder.R[RecorderIndex2]);
      swap(Recorder.Content[RecorderIndex], Recorder.Content[RecorderIndex2]);
      swap(Recorder.Size[RecorderIndex], Recorder.Size[RecorderIndex2]);
      swap(Recorder.AtExperiment[RecorderIndex], Recorder.AtExperiment[RecorderIndex2]);
      swap(Recorder.AtGeneration[RecorderIndex], Recorder.AtGeneration[RecorderIndex2]);
      swap(Recorder.Rank[RecorderIndex], Recorder.Rank[RecorderIndex2]);
      swap(Recorder.n[RecorderIndex], Recorder.n[RecorderIndex2]);
      swap(Recorder.CD[RecorderIndex], Recorder.CD[RecorderIndex2]);
      }
    }
  }  
  */

  // Write the record to csv file.
  for(int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
    ParetoStream << Recorder.AtExperiment[RecorderIndex] << ",";
    ParetoStream << Recorder.AtGeneration[RecorderIndex] << ",";
    ParetoStream << fixed << setprecision(15) << Recorder.R[RecorderIndex] << "," << Recorder.ER[RecorderIndex] << "," << Recorder.CD[RecorderIndex] << ",";
    ParetoStream << fixed << Recorder.Rank[RecorderIndex] << "," << Recorder.n[RecorderIndex] << ",";
    ParetoStream << Recorder.Size[RecorderIndex] << ",";
    ParetoStream << Recorder.Content[RecorderIndex] << endl;
  }
  ParetoStream << ExecutionTime;
  ParetoStream.close();
}

void OptimizePortfolio() {
  GetCSVData(CSVPriceData);
  SetOutputFileName();
  InitializeParetoRecorder();
  
  auto start = steady_clock::now();
  SMS_EMOA optimizeAgent(CSVPriceData, DynamicPeriod, Exchange);
  optimizeAgent.Optimize();
  auto end = steady_clock::now();
  
  GetExecutionTime(start, end);
  RecordParetoFront();
}

void Execute() {
  // for every Period until End do
  if(SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H" ||
    SlidingWindow == "H2Q" || SlidingWindow == "Q#" || SlidingWindow == "Q2Q" || SlidingWindow == "Y2Q") {
    while(BeginYYYY != EndYYYY || BeginQ != EndQ) {
      goto here;
    }
  }
  else if(SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
    while(BeginYYYY != EndYYYY || BeginMM != EndMM) {
      goto here;
    } 
  }
  else if(SlidingWindow == "Y2Y") {
    while(BeginYYYY != EndYYYY) {
      goto here;
    }
  }

  here:
  OptimizePortfolio();
  PeriodIncrementor(SlidingWindow);
}

void InputAndAdjustBeginEndPeriod() {
  if (SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "H2Q" || SlidingWindow == "Q#" || SlidingWindow == "Q2Q" || SlidingWindow == "Y2H" || SlidingWindow == "Y2Q") {
    cout << "BeginYYYY : ";
    cin >> BeginYYYY;
    cout << "BeginQ : ";
    cin >> BeginQ;
    cout << "EndYYYY : ";
    cin >> EndYYYY;
    cout << "EndQ : ";
    cin >> EndQ;
    if(SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H") {
      if(EndQ == 1) {
        EndQ += 2;
      }
      else if(EndQ == 3) {
        EndQ = 1;
        EndYYYY += 1;
      }
    }
    else {
      EndQ += 1;
      if(EndQ > 4) {
        EndQ -= 4;
        EndYYYY += 1;
      }
    }
  }
  else if(SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
    BeginYYYY = 2015;
    BeginMM =  1;
    EndYYYY = 2015;
    EndMM = 1;
    /*
      cout << "BeginYYYY : ";
      cin >> BeginYYYY;
      cout << "BeginMM : ";
      cin >> BeginMM;
      cout << "EndYYYY : ";
      cin >> EndYYYY;
      cout << "EndMM : ";
      cin >> EndMM;
    */
      EndMM += 1;
      if(EndMM > 12) {
        EndMM -= 12;
        EndYYYY += 1;
      }
  }
  else if (SlidingWindow == "Y2Y") {
      cout << "BeginYYYY : ";
      cin >> BeginYYYY;
      cout << "EndYYYY : ";
      cin >> EndYYYY;
      EndYYYY += 1;
  }
  else {
    cerr << "Check for mispelling" << endl;
    exit(0);
  }
}

void Input() {
  // Input the SlidingWindow and timeline.
  // cout << "Sliding Window : ";
  // cin >> SlidingWindow;
  SlidingWindow = "m2m";
  transform(SlidingWindow.begin(), SlidingWindow.end(), SlidingWindow.begin(), ::toupper);
  InputAndAdjustBeginEndPeriod();

  // Input Stock Market
  // cout << "U.S.(A), (C)anada, (J)apan" << endl;
  // cout << "Market : ";
  // cin >> StockMarket;
  StockMarket = 'C';
  StockMarket = toupper(StockMarket);
  if(StockMarket == 'A') {
    Directory = IN_DJIA;
    OutDirectory = OUT_DJIA;
    Exchange = DJIA;
  }
  else if(StockMarket == 'C') {
    Directory = IN_TSX;
    OutDirectory = OUT_TSX;
    Exchange = TSX;
  }
  else if(StockMarket == 'J') {
    Directory = IN_NIKKEI;
    OutDirectory = OUT_NIKKEI;
    Exchange = NIKKEI;
  }
  else {
    EXIT_FAILURE;
  }
}

int main() {
  Input();
  Execute();
  return 0;
}