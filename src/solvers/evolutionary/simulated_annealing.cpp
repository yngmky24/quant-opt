#include <iostream>
#include <iomanip>
#include <cmath>
#include <fstream>
#include <string>

using namespace std;

#define WINDOWS_RAND_MAX 32767.0f
static int state;
void WINDOWS_srand(int seed) {
  state = seed;
}

int WINDOWS_rand() {
  state = (state * 214013 + 2531011) & 0xFFFFFFFF;
  return (state >> 16)&0x7FFF;
}
// -------------------------------------------------- //

#define Dimension 2
#define Population 10
#define MaxIterations 1000
#define InitialTemperature 1000
double T;
double q;
double delta_F;
double AcceptanceProbability;
double Step;
int CurrentIteration;
int MaxRange;
int MinRange;

double GlobalBestFitness;
double GlobalBestPosition;
int GlobalBestGeneration;
int GlobalBestIndividual;
 
struct IndividualParam {
  double Position;
  double NextPosition;
  double Fitness;
  bool Direction;
};
IndividualParam Individual[Population];

void PrintPopulation() {
  cout << "Current Iteration : " << CurrentIteration << endl;
  for(int i = 0; i < Population; i++) {
    cout << setprecision(10);
    cout << Individual[i].Position << ", " << Individual[i].NextPosition << ", " << Individual[i].Fitness << endl;
  }
  cout << endl;
}

double RastriginFunction(double x) {
  // f(x) = 10+x^2 - 10cos(2 pi x)
  double f_x = 10 + pow(x, 2) - 10 * cos(2*M_PI*x);
  return f_x;
}

void Initialization() {
  T = InitialTemperature;
  q = 0.98;
  delta_F = 0;
  AcceptanceProbability = 0;
  Step = 0.1;
  CurrentIteration = 0;
  MaxRange = 5;
  MinRange = -5;

  GlobalBestFitness = INT_MAX;
  GlobalBestPosition = -1;
  GlobalBestGeneration = 0;
  GlobalBestIndividual = -1;

  int PopulationIndex = 0;
  bool SetPosition = 1;
  while(PopulationIndex < Population) {
    if(SetPosition == 1) {
      Individual[PopulationIndex].Position = (MaxRange+abs(MinRange)) * (static_cast<double>(WINDOWS_rand())/WINDOWS_RAND_MAX) - MaxRange;
      Individual[PopulationIndex].Fitness = RastriginFunction(Individual[PopulationIndex].Position);
      if(PopulationIndex == Population - 1) {
        PopulationIndex = 0;
        SetPosition = 0;
      }
    }
/*     else {
      int Right_Probability = rand()%2;
      if(Right_Probability == 1) { // Direction : Right
        Individual[PopulationIndex].Direction = 1;
      }
      else if(Right_Probability == 0) { // Direction : Left
        Individual[PopulationIndex].Direction = 0;
      }
    } */
    PopulationIndex++;
  }

  // Set Initial GlobalBest
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    if(Individual[PopulationIndex].Fitness < GlobalBestFitness) {
      GlobalBestFitness = Individual[PopulationIndex].Fitness;
      GlobalBestPosition = Individual[PopulationIndex].Position;
      GlobalBestIndividual = PopulationIndex;
    }
  }
}

void IndividualMovement() {
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {

    int Right_Probability = WINDOWS_rand()%2;
    if(Right_Probability == 1) { // Direction : Right
      Individual[PopulationIndex].Direction = 1;
    }
    else if(Right_Probability == 0) { // Direction : Left
      Individual[PopulationIndex].Direction = 0;
    }

    if(Individual[PopulationIndex].Direction == 0) {
      Individual[PopulationIndex].NextPosition = Individual[PopulationIndex].Position - Step;
      if(Individual[PopulationIndex].NextPosition < MinRange) {
        Individual[PopulationIndex].NextPosition = MinRange;
      }
    }
    else if(Individual[PopulationIndex].Direction == 1) {
      Individual[PopulationIndex].NextPosition = Individual[PopulationIndex].Position + Step;
      if(Individual[PopulationIndex].NextPosition > MaxRange) {
        Individual[PopulationIndex].NextPosition = MaxRange;
      }
    }
  }
}

bool AcceptSolution() {
  double Probability = static_cast<double>(WINDOWS_rand())/WINDOWS_RAND_MAX;
  AcceptanceProbability = exp(-delta_F / T);
  if(Probability < AcceptanceProbability) {
    return true;
  }
  return false;
}

void UpdateTemperature() {
  T *= q;
}

void GetGlobalBest() {
  double CurrentGenerationBestFitness = Individual[0].Fitness;
  int CurrentGenerationBestIndividual = 0;
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    if(Individual[PopulationIndex].Fitness < CurrentGenerationBestFitness) {
      CurrentGenerationBestFitness = Individual[PopulationIndex].Fitness;
      CurrentGenerationBestIndividual = PopulationIndex;
    }
  }

  if(CurrentGenerationBestFitness < GlobalBestFitness) {
    GlobalBestFitness = CurrentGenerationBestFitness;
    GlobalBestPosition = Individual[CurrentGenerationBestIndividual].Position;
    GlobalBestIndividual = CurrentGenerationBestIndividual;
    GlobalBestGeneration = CurrentIteration;
  }
}

void SimulatedAnnealing() {
  IndividualMovement();
  double NextFitness;
  double CurrentFitness;
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    CurrentFitness = Individual[PopulationIndex].Fitness; 
    NextFitness = RastriginFunction(Individual[PopulationIndex].NextPosition);
    delta_F = NextFitness - CurrentFitness;
    if(NextFitness > CurrentFitness) { // Next Fitness is worst than the Current Fitness.
      if(AcceptSolution() == true) {
        Individual[PopulationIndex].Position = Individual[PopulationIndex].NextPosition;
        Individual[PopulationIndex].Fitness = NextFitness;
      }
    }
    else if(NextFitness <= CurrentFitness) {
      Individual[PopulationIndex].Position = Individual[PopulationIndex].NextPosition;
      Individual[PopulationIndex].Fitness = NextFitness;
    }
  }
  UpdateTemperature();
  GetGlobalBest();
}

void SimulatedAnnealing_Main() {
  while(CurrentIteration < MaxIterations) {
    if(CurrentIteration != 0) {
      SimulatedAnnealing();
    }
    CurrentIteration++;
    // PrintPopulation();
  }  
}

void ToEpin(string FileName) {
  ofstream epin(FileName);
  epin << "Dimension : " << Dimension << "\n";
  epin << "Formula : 10*2+sum(Xi^2-10*cos(2*Pi*Xi))\n";
  epin << "Range : " << MinRange << " ~ " << MaxRange << "\n";
  epin << "Position :\n";
  epin << scientific << setprecision(5);
  while(CurrentIteration < MaxIterations) {
    epin << "*" << CurrentIteration+1 << ",";    // Generation
    epin << setprecision(-1) << "T0 = " << InitialTemperature << ", q = " << q << ", T = " << T << " ";   // Info
    // Iteration 0 is Initialization, afterward do SimulatedAnnealing.
    if(CurrentIteration != 0) {
      SimulatedAnnealing();
    }
    epin << GlobalBestFitness << ": ";   // GlobalBestFitness
    for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
      epin << Individual[PopulationIndex].Position  << ",0";

      if(Individual[PopulationIndex].Fitness == GlobalBestFitness) {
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
}

void PrintFinalSolution() {
  cout << "CurrentIteration : " << CurrentIteration << endl;
  cout << "T0 : " << InitialTemperature << endl;
  cout << "q : " << q << endl;
  cout << "Step : " << Step << endl;
  cout << "x\tf(x)" << endl;  
  cout << scientific << setprecision(15);
  for(int PopulationIndex = 0; PopulationIndex < Population; PopulationIndex++) {
    cout << Individual[PopulationIndex].Position << "\t" << Individual[PopulationIndex].Fitness << endl;
  }
  cout << "- - - - - - -" << endl;
  cout << "Current Temperature : " << T << endl;
  cout << scientific << setprecision(15);
  cout << "Best Solution : " << GlobalBestFitness << endl;
  cout << "Best Position : " << GlobalBestPosition << endl;
  cout << "Best Individual : " << setprecision(0) << GlobalBestIndividual << endl;
  cout << "At Iteration : " << GlobalBestGeneration << endl;
}

int main() {
  WINDOWS_srand(114);
  Initialization();
  //ToEpin("SA_Rastrigin2D.epin");
  SimulatedAnnealing_Main();
  PrintFinalSolution();
  return 0;
}