#include "MOEA-D.hpp"
#include "Reproduction.hpp"
#include "Tchebycheff.hpp"
#include "WeightedSum.hpp"
#include <sstream>

void MOEAD::InitializeWeightVector() {
  // Initialize {0/H, 1/H, ..., H/H}
  double lambda_pool[H+1];
  for(int pool_index = 0; pool_index <= H; pool_index++) {
    lambda_pool[pool_index] = static_cast<double>(pool_index) / static_cast<double>(H);
  }

  // Initialize weight vectors
  for(int lambda = 0; lambda < PopulationSize; lambda++) {
    int randindex = rand()%(H+1);
    Lambda[lambda].first = lambda_pool[randindex];
    Lambda[lambda].second = 1 - Lambda[lambda].first;
    // std::cout << Lambda[lambda].first << " " << Lambda[lambda].second << std::endl;
  }
}

void MOEAD::InitializePopulation() {
  // Initialize EP
  ExternalPopulation.resize(0);

  // Compute the euclidean distance between each pair of weight vectors
  vector<vector<pair<int, double>>> EuclideanDistance;
  EuclideanDistance.resize(PopulationSize);
  for(int iPop = 0; iPop < PopulationSize; iPop++) {
    for(int jPop = 0; jPop < PopulationSize; jPop++) {
      double dist = pow(Lambda[iPop].first - Lambda[jPop].first, 2) +
                    pow(Lambda[iPop].second - Lambda[jPop].second, 2);
      EuclideanDistance[iPop].push_back(make_pair  (jPop, sqrt(dist)  ));
    }
  }
  
  // Copy the T closest pairs into Neighborhood of iPop 
  for(int iPop = 0; iPop < PopulationSize; iPop++) {
    sort(EuclideanDistance[iPop].begin(), 
        EuclideanDistance[iPop].end(),
        [](pair<int, double>& pair1, pair<int, double>& pair2) {
          // Sort by distance first (ascending)
          if (pair1.second != pair2.second) 
            return pair1.second < pair2.second;
          // If distances are equal, sort by index (ascending)
          return pair1.first < pair2.first;
        });

    
    CurrentPopulation[iPop].Neighborhood = vector<pair<int, double>>(
      EuclideanDistance[iPop].begin(),
      EuclideanDistance[iPop].begin() + NeighborhoodSize
    );
  }


  // Generate initial population randomly
  for(int iPop = 0; iPop < PopulationSize; iPop++) {
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      double Probability = static_cast<double>(rand())/static_cast<double>(RAND_MAX);
      if(Probability > 0.5) {
        CurrentPopulation[iPop].Portfolio[Stock] = 1;
      }
      else {
        CurrentPopulation[iPop].Portfolio[Stock] = 0;
      }
    }
    
    FitnessEvaluation evalAgent(CurrentPopulation[iPop]);
  }

  // Calculate the FV of each individual
  for(int iPop = 0; iPop < PopulationSize; iPop++) {
    Individual individual = CurrentPopulation[iPop];
     CurrentPopulation[iPop].FV = WeightedSum()
     ({individual.Return, individual.Risk},
      {Lambda[iPop].first, Lambda[iPop].second});
  }
  
  for(int iPop = 0; iPop < PopulationSize; iPop++) {
    UpdateExternalPopulation(CurrentPopulation[iPop]);
  }
}

void MOEAD::UpdateReferencePoint(Individual& individual) {
  if(individual.Return > z.f1) {
    z.f1 = individual.Return;
  }
  if(individual.Risk < z.f2) {
    z.f2 = individual.Risk;
  }
}

void MOEAD::UpdateNeighborhood(Individual& offspring, int iPop) {
  for(int n = 0; n < NeighborhoodSize; n++) {
    int index = CurrentPopulation[iPop].Neighborhood[n].first;

    // Recalculate offspring's fitness for each neighbor weight vector
    double OffspringSolution = WeightedSum()(
      {offspring.Return, offspring.Risk},
      {Lambda[index].first, Lambda[index].second}
    );
    double NeighborhoodSolution = CurrentPopulation[index].FV;

    // Update the neighborhood solution if the offspring is better (maximization)
    if(OffspringSolution >= NeighborhoodSolution) {
      // Copy the neighborhood first to preserve the neighborhood structure
      vector<pair<int, double>> neighborhood = CurrentPopulation[index].Neighborhood;
      // Update the neighborhood with the offspring
      CurrentPopulation[index] = offspring;
      CurrentPopulation[index].FV = OffspringSolution;
      // Restore the neighborhood structure
      CurrentPopulation[index].Neighborhood = neighborhood;
      // std::cout << OffspringSolution << " " << NeighborhoodSolution << " " << index << std::endl;
    }
  }
}

void MOEAD::UpdateExternalPopulation(Individual& individual) {
  // If the external population is empty, add the first individual
  if (ExternalPopulation.empty()) {
    ExternalPopulation.push_back(individual);
    return;
  }

  // Prepare a new external population
  vector<Individual> updatedExternalPopulation;

  bool isDominated = false; // Tracks if the individual is dominated by any existing solution
  
  for(const auto& ep_ind : ExternalPopulation) {
    double EP_f1 = ep_ind.Return;
    double EP_f2 = ep_ind.Risk;

    // Check if the individual is dominated by the current external population member
    if (individual.Return <= EP_f1 && individual.Risk >= EP_f2) {
      isDominated = true;
      updatedExternalPopulation.push_back(ep_ind);
    }
    // Check if the current external population member is dominated by the individual
    else if (individual.Return > EP_f1 && individual.Risk < EP_f2) {
      // Skip adding the dominated solution to the updated external population
      continue;
    }
    // Non-dominated case: Keep the current external population member
    else {
      updatedExternalPopulation.push_back(ep_ind);
    }
  }

  // Add the individual if it is not dominated
  if (!isDominated) {
    updatedExternalPopulation.push_back(individual);
  }

  // Replace the old external population with the updated one
  ExternalPopulation = std::move(updatedExternalPopulation);
}

void MOEAD::ExportSolution
 (
  vector<Individual>& EP/*source*/,
  ParetoFront& recorder /*destination*/
 ) {
  recorder.ER.clear();
  recorder.R.clear();
  recorder.AtExperiment.clear();
  recorder.AtGeneration.clear();
  recorder.Content.clear();
  recorder.Size.clear();
  for (int iPop = 0; iPop < EP.size(); iPop++) {
    // Add new elements
    recorder.ER.push_back(EP[iPop].Return);
    recorder.R.push_back(EP[iPop].Risk);  
    recorder.AtExperiment.push_back(CurrentExperiment + 1);
    recorder.AtGeneration.push_back(CurrentGeneration);

    // Record contents
    int SelectedStockSize = 0;
    std::stringstream PortfolioContent;
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      if(EP[iPop].Portfolio[Stock] == 1) {
        SelectedStockSize++;
        PortfolioContent << Exchange[Stock] << "(" << Stock << ")";
        if(Stock < MaxPortfolioSize - 1) PortfolioContent << "; ";
      }
    }
    recorder.Content.push_back(PortfolioContent.str());
    recorder.Size.push_back(SelectedStockSize);
  }
}

void MOEAD::Run() {
  while(CurrentGeneration < StoppingCriteria) {
    CurrentGeneration++;
    
    for(int iPop = 0; iPop < PopulationSize; iPop++) {
      // Reproduce
      Reproduction reproduceOffspring(CurrentPopulation, CurrentPopulation[iPop]);
      Individual Offspring = reproduceOffspring.SetNewOffspring();

      // Update of Neighboring Solutions
      UpdateNeighborhood(Offspring, iPop);

      // Update External Population
      UpdateExternalPopulation(Offspring);
    }
  }
}

void MOEAD::Optimize() {
  for(int Experiment = 0; Experiment < MaxExperiment; Experiment++) {
    InitializeWeightVector();
    InitializePopulation();
    Run();
    ExportSolution(ExternalPopulation, Recorder);
  }
}