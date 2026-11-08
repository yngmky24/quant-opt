#include "Reproduction.hpp"
#include <iostream>
// Constructor to accept an SMS_EMOA instance
Reproduction::Reproduction(vector<Individual>& population, Individual& individual) {
  Individual offspring = Crossover(population, individual);
  newOffspring = Mutation(offspring);
  // std::cout << newOffspring.Return << " " << newOffspring.Risk << std::endl;
};

Individual Reproduction::Crossover(vector<Individual>& population, Individual& individual) {
  // Randomly select two parents from the parent population
  int random1 = rand()%individual.Neighborhood.size();
  int random2 = rand()%individual.Neighborhood.size();

  int index_1 = individual.Neighborhood[random1].first;
  int index_2 = individual.Neighborhood[random2].first;

  // std::cout << index_1 << " " << index_2 << std::endl;
  
  Individual offspring;
  
  // Using random single point crossover
  int CrossoverPoint = rand()%MaxPortfolioSize;
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    if(Stock <= CrossoverPoint) {
      offspring.Portfolio[Stock] = population[index_1].Portfolio[Stock];
    }
    else {
      offspring.Portfolio[Stock] = population[index_2].Portfolio[Stock];
    }
  }
  // evalAgent.ReturnAndRiskEvaluation(offspring);
  return offspring;
}

Individual Reproduction::Mutation(Individual& offspring) {
  Individual MutatedOffspring;
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    double Probability = static_cast<double>(rand())/static_cast<double>(RAND_MAX);
    if(Probability < MutationRate) {
      MutatedOffspring.Portfolio[Stock] = abs(1 -  offspring.Portfolio[Stock]);
    }
    else {
      MutatedOffspring.Portfolio[Stock] = offspring.Portfolio[Stock];
    }
  }
  evalAgent.ReturnAndRiskEvaluation(MutatedOffspring);
  return MutatedOffspring;
}

Individual Reproduction::SetNewOffspring() {
  return newOffspring;
}
