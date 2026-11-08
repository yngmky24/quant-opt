#pragma once
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>
#include "Individual.hpp"
#include "FitnessEvaluation.hpp"
#include "ParetoRecorder.hpp"
using namespace std;

#define MaxPopulationSize   100
#define MaxGeneration       250
#define MaxExperiment       1
#define MaxNeighborhoodSize 10
#define H                   10 // Parameter to initialize weight vector

class MOEAD {
  private:
    int CurrentExperiment;
    int CurrentGeneration;
    const int StoppingCriteria; // Maximum number of iterations
    const int PopulationSize;   // Subproblem size(N)
    const int NeighborhoodSize; // Neighborhood size(T)

    vector<Individual> CurrentPopulation;   // P
    vector<Individual> ExternalPopulation;  // EP
    vector<pair<double, double>> Lambda;    // Weight
    struct {
      double f1;
      double f2;
    } z;                                    // Ideal Point or Reference Point
    
    void InitializeWeightVector();
    void InitializePopulation();
    void UpdateReferencePoint(Individual& individual);
    void UpdateNeighborhood(Individual& offspring, int iPop);
    void UpdateExternalPopulation(Individual& individual);
    void ExportSolution(vector<Individual>& EP, ParetoFront& recorder);
    void Run();
  public:
    MOEAD(
      const int iteration /*Maximum number of iterations*/,
      const int subproblem_size /*Population size*/,
      const int t /*Neighborhood size*/
    ) : CurrentExperiment(0), 
        CurrentGeneration(0), 
        StoppingCriteria(iteration),
        PopulationSize(subproblem_size), 
        NeighborhoodSize(t),
        CurrentPopulation(PopulationSize),
        Lambda(PopulationSize),
        z({0, DBL_MAX}){}

    void Optimize();
};