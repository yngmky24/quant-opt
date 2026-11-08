/*

Whale Optimization Algorithm with modified Mutualism phase
inspired by Mutalism phase in Symbiotic Organisms Search (SOS)

*/

#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <fstream>
#include <cmath>

#define FileName "WOAmM_Rastrigin150_P10_b0.1.epin"
#define Dimension 2
// #define Formula "Sum(Xi^2)"
#define Formula "10*2+sum(Xi^2-10*cos(2*Pi*Xi))"
#define MaxIterations 1000
#define Population 10
#define MaxRange 150
#define MinRange -150

using namespace std;

struct Parameters {
  double X[Dimension]; // Position vector
  double D[Dimension]; // Distance from whale to the prey.
  double A[Dimension]; // Coefficient vector
  double C[Dimension]; // Coefficient vector
  double l; // Random number in [-1, 1]
  double Fitness;
};

class WhaleOptimizationAlgorithm {
  int Pi, Pm, Pn;
  double FitnessPi, FitnessPm, FitnessPn;
  double Xi[Dimension], Xm[Dimension], Xn[Dimension];
  double MV[Dimension], BF1, BF2, rnd;

  Parameters Whale[Population];
  double X_b[Dimension]; // Vector position for the best whale.
  double X_bFitness;    // Fitness of the best whale.
  int    X_bIteration; // Keep record of the last iteration where X_b was found.
  int CurrentIteration;
  double a;    // Linearly decreased vector (2 to 0)
  double b;   // Coefficient for log spiral

  public:
  void Initialization() {
    CurrentIteration = 0;
    a = 2;
    b = 0.1;

    // Set the initial position for each whale in the population
    for(int xWhale = 0; xWhale < Population; xWhale++) {
      for(int Dim = 0; Dim < Dimension; Dim++) {
        Whale[xWhale].X[Dim] = (MaxRange+abs(MinRange) * (static_cast<double>(rand())/RAND_MAX)) + MinRange;
      }
    }

    // Calculate fitness level of each whale in the population
    for(int xWhale = 0; xWhale < Population; xWhale++) {
      Whale[xWhale].Fitness = FitnessEvaluation(Whale[xWhale].X[0], Whale[xWhale].X[1]);
    }
    
    // Find the best fitness
    X_bFitness = Whale[0].Fitness;
    int BestWhale = 0;
    for(int xWhale = 1; xWhale < Population; xWhale++) {
      if(Whale[xWhale].Fitness < X_bFitness) {
        X_bFitness = Whale[xWhale].Fitness;
        BestWhale = xWhale;
      }
    }

    // Set the X_b to BestWhale position vector
    for(int Dim = 0; Dim < Dimension; Dim++) {
      X_b[Dim] = Whale[BestWhale].X[Dim];
    }
  }
  
  double FitnessEvaluation(double x, double y) {
    return 20 + pow(x, 2) - 10 * cos(2*M_PI*x) + pow(y, 2) - 10 * cos(2*M_PI*y);
    // return pow(x, 2) + pow(y, 2);
  }

  void AlgorithmMain() {
    // Mutualism Phase
    for(int xWhale = 0; xWhale < Population; xWhale++) {
      Pi = xWhale;
      do {
        Pm = rand()%Population;
      }while(Pm == Pi);
      do {
        Pn = rand()%Population;
      }while(Pn == Pi || Pn == Pm);

      FitnessPi = Whale[xWhale].Fitness;
      FitnessPm = FitnessEvaluation(Whale[Pm].X[0], Whale[Pm].X[1]);
      FitnessPn = FitnessEvaluation(Whale[Pn].X[0], Whale[Pn].X[1]);
      
      for(int Dim = 0; Dim < Dimension; Dim++) {
        Xi[Dim] = Whale[xWhale].X[Dim];
        Xm[Dim] = Whale[Pm].X[Dim];
        Xn[Dim] = Whale[Pn].X[Dim];
      }

      if(FitnessPm < FitnessPn) { // In minimization problem
        for(int Dim = 0; Dim < Dimension; Dim++) {
          MV[Dim] = (Xi[Dim] + Xn[Dim])/2.0;
        }
        for(int Dim = 0; Dim < Dimension; Dim++) {
          rnd = static_cast<double>(rand())/RAND_MAX;
          BF1 = round(1 + rnd);
          Xi[Dim] = Xi[Dim] + rnd * (Xm[Dim] - MV[Dim] * BF1);
        }
        for(int Dim = 0; Dim < Dimension; Dim++) {
          rnd = static_cast<double>(rand())/RAND_MAX;
          BF1 = round(1 + rnd);
          Xn[Dim] = Xn[Dim] + rnd * (Xm[Dim] - MV[Dim] * BF2);
        }
      }
      else {
        for(int Dim = 0; Dim < Dimension; Dim++) {
            MV[Dim] = (Xi[Dim] + Xm[Dim])/2.0;
        }
        for(int Dim = 0; Dim < Dimension; Dim++) {
          rnd = static_cast<double>(rand())/RAND_MAX;
          BF1 = round(1 + rnd);
          Xi[Dim] = Xi[Dim] + rnd * (Xn[Dim] - MV[Dim] * BF1);
        }
        for(int Dim = 0; Dim < Dimension; Dim++) {
          rnd = static_cast<double>(rand())/RAND_MAX;
          BF1 = round(1 + rnd);
          Xm[Dim] = Xm[Dim] + rnd * (Xn[Dim] - MV[Dim] * BF2);
        }
      }

      // Calculate new Fitness, Update if better.
      if(FitnessEvaluation(Xi[0], Xi[1]) < FitnessPi) {
        FitnessPi = FitnessEvaluation(Xi[0], Xi[1]);
        for(int Dim = 0; Dim < Dimension; Dim++) {
          Whale[xWhale].X[Dim] = Xi[Dim]; 
        }
        Whale[xWhale].Fitness = FitnessPi;
      }
      if(FitnessEvaluation(Xm[0], Xm[1]) < FitnessPm) {
        FitnessPm = FitnessEvaluation(Xm[0], Xm[1]);
        for(int Dim = 0; Dim < Dimension; Dim++) {
          Whale[Pm].X[Dim] = Xm[Dim]; 
        }
        Whale[Pm].Fitness = FitnessPm;
      }
      if(FitnessEvaluation(Xn[0], Xn[1]) < FitnessPn) {
        FitnessPn = FitnessEvaluation(Xn[0], Xn[1]);
        for(int Dim = 0; Dim < Dimension; Dim++) {
          Whale[Pn].X[Dim] = Xn[Dim]; 
        }
        Whale[Pn].Fitness = FitnessPn;
      }
    }

     // Find the best fitness
    X_bFitness = Whale[0].Fitness;
    int BestWhale = 0;
    for(int xWhale = 1; xWhale < Population; xWhale++) {
      if(Whale[xWhale].Fitness < X_bFitness) {
        X_bFitness = Whale[xWhale].Fitness;
        BestWhale = xWhale;
      }
    }

    // Set the X_b to BestWhale position vector
    for(int Dim = 0; Dim < Dimension; Dim++) {
      X_b[Dim] = Whale[BestWhale].X[Dim];
    }
    
    // Main WOA Procedure
    if(a > 0) {
      a = ((double(MaxIterations) - double(CurrentIteration) - 1) / double(MaxIterations)) * 2;
    }
    for(int xWhale = 0; xWhale < Population; xWhale++) {
      // Generate new coefficient for every dimension.
      for(int Dim = 0; Dim < Dimension; Dim++) {
        double r = static_cast<double>(rand())/RAND_MAX;
        Whale[xWhale].A[Dim] = (2 * a * r) - a;
        Whale[xWhale].C[Dim] = (2 * r);
      }
      Whale[xWhale].l = (1 + abs(-1)) * static_cast<double>(rand())/RAND_MAX - 1; // This is very important!!!

      double p = static_cast<double>(rand())/RAND_MAX;
      if(p < 0.5) { // Either do Encircling Prey or Search for Prey based on |A|.
        for(int Dim = 0; Dim < Dimension; Dim++) {
          if(abs(Whale[xWhale].A[Dim]) < 1) { // Encircling Prey (exploitation)
            Whale[xWhale].D[Dim] = abs(Whale[xWhale].C[Dim] * X_b[Dim] - Whale[xWhale].X[Dim]);
            Whale[xWhale].X[Dim] = X_b[Dim] - Whale[xWhale].A[Dim] * Whale[xWhale].D[Dim];
          }
          else if(abs(Whale[xWhale].A[Dim]) >= 1) { // Search for Prey (exploration)
            int X_rand = rand()%Population;
            Whale[xWhale].D[Dim] = abs(Whale[xWhale].C[Dim] * Whale[X_rand].X[Dim] - Whale[xWhale].X[Dim]);
            Whale[xWhale].X[Dim] = Whale[X_rand].X[Dim] - Whale[xWhale].A[Dim] * Whale[xWhale].D[Dim];
          }
        }
      }
      else if(p >= 0.5) { // Do spiral equation of bubble-net feeding method (exploitation).
        for(int Dim = 0; Dim < Dimension; Dim++) {
          Whale[xWhale].D[Dim] = abs(X_b[Dim] - Whale[xWhale].X[Dim]);
          Whale[xWhale].X[Dim] = Whale[xWhale].D[Dim] * exp(b* Whale[xWhale].l) * cos(2 * M_PI * Whale[xWhale].l) + X_b[Dim];
        }
      }
    }

    for(int xWhale = 0; xWhale < Population; xWhale++) {
      // Check if any search agent went beyond the search space
      for(int Dim = 0; Dim < Dimension; Dim++) {
        if(Whale[xWhale].X[Dim] > MaxRange) {
          Whale[xWhale].X[Dim] = MaxRange;
        }
        if(Whale[xWhale].X[Dim] < MinRange) {
          Whale[xWhale].X[Dim] = MinRange;
        }
      }

      // Calculate the fitness of each search agent
      Whale[xWhale].Fitness = FitnessEvaluation(Whale[xWhale].X[0], Whale[xWhale].X[1]);

      // Update X_b if there is a better solution
      if(Whale[xWhale].Fitness < X_bFitness) {
        X_bFitness = Whale[xWhale].Fitness;
        X_bIteration = CurrentIteration;
        for(int Dim = 0; Dim < Dimension; Dim++) {
          X_b[Dim] = Whale[xWhale].X[Dim];
        }
      }
    }
  }

  void MainFunction() {
    Initialization();
    while(CurrentIteration < MaxIterations) {
      if(CurrentIteration != 0) {
        AlgorithmMain();
      }
      CurrentIteration++;
    }            
    // PrintAnswer();
  }

  void PrintAnswer() {
    cout << "Current Iteration : " << CurrentIteration << endl;
    cout << "a : " << a << endl;
    cout << "x\t\ty\t\tFitness" << endl;
    cout << scientific << setprecision(5);
    for(int xWhale = 0; xWhale < Population; xWhale++) {
      for(int Dim = 0; Dim < Dimension; Dim++) {
        cout << Whale[xWhale].X[Dim] << "\t";
      }
      cout << Whale[xWhale].Fitness << endl;
    }
    cout << "Best solution so far : " << X_bFitness << endl;
  }

  void TestRun() {
    int N = 30; // Number of tests
    vector<double> DataBest;
    vector<int>    DataGen;
    vector<double> Sum(2, 0.0);  // Sum[0] = Sum of DataBest; Sum[1] = Sum of DataGen;
    vector<double> Mean(2, 0.0); // Mean[0] = Mean of DataBest; Mean[1] = Mean of DataGen;
    vector<double> Variance(2, 0.0); // Variance[0] = Variance of DataBest; Variance[1] = Variance of DataGen;
    vector<double> StandardDeviation(2, 0.0); // [0] = StandardDeviation of DataBest; [1] = StandardDeviation of DataGen;
    for(int i = 0; i < N; i++) {
      MainFunction();
      DataBest.push_back(X_bFitness);
      DataGen.push_back(X_bIteration);
    }
    cout << scientific << setprecision(10);
    for(int i = 0; i < DataBest.size(); i++) {
      Sum[0] += DataBest[i];
      Sum[1] += DataGen[i];
    }
    Mean[0] = Sum[0] / N;
    Mean[1] = Sum[1] / N;
    for(int i = 0; i < N; i++) {
      Variance[0] += pow((DataBest[i]- Mean[0]), 2);
      Variance[1] += pow((DataGen[i] - Mean[1]), 2);
    }
    Variance[0]/= (N-1);
    Variance[1]/= (N-1);
    StandardDeviation[0] = sqrt(Variance[0]);
    StandardDeviation[1] = sqrt(Variance[1]);

    cout << "DataBest\t\tDataGen" << endl;
    for(int i = 0; i < N; i++) {
      cout << DataBest[i] << "\t" << DataGen[i] << endl;
    }
    cout << "Mean" << endl;
    cout << Mean[0] << "\t" << Mean[1] << endl;
    cout << "Variance" << endl;
    cout << Variance[0] << "\t" << Variance[1] << endl;
    cout << "StandardDeviation" << endl;
    cout << StandardDeviation[0] << "\t" << StandardDeviation[1] << endl;
  }

  void ToEpin() {
    Initialization();
    ofstream epin(FileName);
    epin << "Dimension : " << Dimension << "\n";
    epin << "Formula : "<< Formula << "\n";
    epin << "Range : " << MinRange << " ~ " << MaxRange << "\n";
    epin << "Position :\n";

    while(CurrentIteration < MaxIterations) {
      // Iteration 0 is Initialization, afterward do main algorithm.
      if(CurrentIteration != 0) {
        AlgorithmMain();
      }
      
      epin << "*" << CurrentIteration+1 << ",";    // Generation
      epin << fixed << setprecision(-1) << "a = " << a << " b = " << b << " ";   // Info
      epin << scientific << setprecision(15);
      epin << X_bFitness << ": ";   // GlobalBestFitness
      for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
        epin << Whale[PopulationIndex].X[0]  << "," << Whale[PopulationIndex].X[1];

        if(Whale[PopulationIndex].Fitness == X_bFitness) {
          epin << ",9,0,2";
        }
        else {
          epin << ",8,0,2";
        }
        if(PopulationIndex < Population - 1) {
          epin << " ";
        }
        else {
          epin << "\n";
        }
      }
      CurrentIteration++;
    }
    PrintAnswer();
  }
};

int main() {
  srand(time(NULL));
  WhaleOptimizationAlgorithm WOA;
  // WOA.ToEpin();
  WOA.TestRun();
  return 0;
}