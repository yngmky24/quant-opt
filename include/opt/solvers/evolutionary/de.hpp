#pragma once
#include "opt/core/types.hpp"
#include <cstdlib>
#include <random>

namespace opt::solvers {
  class DE {
  private:    
    int max_generation;
    int pop_size; // population size
    double Cr;    // crossover rate
    double F;     // scaling factor
    std::mt19937_64 rng;

    struct Individual {
      opt::core::Vector position;
      opt::core::Vector trial;
      double fitness_val;
    };
    std::vector<Individual> population;

  public:
    DE(
      int max_gen = 500,
      int pop = 50,
      double cr = 0.8,
      double f = 0.5,
      unsigned int seed = 24
    ):max_generation(max_gen),
      pop_size(pop),
      Cr(cr),
      F(f),
      rng(seed) {}
    
    template <typename Problem>
    opt::core::SingleObjectiveResult minimize(const Problem& problem) {
      opt::core::SingleObjectiveResult result;
      result.history.reserve(max_generation);

      int dim = problem.dimension();
      opt::core::Bounds bounds = problem.bounds();
      std::uniform_real_distribution<double> dist(0.0, 1.0);
      std::uniform_int_distribution<int> r_id(0,pop_size - 1);

      // Track the global best
      double best_value = std::numeric_limits<double>::infinity();
      opt::core::Vector best_position(dim);

      // Initialization      
      population.resize(pop_size);
      
      for (int id = 0; id < pop_size; id++) {
        population[id].position.resize(dim);
        population[id].trial.resize(dim);

        for (int d = 0; d < dim; d++) {
          double r = dist(rng); // generates a random double in [0.0, 1.0)
          population[id].position[d] = bounds.lower[d] + r * (bounds.upper[d] - bounds.lower[d]);
        }

        // Evaluate fitness
        population[id].fitness_val = problem.evaluate(population[id].position);
        
        // Update global best
        if(population[id].fitness_val < best_value) {
          best_value = population[id].fitness_val;
          best_position = population[id].position;
        }
      }

      // Generation loop
      for (int gen = 0; gen < max_generation; gen++) {
        // Mutation
        for (int id = 0; id < pop_size; id++) {
          // Randomly pick 3 individuals
          int id_a, id_b, id_c;
          do {id_a = r_id(rng);} while(id_a==id);
          do {id_b = r_id(rng);} while(id_b==id_a || id_b==id);
          do {id_c = r_id(rng);} while(id_c==id_a || id_c==id_b || id_c == id);

          // Generate new trial position          
          population[id].trial = population[id_a].position + F * (population[id_b].position - population[id_c].position); 
        }

        // Crossover
        for (int id = 0; id < pop_size; id++) {
          int r_dim = rand()%dim;
          for (int d = 0; d < dim; d++) {
            double r = dist(rng);

            if(r <= Cr || r_dim == d) {
              continue;
            }
            else {
              population[id].trial[d] = population[id].position[d];
            }
          }
        }

        // Selection
        for (int id = 0; id < pop_size; id++) {
          double trial_fitness = problem.evaluate(population[id].trial);

          // Greedy selection
          if(trial_fitness < population[id].fitness_val) {
            population[id].position = population[id].trial;
            population[id].fitness_val = trial_fitness;
            
            // Update global best solution
            if(trial_fitness < best_value) {
              best_value = trial_fitness;
              best_position = population[id].position;
            }
          }
        }
        result.history.push_back(best_value);
      }
      // return final solution
      result.best_params = best_position;
      result.best_value = best_value;
      result.iterations = max_generation;
      return result;
    } //opt::core::SingleObjectiveResult minimize
  }; 
} // namespace opt::solver
