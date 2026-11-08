#include <iostream>
#include <cmath>
#include <iomanip>
#include <fstream>
#include <string>
#include <vector>
#include <ctime>
using namespace std;
// ----------------
#define WINDOWS_RAND_MAX 32767.0f
static int state;
void WINDOWS_srand(int seed) {
  state = seed;
}
int WINDOWS_rand() {
  state = (state * 214013 + 2531011) & 0xFFFFFFFF;
  return (state >> 16)&0x7FFF;
}
// ----------------
#define FileName "DE_Rastrigin.epin"
#define SphereFormula "Sum(Xi^2)"
#define RastriginFormula "10*2+sum(Xi^2-10*cos(2*Pi*Xi))"
#define Formula SphereFormula // <--- change formula here.
#define InitMethod 1         // <--- change initialization method here.

#define MaxGeneration 1000
#define Population 10
#define Dimension 2
#define RangeSphere 100
#define RangeRastrigin 1.5
struct Parameters {
  double Fitness;
  double Position[Dimension];
  double Trial[Dimension];
  double TrialFitness;
  double Generation; // for GlobalBest, LocalBest, IndividualBest use only
};
Parameters Individual[Population];
Parameters GlobalBest;
Parameters LocalBest;
Parameters IndividualBest;
double MaxRange;
double MinRange;
int CurrentGeneration;
double Cr;  // Crossover probability
double F; // Scaling factor

void PrintPopulation() {
  cout << "CurrentGeneration : " << CurrentGeneration << endl;
  cout << "x\t\ty\t\tf(x)" << endl;  
  cout << scientific << setprecision(5);
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    cout << Individual[PopulationIndex].Position[0] << "\t" << Individual[PopulationIndex].Position[1] << "\t";
    cout << Individual[PopulationIndex].Fitness << endl;
  }
}

double SphereFunction(double x, double y) {
  double f_x = pow(x, 2) + pow(y, 2);
  return f_x;
}

double RastriginFunction(double x, double y) {
  double f_x = 20 + pow(x, 2) - 10 * cos(2*M_PI*x) + pow(y, 2) - 10 * cos(2*M_PI*y);
  return f_x;
}

void CalculateFitness() {
  if(Formula == string(SphereFormula)){
    for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
      Individual[PopulationIndex].Fitness = SphereFunction(Individual[PopulationIndex].Position[0], Individual[PopulationIndex].Position[1]);
    }
  }
  else if(Formula == string(RastriginFormula)) {
    for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
      Individual[PopulationIndex].Fitness = RastriginFunction(Individual[PopulationIndex].Position[0], Individual[PopulationIndex].Position[1]);
    }
  }
}

void GetGlobalBest();

void Initialization() {
  CurrentGeneration = 0;
  Cr = 0.8;
  F = 0.5;
  GlobalBest.Fitness = INT_MAX;
  if(Formula == string(SphereFormula)) {
    MaxRange = RangeSphere;
    MinRange = -RangeSphere;
  }
  else if(Formula == string(RastriginFormula)) {
    MaxRange = RangeRastrigin;
    MinRange = -RangeRastrigin;
  }

  // Generate random position inside search space for all of the individuals

  // Method 1
  if(InitMethod == 1) {
    for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
      for(int Dim = 0; Dim < Dimension; Dim++) {
        Individual[PopulationIndex].Position[Dim] = MinRange + (static_cast<double>(WINDOWS_rand())/WINDOWS_RAND_MAX) * (MaxRange - MinRange);
      }
    }  
  }
 
  // Method 2
  else if(InitMethod == 2){
    for(int Dim = 0; Dim < Dimension; Dim++) {
      for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
        Individual[PopulationIndex].Position[Dim] = MinRange + (static_cast<double>(WINDOWS_rand())/WINDOWS_RAND_MAX) * (MaxRange - MinRange);
      }
    }
  }
  CalculateFitness();
  GetGlobalBest();
}

void Mutation() {
  int a, b, c;
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    do {
      a = WINDOWS_rand() % Population;
    } while(a == PopulationIndex);
    do {
      b = WINDOWS_rand() % Population;
    } while(b == PopulationIndex || b == a);
    do {
      c = WINDOWS_rand() % Population;
    } while(c == PopulationIndex || c == b || c == a);
    // Generate a new position corresponding to the position of 3 random individuals.
    for(int Dim = 0; Dim < Dimension; Dim++) {
      Individual[PopulationIndex].Trial[Dim] = Individual[a].Position[Dim] + F * (Individual[b].Position[Dim] - Individual[c].Position[Dim]);
    }
/* 
    for(int Dim = 0; Dim < Dimension; Dim++) {
      Individual[PopulationIndex].Trial[Dim] = GlobalBest.Position[Dim] + F * (Individual[a].Position[Dim] - Individual[b].Position[Dim]);
    } */
  }
}

void Crossover() {
  double r;  // random number
  int q;
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    q = WINDOWS_rand()%Dimension;
    for(int Dim = 0; Dim < Dimension; Dim++) {
      r = static_cast<double>(WINDOWS_rand())/static_cast<double>(WINDOWS_RAND_MAX);
      if(r <= Cr || q == Dim) {
        continue;
      }
      else {
        Individual[PopulationIndex].Trial[Dim] = Individual[PopulationIndex].Position[Dim];
      }
    }
  }
}

void Selection() {
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    // Calculate trial fitness(after mutation and crossover) using trial position obtained in crossover phase.
    if(Formula == string(SphereFormula)) {
      Individual[PopulationIndex].TrialFitness = SphereFunction(Individual[PopulationIndex].Trial[0], Individual[PopulationIndex].Trial[1]);
    }
    else if(Formula == string(RastriginFormula)) {
      Individual[PopulationIndex].TrialFitness = RastriginFunction(Individual[PopulationIndex].Trial[0], Individual[PopulationIndex].Trial[1]);
    }
    // Do selection using greedy method.
    if(Individual[PopulationIndex].TrialFitness < Individual[PopulationIndex].Fitness) {
      for(int Dim = 0; Dim < Dimension; Dim++) {
        Individual[PopulationIndex].Position[Dim] = Individual[PopulationIndex].Trial[Dim];
      }
      // Adjust out of bound Individual(s)
      for(int Dim = 0; Dim < Dimension; Dim++) {
        if(Individual[PopulationIndex].Position[Dim] > MaxRange) {
          Individual[PopulationIndex].Position[Dim] = MaxRange;
        }
        if(Individual[PopulationIndex].Position[Dim] < MinRange) {
          Individual[PopulationIndex].Position[Dim] = MinRange;
        }
      }
    }
  }

  // Recalculate each individual's fitness after adjustment
  CalculateFitness();
}

void GetGlobalBest() {
  double CurrentGenerationBestFitness = Individual[0].Fitness;
  int CurrentGenerationBestIndividual = 0;
  // From this generation find current best individual and it's fitness value.
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    if(Individual[PopulationIndex].Fitness < CurrentGenerationBestFitness) {
      CurrentGenerationBestFitness = Individual[PopulationIndex].Fitness;
      CurrentGenerationBestIndividual = PopulationIndex;
    }
  }
  // Set current best individual to be LocalBest.
  for(int Dim = 0; Dim < Dimension; Dim++) {
    LocalBest.Position[Dim] = Individual[CurrentGenerationBestIndividual].Position[Dim];
  }
  LocalBest.Fitness = CurrentGenerationBestFitness;

  // Compare current generation best individual's fitness to global best individual's fitness
  if(CurrentGenerationBestFitness < GlobalBest.Fitness) {
    // Set new GlobalBest if the condition applies.
    GlobalBest.Fitness = CurrentGenerationBestFitness;
    for(int Dim = 0; Dim < Dimension; Dim++) {
       GlobalBest.Position[Dim] = Individual[CurrentGenerationBestIndividual].Position[Dim];
    }
    GlobalBest.Generation = CurrentGeneration;
  }
}

void DifferentialEvolution() {
  Mutation();
  Crossover();
  Selection();
  GetGlobalBest();
}

void DE_Main() {
  while(CurrentGeneration < MaxGeneration) {
    if(CurrentGeneration != 0) {
      DifferentialEvolution();
    }
    CurrentGeneration++;
  }
}

void ToEpin() {
  ofstream epin(FileName);
  epin << "Dimension : " << Dimension << "\n";
  epin << "Formula : "<< Formula << "\n";  // Sphere or Rastrigin
  epin << "Range : " << MinRange << " ~ " << MaxRange << "\n";
  epin << "Position :\n";
  epin << setprecision(20);
  while(CurrentGeneration < MaxGeneration) {
    epin << "*" << CurrentGeneration+1 << ",";    // Generation
    epin << setprecision(-1) << "Cr = " << Cr << " ";   // Info
    // Iteration 0 is Initialization, afterward do main algorithm.
    if(CurrentGeneration != 0) {
      DifferentialEvolution();
    }
    epin << GlobalBest.Fitness << ": ";   // GlobalBestFitness
    for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
      epin << Individual[PopulationIndex].Position[0]  << "," << Individual[PopulationIndex].Position[1];

      if(Individual[PopulationIndex].Fitness == GlobalBest.Fitness) {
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
    CurrentGeneration++;
  }
}

void PrintFinalSolution() {
  cout << "Initialization Method : " << InitMethod << endl;
  cout << "CurrentGeneration     : " << CurrentGeneration << endl;
  cout << fixed << setprecision(1) << "Cr : " << Cr << ", F : " << F << endl;
  cout << "x\t\ty\t\tf(x)" << endl;  
  cout << scientific << setprecision(5);
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    cout << Individual[PopulationIndex].Position[0] << "\t" << Individual[PopulationIndex].Position[1] << "\t";
    cout << Individual[PopulationIndex].Fitness << endl;
  }
  cout << "- - - - - - -" << endl;
  cout << "Best Solution : " << GlobalBest.Fitness << endl;
  cout << "Best Position : " << GlobalBest.Position[0] << "\t, " << GlobalBest.Position[1] << endl;
  cout << "At Generation : " << int(GlobalBest.Generation) << endl;
}

void TestRun() {
  int N = 30; // Number of tests
  vector<double> DataBest;
  vector<int> DataGen;
  vector<double> Sum(2, 0.0); // Sum[0] = Sum of DataBest; Sum[1] = Sum of DataGen;
  vector<double> Mean(2, 0.0); // Mean[0] = Mean of DataBest; Mean[1] = Mean of DataGen;
  vector<double> Variance(2, 0.0); // Variance[0] = Variance of DataBest; Variance[1] = Variance of DataGen;
  vector<double> StandardDeviation(2, 0.0); // [0] = StandardDeviation of DataBest; [1] = StandardDeviation of DataGen;
  for(int i = 0; i < N; i++) {
    Initialization();
    DE_Main();
    // PrintFinalSolution();
    DataBest.push_back(GlobalBest.Fitness);
    DataGen.push_back(GlobalBest.Generation);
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


void printCSV() {
  ofstream csv("position.csv");
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    csv << Individual[PopulationIndex].Position[0] << "," << Individual[PopulationIndex].Position[1] ;
    csv << endl;
  }
  while(CurrentGeneration < MaxGeneration) {
    if(CurrentGeneration != 0) {
      DifferentialEvolution();
      for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
        csv << Individual[PopulationIndex].Position[0] << "," << Individual[PopulationIndex].Position[1] ;
        csv << endl;
      }
    }
    CurrentGeneration++;
  }
}


int main() {
/* 
  WINDOWS_srand(time(NULL));
  TestRun(); 
 */
/* 
for(int experiment = 0; experiment < 10; experiment++) {
  WINDOWS_srand(114);
  Initialization();
  DE_Main();
  PrintFinalSolution();

  Cr += 0.1;
}
 */

  WINDOWS_srand(114);
  Initialization();
  PrintPopulation();
  // DE_Main();
  // ToEpin();
  printCSV();
  PrintFinalSolution();
  
  return 0;
}