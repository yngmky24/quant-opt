#pragma once
#include <vector>
#include "Individual.hpp"
#include "FitnessEvaluation.hpp"
using std::vector;

#define MutationRate      double(1.0/MaxPortfolioSize)

class Reproduction {
  private:
  Individual newOffspring;
  FitnessEvaluation evalAgent;
  public:
  // Constructor to accept an SMS_EMOA instance
  Reproduction(vector<Individual>& population, Individual& individual);

  Individual Crossover(vector<Individual>& population, Individual& individual);
  Individual Mutation(Individual& offspring);
  Individual SetNewOffspring();
};
