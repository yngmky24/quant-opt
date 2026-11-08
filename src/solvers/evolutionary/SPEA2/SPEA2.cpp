#include "SPEA2.hpp"
#include "FitnessEvaluation.hpp"
#include <algorithm>
#include <sstream>
#include <fstream>
/*
  1. Initialization
      stock = rand()%2
  2. Fitness assignment
      *Calculate return and risk for each portfolio
      *Combine current population and archive population
      *Calculate strength value, raw fitness
      *Calculate density:
        **Calculate the distance (x, y) from each individual to its neighbors
        **Sort the distances
        **Get the k_index
          int k_index = std::min(static_cast<int>(k), static_cast<int>(distances.size()) - 1); // in case k > population size
        **Get the distance value from k_index
          double kth_distance = distances[k_index];
        **Calculate density
        k = static_cast<int>(sqrt(MaxPopulationSize + MaxArchiveSize))
        CombinedPopulation[i].density = 1.0 / (kth_distance + 2.0);  // +2 to avoid div by zero
      *Calculate final fitness value
        Fitness = raw_fitness + density;
  3. Enviromental selection
      *new_archive = null
      *Select individuals with Fitness < 1, and push it to the new archive
      *(a)If new archive not full, fill it with the best dominated individuals (by fitness+density)
          **sort combined population by final fitness in ascending order
          **push_back individuals with Fitness>1 into the archive
      *(b)If new archive too big, truncate by removing the most crowded individuals
          **calculate distance matrix (distance from one invididual to other indv)(same as above in fitness assignment)
          **iteratively remove the individual with the smallest nearest‑neighbor distance
            ***compute for each i the distance to its nearest neighbor
            ***find the index with lowest nearest distance
            ***erase from archive and distance matrix
      *Main_Archive <- new_archive
  4. Mating selection (two parents per loop)
      *Select parents using tournament selection
      *randomly select 4 indviduals = p1, p2, p3, p4
      *Parent1 = winner (p1 & p2)
      *Parent2 = winner (p3 & p4)
  5. Variation (input = Parent1, Parent2, output = Child1, Child2)
      *Crossover rate = 0.9; mutation rate = 0.1
      *index 0-14(part 1)
      *index 15-29(part 2)
      
      *bitwise mutation (0-->1 || 1-->0)

  // Main Loop:
  InitializePopulation();
  while(CurrentGeneration < StoppingCriteria) {
    if(CurrentGeneration > 0) {
      int indvIndex = 0;
      while(indvIndex < MaxPopulationSize) {
        vector<Individual> Parents = MatingSelection();
        Variation(Parents);
        indvIndex += 2;
      }
    }
    FitnessAssignment();
    EnvironmentalSelection();
    CurrentGeneration++;
  }
*/
std::string debug_file_name = "spea2_TSX_2023_01_Pop" + std::to_string(MaxPopulationSize) + "_Archive" + std::to_string(MaxArchiveSize) + "_Gen" + std::to_string(MaxGeneration) + ".txt";
std::ofstream debug(debug_file_name);

void SPEA2::InitializePopulation() {
  debug << "INITIALIZATION" << std::endl;
  // Create empty archive
  ExternalPopulation.resize(0);
  // Generate initial population 
  for(auto& individual : CurrentPopulation) {
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {  
      individual.Portfolio[Stock] = WINDOWS_rand() % 2; // Randomly select stocks (0 or 1)
      debug << individual.Portfolio[Stock] << " ";
    }
    debug << std::endl;
  }
}
#include <iomanip>
void SPEA2::FitnessAssignment() {
  debug << "FITNESS ASSIGNMENT" << std::endl;
  debug << "Return and Risk inside the current population\n";
  for(auto& individual : CurrentPopulation) {
    FitnessEvaluation evalAgent(individual);
    debug << fixed << setprecision(15) << individual.Return << "," << individual.Risk << std::endl;
  }
  CombinedPopulation = CurrentPopulation;
  CombinedPopulation.insert(CombinedPopulation.end(), ExternalPopulation.begin(), ExternalPopulation.end());
  // Calculate strength value of each individual in the current population & external population
  for (int i = 0; i < CombinedPopulation.size(); ++i) {
    CombinedPopulation[i].strength = 0;
    for (int j = 0; j < CombinedPopulation.size(); ++j) {
      if (i == j) continue;
      
      if (
        (CombinedPopulation[i].Return >= CombinedPopulation[j].Return &&
        CombinedPopulation[i].Risk <= CombinedPopulation[j].Risk) &&
        (CombinedPopulation[i].Return > CombinedPopulation[j].Return ||
        CombinedPopulation[i].Risk < CombinedPopulation[j].Risk)
      ) {
        CombinedPopulation[i].strength++;
      }
    }
  }
  // Calculate raw fitness R(i) for each individual in the current population & external population
  for (int i = 0; i < CombinedPopulation.size(); ++i) {
    CombinedPopulation[i].raw_fitness = 0;
    for (int j = 0; j < CombinedPopulation.size(); ++j) {
      if (i == j) continue;

      // Check if individual j dominates individual i
      if (
        (CombinedPopulation[j].Return >= CombinedPopulation[i].Return &&
        CombinedPopulation[j].Risk <= CombinedPopulation[i].Risk) &&
        (CombinedPopulation[j].Return > CombinedPopulation[i].Return ||
        CombinedPopulation[j].Risk < CombinedPopulation[i].Risk)
      ) {
        CombinedPopulation[i].raw_fitness += CombinedPopulation[j].strength;
      }
    }
  }

  // Compute density values using k-th nearest neighbor in objective space (Return, Risk)
  for (int i = 0; i < CombinedPopulation.size(); i++) {
    vector<double> distances;
    for (int j = 0; j < CombinedPopulation.size(); j++) {
      if (i == j) continue;

      double d_return = CombinedPopulation[i].Return - CombinedPopulation[j].Return;
      double d_risk = CombinedPopulation[i].Risk - CombinedPopulation[j].Risk;

      double distance = sqrt(d_return * d_return + d_risk * d_risk);
      distances.push_back(distance);
    }

    std::sort(distances.begin(), distances.end());
    int k_index = std::min(static_cast<int>(k-1), static_cast<int>(distances.size()) - 1);
    double kth_distance = distances[k_index];

    CombinedPopulation[i].density = 1.0 / (kth_distance + 2.0);  // +2 to avoid div by zero
  }

  // Final fitness value calculation for the current population
  debug << "Fitnesses inside the combined population" << std::endl;
  for(auto& individual : CombinedPopulation) {
    individual.Fitness = individual.raw_fitness + individual.density;
    debug << "Return: " << individual.Return
          << ", Risk: " << individual.Risk
          << ", Strength:" << individual.strength 
          << ", Raw Fitness: " << individual.raw_fitness 
          << ", Density: " << individual.density 
          << ", Final Fitness: " << individual.Fitness 
          << std::endl;
  }
}

void SPEA2::EnvironmentalSelection() {
  // 1) Calculate archive = all non‑dominated individuals (Fitness < 1)
  vector<Individual> newArchive;
  for (auto& ind : CombinedPopulation) {
    if (ind.Fitness < 1.0) {
      newArchive.push_back(ind);
    }
  }

  // 2a) If archive not full, fill it with the best dominated individuals (by fitness+density)
  if (newArchive.size() < MaxArchiveSize) {
    // sort combined population by final fitness ascending
    sort(CombinedPopulation.begin(), CombinedPopulation.end(),
         [](auto& a, auto& b) { 
          return a.Fitness < b.Fitness; 
        });
    for (auto& ind : CombinedPopulation) {
      if (newArchive.size() == MaxArchiveSize) break;
      if (ind.Fitness >= 1.0) {
        newArchive.push_back(ind);
      }
    }

  } 
  // 2b) If archive too big, truncate by removing the most crowded individuals
  else if (newArchive.size() > MaxArchiveSize) {
    // build distance matrix in objective space (Return, Risk)
    int DistanceMatrix = newArchive.size();
    vector<vector<double>> dist(DistanceMatrix, vector<double>(DistanceMatrix, 0.0));
    for (int i = 0; i < DistanceMatrix; ++i) {
      for (int j = i+1; j < DistanceMatrix; ++j) {
        double d_return = newArchive[i].Return - newArchive[j].Return;
        double d_risk = newArchive[i].Risk   - newArchive[j].Risk;
        double d  = sqrt(d_return*d_return + d_risk*d_risk);
        dist[i][j] = dist[j][i] = d;
      }
      dist[i][i] = std::numeric_limits<double>::infinity();
    }

    // iteratively remove the individual with the smallest nearest‑neighbor distance
    while (newArchive.size() > MaxArchiveSize) {
      // compute for each i the distance to its nearest neighbor
      vector<double> nearest(newArchive.size());
      for (int i = 0; i < newArchive.size(); ++i) {
        nearest[i] = *std::min_element(dist[i].begin(), dist[i].end());
      }
      // find the index with lowest nearest distance
      int removeIdx = std::min_element(nearest.begin(), nearest.end()) - nearest.begin();

      // erase from archive and distance matrix
      newArchive.erase(newArchive.begin() + removeIdx);
      dist.erase(dist.begin() + removeIdx);
      for (auto& row : dist) {
        row.erase(row.begin() + removeIdx);
      }
    }
  }

  // 3) Set the new archive
  ExternalPopulation = newArchive;
  CurrentPopulation.resize(0);
  debug << "Archive after environmental selection:\n";
  for (auto& individual : ExternalPopulation) {
    debug << "Return = " << individual.Return 
          << ", Risk = " << individual.Risk 
          << ", Fitness = " << individual.Fitness 
          << std::endl;
  }
}

vector<Individual> SPEA2::MatingSelection() {
  // Select parents from the archive using binary tournament selection
  Individual ParentA, ParentB;
  debug << "MATING SELECTION in GEN" << CurrentGeneration << std::endl;
  int parent_a1 = WINDOWS_rand() % MaxPopulationSize;
  int parent_a2 = WINDOWS_rand() % MaxPopulationSize;
  int parent_b1 = WINDOWS_rand() % MaxPopulationSize;
  int parent_b2 = WINDOWS_rand() % MaxPopulationSize;
  debug << "p1 : " << parent_a1 << ", " << ExternalPopulation[parent_a1].Return << ", " 
        << ExternalPopulation[parent_a1].Risk << std::endl;
  debug << "p2 : " << parent_a2 << ", " << ExternalPopulation[parent_a2].Return << ", "
        << ExternalPopulation[parent_a2].Risk << std::endl;
  debug << "p3 : " << parent_b1 << ", " << ExternalPopulation[parent_b1].Return << ", "
        << ExternalPopulation[parent_b1].Risk << std::endl;
  debug << "p4 : " << parent_b2 << ", " << ExternalPopulation[parent_b2].Return << ", "
        << ExternalPopulation[parent_b2].Risk << std::endl;
  if(ExternalPopulation[parent_a1].Fitness < ExternalPopulation[parent_a2].Fitness) {
    ParentA = ExternalPopulation[parent_a1];
  } else {
    ParentA = ExternalPopulation[parent_a2];
  }
  if(ExternalPopulation[parent_b1].Fitness < ExternalPopulation[parent_b2].Fitness) {
    ParentB = ExternalPopulation[parent_b1];
  } else {
    ParentB = ExternalPopulation[parent_b2];
  }
  debug << "Selected Parents: A(" << ParentA.Return << ", " << ParentA.Risk << "), "
        << "B(" << ParentB.Return << ", " << ParentB.Risk << ")" << std::endl;
  return {ParentA, ParentB};
}

void SPEA2::Variation(vector<Individual>& Parents) {
  debug << "VARIATION in GEN" << CurrentGeneration << std::endl;
  debug << "Crossover\n";
  // Perform crossover and mutation on the selected parents to create offspring
  Individual Offspring[2];
  double Probability = static_cast<double>(WINDOWS_rand())/static_cast<double>(WINDOWS_RAND_MAX);
  debug << "Probability = " << Probability << std::endl;
  if(Probability < CrossoverRate) {
    int crossover_point = WINDOWS_rand() % MaxPortfolioSize;
    debug << "Crossover point = " << crossover_point << std::endl;
    for(int i = 0; i < crossover_point; i++) {
      if(i < crossover_point) {
        Offspring[0].Portfolio[i] = Parents[0].Portfolio[i];
        Offspring[1].Portfolio[i] = Parents[1].Portfolio[i];
      } 
      else {
        Offspring[0].Portfolio[i] = Parents[1].Portfolio[i];
        Offspring[1].Portfolio[i] = Parents[0].Portfolio[i];
      }
    } 
  }
  else {
    Offspring[0].Portfolio = Parents[0].Portfolio;
    Offspring[1].Portfolio = Parents[1].Portfolio;
  }

  // Perform mutation on the offspring
  debug << "Mutation" << endl;
  for(int indv = 0; indv < sizeof(Offspring)/sizeof(Offspring[0]); indv++) {
    debug << "Offspring[" << indv << "]" << endl;
    for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
      double Probability = static_cast<double>(WINDOWS_rand())/static_cast<double>(WINDOWS_RAND_MAX);
      if(Probability < MutationRate) {
        Offspring[indv].Portfolio[Stock] = !Offspring[indv].Portfolio[Stock];
      }
      debug << Offspring[indv].Portfolio[Stock];
    }
    debug << endl;
    CurrentPopulation.push_back(Offspring[indv]);
  }
  // Ensure the population size does not exceed the maximum
  if(CurrentPopulation.size() > MaxPopulationSize) {
    CurrentPopulation.resize(MaxPopulationSize);
  }
}

void SPEA2::ExportSolution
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
    // Check if the individual is already in the archive
    bool isDuplicate = false;
    for (int epop = 0; epop < iPop; epop++) {
      if (EP[iPop].Return == EP[epop].Return && EP[iPop].Risk == EP[epop].Risk) {
        isDuplicate = true;
        break;
      }
    }
    if (isDuplicate) {
      continue; // Skip recording if it's a duplicate
    }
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

void SPEA2::Optimize() {
  InitializePopulation();
  while(CurrentGeneration < StoppingCriteria) {
    debug << "GENERATION: " << CurrentGeneration << std::endl;
    if(CurrentGeneration > 0) {
      int indvIndex = 0;
      while(indvIndex < MaxPopulationSize) {
        vector<Individual> Parents = MatingSelection();
        Variation(Parents);
        indvIndex += 2;
      }
    }
    FitnessAssignment();
    EnvironmentalSelection();
    CurrentGeneration++;
  }
  ExportSolution(ExternalPopulation, Recorder);
}