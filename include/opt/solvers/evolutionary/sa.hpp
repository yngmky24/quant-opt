#pragma once
#include "opt/core/types.hpp"
#include "opt/core/random.hpp"
#include <cmath>

namespace opt::solvers {
  class SimulatedAnnealing {
  private:
    int max_generation;
    int pop_size; // population size
    double temp;  // temperature
    double q;     // cooling rate
    double step;  // step size
    core::Random rng;

    struct Individual {
      core::Vector position;
      double fitness;      
    };
    std::vector<Individual> population;

  public:
    SimulatedAnnealing(
      int max_gen = 1000,
      int pop_size = 50,
      double temp = 1000,
      double q = 0.98,
      double step = 0.1,
      int seed = 24
    ):max_generation(max_gen),
    pop_size(pop_size),
    temp(temp),
    q(q),
    step(step),
    rng(seed) {}

    template<typename Problem>
    opt::core::SingleObjectiveResult minimize(Problem& problem) {
      opt::core::SingleObjectiveResult result;
      result.history.reserve(max_generation);
      
      int dim = problem.dimension();
      core::Bounds bounds = problem.bounds();
      population.resize(pop_size);

      // Track the global best
      double best_value = std::numeric_limits<double>::infinity();
      opt::core::Vector best_position(dim);

      // Initialization
      for (int id = 0; id < pop_size; id++) {
        population[id].position = rng.uniform_vector(bounds);

        // Evaluate initial fitness
        population[id].fitness = problem.evaluate(population[id].position);
        
        // Update global best
        if(population[id].fitness < best_value) {
          best_value = population[id].fitness;
          best_position = population[id].position;
        }
      }

      // Generation loop
      for (int gen = 0; gen < max_generation; gen++) {
        for (int id = 0; id < pop_size; id++) {
          // Perturbation
          core::Vector x_new = population[id].position;
          for (int d = 0; d < dim; d++) {
            x_new[d] += rng.uniform(-step, step);
          }
          // Clamp new position to bounds
          x_new = x_new.cwiseMax(bounds.lower).cwiseMin(bounds.upper);
          
          // Compute energy difference
          double energy_new = problem.evaluate(x_new);
          double Delta = energy_new - population[id].fitness;
          
          // Metropolis check
          bool accept = (Delta <= 0) || (rng.uniform() <= exp(-Delta/temp));
          if(accept) {
            population[id].position = x_new;
            population[id].fitness = energy_new;

            if(energy_new < best_value) {
              best_value = energy_new;
              best_position = x_new;
            }
          }
        }
        // Cool down
        temp*=q;

        // Record global best
        result.history.push_back(best_value);
      }
      // return final solution
      result.best_params = best_position;
      result.best_value = best_value;
      result.iterations = max_generation;
      return result;
    } // opt::core::SingleObjectiveResult minimize
  };
} // namespace opt::solvers
