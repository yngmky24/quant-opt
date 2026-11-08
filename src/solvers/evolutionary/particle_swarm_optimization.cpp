#include <iostream>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <fstream>
#include <string>

using namespace std;

#define WINDOWS_RAND_MAX 32767.0f
static int state;
void srand(int seed) {
  state = seed;
}

int rand() {
  state = (state * 214013 + 2531011) & 0xFFFFFFFF;
  return (state >> 16)&0x7FFF;
}

const int Dimension         = 2;
const int NumberOfParticle  = 30;
const int Generation        = 2000;
int       CurrentGeneration = 0;
double    MaxRange          = 100;
double    MinRange          = -100;

double W  = 0;  // Inertia weight
double C1 = 0;    // Cognitive factor
double C2 = 2.1;      // Social factor
double Phi1 = 0;    // Random value for Pb
double Phi2 = 0;    // Random value for Gb

int FirstZeroIndex = -1;
int FirstConvergenceIndex = -1;

struct LocationCoordinate {
  double x;  // Coordinate of x-axis
  double y;  // Coordinate of y-axis
};

struct ParticleBestAndGlobalBestParameter {
  LocationCoordinate Coordinate;
  double Fitness;
  int IndividualIndex;
  int Generation;
};

LocationCoordinate Particle[NumberOfParticle];
double Fitness[NumberOfParticle];

ParticleBestAndGlobalBestParameter ParticleBestArray[NumberOfParticle];
ParticleBestAndGlobalBestParameter GlobalBest;
ParticleBestAndGlobalBestParameter LocalBest;

LocationCoordinate V[NumberOfParticle];
LocationCoordinate X[NumberOfParticle];


void Init() {
  // Randomly put all individuals in starting position (x,y)
  for(int IParticle = 0; IParticle < NumberOfParticle; IParticle++) {
    Particle[IParticle].x = 200 * (static_cast<double>(rand())/WINDOWS_RAND_MAX) - 100;
    Particle[IParticle].y = 200 * (static_cast<double>(rand())/WINDOWS_RAND_MAX) - 100;

    X[IParticle].x = Particle[IParticle].x;
    X[IParticle].y = Particle[IParticle].y;
    
    // Set V to (0,0)
    V[IParticle].x = 0;
    V[IParticle].y = 0;
  }
}

void CalculateFitness() {
  for(int IParticle = 0; IParticle < NumberOfParticle; IParticle++) {
    Fitness[IParticle] = fabs(Particle[IParticle].x) + fabs(Particle[IParticle].y);
  }
}

void UpdateGlobalBestAndParticleBest() {
  // If current generation is 0 then set all ParticleBest coordinate to it's initial position X(t) 
  if(CurrentGeneration == 0) {
   for(int IParticle = 0; IParticle < NumberOfParticle; IParticle++) {
    ParticleBestArray[IParticle].Coordinate.x = Particle[IParticle].x;
    ParticleBestArray[IParticle].Coordinate.y = Particle[IParticle].y;
    ParticleBestArray[IParticle].Fitness = Fitness[IParticle];
   }
  }
  else {
    for(int IParticle = 0; IParticle < NumberOfParticle; IParticle++) {
      // Update the Pbest by comparing it's fitness value with last generation's fitness value.
      if(Fitness[IParticle] < ParticleBestArray[IParticle].Fitness) {
        // If statement is true then update the coordinate and fitness value.
        ParticleBestArray[IParticle].Coordinate.x = Particle[IParticle].x;
        ParticleBestArray[IParticle].Coordinate.y = Particle[IParticle].y;
        ParticleBestArray[IParticle].Fitness = Fitness[IParticle];
      }
    }
  }

  // Temporary variable for finding LocalBest and GlobalBest
  double CurrentBestFitness;
  int CurrentBestIndex;
  bool GetNewGlobalBest;

  // Find LocalBest in current generation, will be used to update the GlobalBest.
  CurrentBestFitness = Fitness[0];
  CurrentBestIndex = 0;
  for(int IParticle = 1; IParticle < NumberOfParticle; IParticle++) {
    if(Fitness[IParticle] < CurrentBestFitness) {
      CurrentBestFitness = Fitness[IParticle];
      CurrentBestIndex = IParticle;
    }
  }
  LocalBest.Coordinate.x = Particle[CurrentBestIndex].x;
  LocalBest.Coordinate.y = Particle[CurrentBestIndex].y;
  LocalBest.Fitness = CurrentBestFitness;
  LocalBest.Generation = CurrentGeneration;
  LocalBest.IndividualIndex = CurrentBestIndex;


  // From current generation search for GlobalBest if exists.
  if(CurrentGeneration == 0) {
    GlobalBest = LocalBest;
    GetNewGlobalBest = true;
  }
  else {
    if(LocalBest.Fitness < GlobalBest.Fitness) {
      GlobalBest = LocalBest;
      GetNewGlobalBest = true;
    }
  }
}

void UpdateVelocityAndLocation() {
  for(int IParticle = 0; IParticle < NumberOfParticle; IParticle++) {
    Phi1 = static_cast<double>(rand()) / WINDOWS_RAND_MAX;
    Phi2 = static_cast<double>(rand()) / WINDOWS_RAND_MAX;
/* 
    cout << setprecision(3) << fixed;
    cout << IParticle << "\t";
    cout << Phi1 << " , " << Phi2 << "  V : ";
    cout << "[" << V[IParticle].x << ", " << V[IParticle].y << "] \tX : ";
    cout << "\t[" << X[IParticle].x << ", " << X[IParticle].y << "] \tV(t+1) : ";
  */   
    V[IParticle].x = 
      (W * V[IParticle].x) 
    + (C1 * Phi1 * (ParticleBestArray[IParticle].Coordinate.x - Particle[IParticle].x) )
    + (C2 * Phi2 * (GlobalBest.Coordinate.x - Particle[IParticle].x));
    V[IParticle].y = 
      (W * V[IParticle].y) 
    + (C1 * Phi1 * (ParticleBestArray[IParticle].Coordinate.y - Particle[IParticle].y) )
    + (C2 * Phi2 * (GlobalBest.Coordinate.y - Particle[IParticle].y));

    //  To control the range of V(t+1)
    /*
    if(V[IParticle].x > MaxRange) V[IParticle].x = 100;
    if(V[IParticle].x < MinRange) V[IParticle].x = -100;
    if(V[IParticle].y > MaxRange) V[IParticle].y = 100;
    if(V[IParticle].y < MinRange) V[IParticle].y = -100;
    */
    
    X[IParticle].x = Particle[IParticle].x + V[IParticle].x;
    X[IParticle].y = Particle[IParticle].y + V[IParticle].y;

    // To control the range of X(t+1)
    if(X[IParticle].x > MaxRange) X[IParticle].x = 100;
    if(X[IParticle].x < MinRange) X[IParticle].x = -100;
    if(X[IParticle].y > MaxRange) X[IParticle].y = 100;
    if(X[IParticle].y < MinRange) X[IParticle].y = -100;

    Particle[IParticle].x = X[IParticle].x;
    Particle[IParticle].y = X[IParticle].y;

    //  cout << "[" << V[IParticle].x << ", " << V[IParticle].y << "]"<< endl; 
  } 
}

bool IsConverged() {
  for(int i = 0; i < NumberOfParticle; i++) {
    if(Fitness[i] != GlobalBest.Fitness) {
      return false;
    }
  }
  return true;
}

void PSO_WithOutput() {
  //cout << scientific;
  Init();
  CalculateFitness();
  while(CurrentGeneration < Generation) {
    CalculateFitness();
    cout << "Current generation : " << CurrentGeneration+1 << endl;
    for(int i = 0; i < NumberOfParticle; i++) {
      cout << "Particle " << i << ": ";
      cout << "[" << Particle[i].x << "," << Particle[i].y << "]\t| ";
      cout << Fitness[i] << endl;
    }
    UpdateGlobalBestAndParticleBest();
    
    cout  << "Lbest :" << LocalBest.Fitness << " | Gbest: " << GlobalBest.Fitness << endl;
    cout  << "Lbest : [" << LocalBest.Coordinate.x << "," << LocalBest.Coordinate.y << "]\n";
    cout  << "Gbest : [" << GlobalBest.Coordinate.x << "," << GlobalBest.Coordinate.y << "]\n";
    
    UpdateVelocityAndLocation();
    CalculateFitness();
    CurrentGeneration++;
    if(CurrentGeneration == Generation) {
      break;
    }
  }
}

void PSO() {
  Init();
  CalculateFitness();
  while(CurrentGeneration < Generation) {
    CalculateFitness();
    UpdateGlobalBestAndParticleBest();
    CalculateFitness();
    UpdateVelocityAndLocation();
    if(IsConverged() && FirstConvergenceIndex == -1) {
      FirstConvergenceIndex = CurrentGeneration;
    }
    CurrentGeneration++;
  }
}

void PrintEndResult(string OutputTo) {
  if(OutputTo == "Terminal") {
    cout << scientific << setprecision(15);
    cout << "W : " << W << " | C1 : " << C1 << " | C2 : " << C2 << endl;
    cout << "TotalGeneration \t: " << Generation << endl;
    cout << "CurrentGeneration \t: ";
    (CurrentGeneration<Generation)?cout << CurrentGeneration+1 << endl:cout << CurrentGeneration << endl;
    cout << "FirstZeroIndex \t\t: " << GlobalBest.Generation << endl;
    cout << "FirstConvergenceIndex \t: " << FirstConvergenceIndex << endl;
    cout << "GlobalBest \t\t: " << GlobalBest.Fitness << endl;
    cout << "IsConverged() \t\t: " << IsConverged() << endl;
    cout << "- - - - - - - - - - - - - - - - - - - - - - - - -" << endl;
   /*  for(int i = 0; i < NumberOfParticle; i++) {
      cout << "[" << Particle[i].x << "," << Particle[i].y << "]\t|";
      cout << Fitness[i] << endl;
    } */
  }
  else if(OutputTo == "TXT") {
    ofstream TXT("PSO.txt");
     TXT << scientific;
    TXT << "W : " << W << " | C1 : " << C1 << " | C2 : " << C2 << endl;
    TXT << "TotalGeneration \t: " << Generation << endl;
    TXT << "CurrentGeneration \t: ";
    (CurrentGeneration<Generation)?TXT << CurrentGeneration+1 << endl:TXT << CurrentGeneration << endl;
    TXT << "FirstZeroIndex \t\t: " << GlobalBest.Generation << endl;
    TXT << "FirstConvergenceIndex \t: " << FirstConvergenceIndex << endl;
    TXT << "GlobalBest \t\t: " << GlobalBest.Fitness << endl;
    TXT << "IsConverged() \t\t: " << IsConverged() << endl;
    TXT << "- - - - - - - - - - - - - - - - - - - - - - - - -" << endl;
    for(int i = 0; i < NumberOfParticle; i++) {
      TXT << "[" << Particle[i].x << "," << Particle[i].y << "]\t|";
      TXT << Fitness[i] << endl;
    }
  }
  else {
    cout << "Terminal or TXT" << endl;
  }
}

void PSO_ToEpin(string& FileName) {
  ofstream epin(FileName);
  
  Init();
  CalculateFitness();

  epin << "Dimension : " << Dimension << "\n";
  epin << "Formula : sum(|Xi|)\n";
  epin << "Range : " << MinRange << " ~ " << MaxRange << "\n";
  epin << "Position :\n";
  epin << scientific << setprecision(20);
  while(CurrentGeneration < Generation) {
    CalculateFitness();
    epin << "*" << CurrentGeneration+1 << ",";    // Generation
    epin << setprecision(-1) << "W = " << W << ", C1 = " << C1 << ", C2 = " << C2 << " ";   // Info

    UpdateGlobalBestAndParticleBest();
    CalculateFitness();
    epin << GlobalBest.Fitness << ": ";   // CurrentGeneration Pbest
    for(int i = 0; i < NumberOfParticle; i++) {
      epin << Particle[i].x << "," << Particle[i].y;   // x and y coordinate
      if(Fitness[i] == GlobalBest.Fitness) {
        cout << i << " : ";
        cout << Particle[i].x << "," << Particle[i].y << endl;
        cout << "Fitness Global : " << Fitness[i] << "   " << GlobalBest.Fitness << endl;
        epin << ",9,0,2";
      }
      else {
        epin << ",8,0,2";
      }
      
      if(i < NumberOfParticle - 1) {
        epin << " ";
      }
      else {
        epin << "\n";
      }
    }
    UpdateVelocityAndLocation();
    CurrentGeneration++;
  }
  epin.close();
}

int main() {
  srand(114);
  //scanf("%lf", &W);
  //scanf("%lf %lf %lf", &W, &C1, &C2);
  string FileName = "PSO_ABS_" + to_string(NumberOfParticle) + "Particles_"
                    + "W="   + to_string(W)  + "_"
                    + "C1="  + to_string(C1) + "_"
                    + "C2="  + to_string(C2) + "_" 
                    + to_string(Generation)  + "Gen.epin";


  //PSO_WithOutput();

  //PSO();

  PSO_ToEpin(FileName);

  //PrintEndResult("Terminal");
  return 0;
}
