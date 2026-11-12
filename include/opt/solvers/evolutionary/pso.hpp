#pragma once
#include "opt/core/types.hpp"
#include <random>

namespace opt::solvers {
  class PSO {
  private:
    int max_generation;
    int pop_size;  // population size
    double w;      // inertia
    double c1;     // cognitive factor
    double c2;     // social factor
    std::mt19937_64 rng;
    
    struct Particle{
      core::Vector position;
      core::Vector velocity;
      double fitness;
      double best_value;
      core::Vector best_position;
    };
    std::vector<Particle> population;

  public:
    PSO(
      int max_gen = 500,
      int popsize = 50, 
      double w = 0, 
      double c1 = 0.2, 
      double c2 = 0.8,
      unsigned int seed = 24
    ):max_generation(max_gen),
    pop_size(popsize), 
    w(w), 
    c1(c1), 
    c2(c2),
    rng(seed) {}
    
    template<typename Problem>
    opt::core::SingleObjectiveResult minimize(const Problem& problem) {
      opt::core::SingleObjectiveResult result;
      result.history.reserve(max_generation);

      int dim = problem.dimension();
      core::Bounds bound = problem.bounds();
      population.resize(pop_size);
      std::uniform_real_distribution<double> dist(0.0, 1.0);
      std::uniform_int_distribution<int> r_id(0,pop_size - 1);

      // Track the global best
      double best_value = std::numeric_limits<double>::infinity();
      opt::core::Vector best_position(dim);

      // Initialization
      for (int id = 0; id < pop_size; id++) {
        population[id].position.resize(dim);
        population[id].velocity.resize(dim);
        population[id].velocity.setZero();
        for (int d = 0; d < dim; d++) {
          double r = dist(rng);
          population[id].position[d] = bound.lower[d] + r * (bound.upper[d] - bound.lower[d]);          
        }
        
        // Evaluate fitness and set initial best_value
        population[id].fitness = problem.evaluate(population[id].position);
        population[id].best_value = population[id].fitness;
        population[id].best_position = population[id].position;

        // Update global best
        if(population[id].fitness < best_value) {
          best_value = population[id].fitness;
          best_position = population[id].best_position;
        }
      }
      
      // Generation loop
      for (int gen = 0; gen < max_generation; gen++) {
        for (int id = 0; id < pop_size; id++) {
          // Update Mechanism
          double r1 = dist(rng);
          double r2 = dist(rng);
          
          // Velocity
          population[id].velocity = (w * population[id].velocity) + 
                                    (c1 * r1 * (population[id].best_position - population[id].position)) +
                                    (c2 * r2 * (best_position - population[id].position));

          // Position
          population[id].position += population[id].velocity;

          // Out-of-bound correction: clamp position to bounds
          population[id].position = population[id].position.cwiseMax(bound.lower).cwiseMin(bound.upper);

          // Evaluate new fitness
          population[id].fitness = problem.evaluate(population[id].position);

          // Update personal best and global best
          if (population[id].fitness < population[id].best_value) {
            population[id].best_value = population[id].fitness;
            population[id].best_position = population[id].position;
            if(population[id].best_value < best_value) {
              best_value = population[id].best_value;
              best_position = population[id].best_position;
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
    } // opt::core::SingleObjectiveResult minimize()
  };
} // namespace opt::solvers
