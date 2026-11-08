#include "SMS-EMOA.hpp"

SMS_EMOA::SMS_EMOA(double CSVPriceData[MaxPortfolioSize][MaxPeriod]) { // Constructor  
  // Copy CSVPriceData to PriceData
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < MaxPeriod; Day++) {
      PriceData[Stock][Day] = CSVPriceData[Stock][Day];
    }
  }

  CurrentGeneration = 0;
  CurrentExperiment = 0;

  P.resize(Individual);
  P_Next.resize(Individual);
  Q.resize(Individual);
  R.resize(Individual*2);

  Front.resize(MaxPortfolioSize);
}

void SMS_EMOA::Optimize() {
  for(int Experiment = 0; Experiment < MaxExperimentCount; Experiment++) {
    CurrentExperiment = Experiment;
    // Initialize parent population P
    Initialize(P);
    // begin the generation loop until condition met
    while(CurrentGeneration < SetGeneration) {
      Q = GenerateOffspring(P);
      P_Next = ReducePopulation(P, Q);
      CurrentGeneration++;
    }
  }
}
/*
void SMS_EMOA::RecordPop(vector<SMS_EMOA::PopulationType>& Pop) {
  Recorder.ER.clear();
  Recorder.R.clear();
  Recorder.AtExperiment.clear();
  Recorder.AtGeneration.clear();
  Recorder.Content.clear();
  Recorder.Size.clear();
  Recorder.Rank.clear(); 
  Recorder.n.clear();
  Recorder.CD.clear();
  for (int IndividualI = 0; IndividualI < Pop.size(); IndividualI++) {
    
    // bool isDuplicate = false;
    // for (int IndividualJ = 0; IndividualJ < IndividualI; IndividualJ++) {
    //   if (Pop[IndividualI].Return == Pop[IndividualJ].Return && Pop[IndividualI].Risk == Pop[IndividualJ].Risk) {
    //     isDuplicate = true;
    //     break;
    //   }
    // }
    // if (isDuplicate) {
    //   continue; // Skip recording if it's a duplicate
    // }
    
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
        PortfolioContent << Exchange[Stock] << "(" << Stock << ")";
        if(Stock < MaxPortfolioSize - 1) PortfolioContent << "; ";
      }
    }
    Recorder.Content.push_back(PortfolioContent.str());
    Recorder.Size.push_back(PortfolioSize);
  }
}
*/


void SMS_EMOA::Initialize(vector<PopulationType> InitialPopulation) {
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
}

vector<PopulationType> SMS_EMOA::GenerateOffspring(vector<PopulationType>& ParentPop) {
  Recombination RecombinationOperator(ParentPop);
  return RecombinationOperator.SetNewOffspring();
}

vector<PopulationType> SMS_EMOA::ReducePopulation(vector<PopulationType> ParentPop, vector<PopulationType> OffspringPop) {
  // Combine Parent and Offspring population and store it in dataset R
  R.clear();
  R.insert(R.end(), ParentPop.begin(), ParentPop.end());
  R.insert(R.end(), OffspringPop.begin(), OffspringPop.end());
  
  Reduce ReduceOperator(R);
  return ReduceOperator.GetReducedPopulation();
}


// Recombination
Recombination::Recombination(vector<PopulationType>& ParentPop) {
  vector<PopulationType> TournamentResult(2);
  vector<PopulationType> Offspring;
  int OffspringSize = 0;
  while(OffspringSize < Individual) {
    TournamentResult = Selection(ParentPop);
    Offspring.insert(Offspring.end(), Crossover(TournamentResult).begin(), Crossover(TournamentResult).end());
    OffspringSize += 2; // In each iteration, two offsprings will be produced.
  }
  newOffspring = Mutation(Offspring);
}

vector<PopulationType> Recombination::Selection(vector<PopulationType>& selP) {
  const int SizeOfParentPopType = 2; // 2 parents
  vector<PopulationType> Parent(SizeOfParentPopType);

  for(int ParentNum = 0; ParentNum < SizeOfParentPopType; ParentNum++) {
    int randIndividualI = rand()%Individual;
    int randIndividualJ = rand()%Individual;
    if(Algorithm->CurrentGeneration > 0) {
      
      if(CrowdedComparisonOperator(selP[randIndividualI], selP[randIndividualJ])) {
        Parent[ParentNum] = selP[randIndividualI];
      }
      else {
        Parent[ParentNum] = selP[randIndividualJ];
      }
    }
    else if(Algorithm->CurrentGeneration == 0) {
      if(selP[randIndividualI].rank < selP[randIndividualJ].rank) {
        Parent[ParentNum] = selP[randIndividualI];
      }
      else {
        Parent[ParentNum] = selP[randIndividualJ];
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
    // ReturnAndRiskEvaluation(Offspring[0]);
    // ReturnAndRiskEvaluation(Offspring[1]);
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
    // ReturnAndRiskEvaluation(MutatedOffspring[IndividualI]);
  }
  return MutatedOffspring;
}

vector<PopulationType> Recombination::SetNewOffspring() {
  return newOffspring;
}

// Reduce
Reduce::Reduce(vector<PopulationType> CombinedPop) {
  NonDominatedSort nds;
  nds.FastNonDominatedSorting(CombinedPop);
  ReducedPopulation = ArgMin(Front);
}

vector<PopulationType> Reduce::ArgMin(vector<SolutionSet> Front) {
  vector<PopulationType> ArgMinPopulation;

  return ArgMinPopulation;
}

vector<PopulationType> Reduce::GetReducedPopulation() {
  return ReducedPopulation;
}


// Crowded Comparison Operator
bool CrowdedComparisonOperator(const PopulationType& a,const PopulationType& b) {
  return (a.rank <= b.rank) && (a.CrowdingDistance > b.CrowdingDistance);
}

// Non-Dominated Sorting
NonDominatedSort::NonDominatedSort() {
  FastNonDominatedSorting(R);
}

void NonDominatedSort::FastNonDominatedSorting(vector<PopulationType> CombinedPop) {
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
      if(PICKED[Stock_I] == Exchange[Stock_J]) {
        for(int Day = 0; Day < DynamicPeriod; Day++) {
          DailyStockPrice[Stock_I][Day] = Algorithm->PriceData[Stock_J][Day];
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

void FitnessEvaluation::ReturnAndRiskEvaluation(PopulationType& Population) {
  PICKED.clear();
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    if(Population.Portfolio[Stock] == 1) {
      PICKED.push_back(Exchange[Stock]);
    }
  }
  CalculateReturnAndRisk(PICKED.size());
  Population.Return = ExpectedReturn;
  Population.Risk = Risk;
}
