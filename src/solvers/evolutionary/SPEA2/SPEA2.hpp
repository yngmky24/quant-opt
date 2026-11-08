#pragma once

#include <vector>
using namespace std;
#include "SPEA2Individual.hpp"
#include "ParetoRecorder.hpp"

#define MaxPopulationSize 10
#define MaxArchiveSize    10
#define MaxGeneration     100
#define k                static_cast<int>(sqrt(MaxPopulationSize + MaxArchiveSize))
#define CrossoverRate    0.9
#define MutationRate     static_cast<double>(1/30.0)
class SPEA2 {
  private:
    int CurrentExperiment;
    int CurrentGeneration;
    const int StoppingCriteria; // Maximum number of iterations


    vector<Individual> CurrentPopulation;   // P
    vector<Individual> ExternalPopulation;  // EP
    vector<Individual> CombinedPopulation;  // P + EP
    void InitializePopulation();
    void FitnessAssignment();
    void EnvironmentalSelection();
    vector<Individual> MatingSelection();
    void Variation(vector<Individual>& Parents);
    void ExportSolution(vector<Individual>& EP, ParetoFront& recorder);
  public:
    SPEA2(
    ) : CurrentExperiment(0), 
        CurrentGeneration(0), 
        StoppingCriteria(MaxGeneration),
        CurrentPopulation(MaxPopulationSize),
        ExternalPopulation(MaxArchiveSize){};
    void Optimize();
};