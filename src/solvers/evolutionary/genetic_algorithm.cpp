#include <iostream>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <fstream>
#include <sstream>
#include <string>
using namespace std;

const int bit = 100;
const int individual = 20;
const int generation = 2000;

int GA[individual][bit];

double weight[bit];
double value[bit];
double CP[bit];
int fitness_weight[individual];
int fitness_value[individual];
double fitness_CP[individual];

int bestIndex[5];
int parent[5][bit];
int child[15][bit];

int findMax(int arr[], int size) { 
  int maxNum = arr[0];
  int maxIndex = 0;
  for(int i = 1; i < size; i++) {
    if(arr[i] > maxNum) {
      maxNum = arr[i];
      maxIndex = i;
    }
  }
  return maxIndex;
}

void Init() {
  for(int i = 0; i < individual; i++) {
    for(int j = 0; j < bit; j++) {
      GA[i][j] = rand()%2;
    }
  }
/* 
  for(int i = 0; i < individual; i++) {
    for(int j = 0; j < bit; j++) {
      cout << GA[i][j] << " ";
    }
    cout << endl;
  }
   */
  //Make an array of weight and value of each bit
  int start_weight = 1;
  for(int i = 0; i < bit; i++) {
    weight[i] = start_weight;
    if((i+1)%10 == 0) {
      start_weight++;
    }
  }
  int start_value = 6;
  for(int i = 0; i < bit; i++) {
    value[i] = start_value;
    if((i+1)%10 == 0) {
      start_value++;
    }
  }
  //Calculate cost performance per bit
  for(int i = 0; i < bit; i++) {
    CP[i] = value[i]/weight[i];
  }
}

int calculate_Fitness_Weight(int GA[]) {
  int fitness = 0;
  for(int i = 0; i < bit; i++) {
    fitness+=GA[i]*weight[i];
  }
  return fitness;
}

int calculate_Fitness_Value(int GA[]) {
  int fitness = 0;
  for(int i = 0; i < bit; i++) {
    fitness+=GA[i]*value[i];
  }    
  if(calculate_Fitness_Weight(GA) > 275) {
      return fitness*-1;
  }
  return fitness;
}

double calculate_Fitness_CP(int GA[]) {
  double fitness = 0;
  for(int i = 0; i < bit; i++) {
    fitness+=GA[i]*CP[i];
  }
  if(calculate_Fitness_Weight(GA) > 275) {
    //return fitness*-1;
  }
  return fitness;
}

void Chicken() {
  for(int i = 0; i < individual; i++) {
    fitness_weight[i] = calculate_Fitness_Weight(GA[i]);
    fitness_value[i] = calculate_Fitness_Value(GA[i]);
    fitness_CP[i] = calculate_Fitness_CP(GA[i]);
    while(fitness_weight[i] > 275) {
      int min_bit_CP_index = -1;
      double min_bit_CP = 6.0;
      // Find the index of a low CP item.
      for(int j = bit - 1; j >= 0; j--) {
        if(GA[i][j] == 1 && CP[j] < min_bit_CP) {
          min_bit_CP = CP[j];  
          min_bit_CP_index = j;
        }
      }
      if(min_bit_CP_index != -1) { 
        GA[i][min_bit_CP_index] = 0; 
        fitness_weight[i] = calculate_Fitness_Weight(GA[i]);
        fitness_value[i] = calculate_Fitness_Value(GA[i]);
        fitness_CP[i] = calculate_Fitness_CP(GA[i]);
      }
    }

    while(fitness_weight[i] < 275) {
      int max_bit_CP_index = -1;
      double max_bit_CP = 0.0;
      for(int j = 0; j < bit; j++) {
        if(GA[i][j] == 0 && CP[j] > max_bit_CP && fitness_weight[i] + weight[i] <= 275) {
          max_bit_CP = CP[j];
          max_bit_CP_index = j;
        }
      }
      if(max_bit_CP_index != -1) {
        GA[i][max_bit_CP_index] = 1;
        fitness_weight[i] = calculate_Fitness_Weight(GA[i]);
        fitness_value[i] = calculate_Fitness_Value(GA[i]);
        fitness_CP[i] = calculate_Fitness_CP(GA[i]);
      }
      else {
        break;
      }
    }
  }
}


void Selection() {
  for (int i = 0; i < 5; i++) {
    int maxCP_index = -1;
    double maxCP = -1;
    for (int j = 0; j < individual; j++) {
      if(fitness_weight[j] == 275 && fitness_value[j] == 620) {
        for(int x = 0; x < 5; x++) {
          bestIndex[x] = j;
        }
        break;
      }
      else /*if(fitness_weight[j] > 275)*/{
        if (fitness_CP[j] > maxCP) {
        bool alreadySelected = false;
        bool sameValue = false;

        for (int k = 0; k < i; k++) {
          if (bestIndex[k] == j) {
            alreadySelected = true;
            break;
          }
          if (bestIndex[k] == fitness_CP[j]) {
            sameValue = true;
            break;
          }
        }

        if (!alreadySelected && !sameValue) {
          maxCP = fitness_CP[j];
          maxCP_index = j;
        }
        }
      }
      bestIndex[i] = maxCP_index;       
    }
  }
}

void Crossover() {
  for(int i = 0; i < 5; i++) {
    for(int j = 0; j < bit; j++) {
      parent[i][j] = GA[bestIndex[i]][j];
    }
  }
  for(int i = 0; i < 15; i++) {
    int parent1 = rand()%5;
    int parent2 = parent1;
    while(parent2 == parent1) {
      parent2 = rand()%5;
    }
    //cout << parent1 << " and " << parent2 << ": \n";
    //Using one point crossover in the middle
    for(int j = 0; j < bit; j++) {
      if(j%2 == 0) {
        child[i][j] = parent[parent1][j];
      }
      else {
        child[i][j] = parent[parent2][j];
      }
    }
    for(int k = 0; k < bit; k++) {
      //cout << child[i][k] << " ";
    }
    //cout << endl;
  }
}

void Mutation() {
  double mutation_rate = 0.05;
  double r = static_cast<double>(rand())/RAND_MAX;
  if(r < mutation_rate) {
    //cout << "Mutation rate: " << r << endl;
    for(int i = 0; i < 15; i++) {
      int m_bit = rand()%bit;
      //cout << m_bit << " ";
      if (child[i][m_bit] == 0) {
        child[i][m_bit] = 1;
      }
      else {
        child[i][m_bit] = 0;
      }
    }//cout << endl;
  }
  else {
    //cout << "NO Mutation" << endl;
  }

  for(int i = 0; i < 5; i++) {
    for(int j = 0; j < bit; j++) {
      GA[i][j] = parent[i][j];
    }
  }
  for(int i = 5; i < individual; i++) {
    for(int j = 0; j < bit; j++) {
      GA[i][j] = child[i - 5][j];
    }
  }
}

void functionCall() {
  //srand(time(nullptr));
  Init();
  int N = generation;
  while(N--) {
    cout << "\nGeneration " << generation - N << endl;
    cout << "Weight\tValue\tCP" << endl;
    for(int i = 0 ;i < individual; i++) {
      fitness_weight[i] = calculate_Fitness_Weight(GA[i]);
      fitness_value[i] = calculate_Fitness_Value(GA[i]);
      fitness_CP[i] = calculate_Fitness_CP(GA[i]);
      cout << fitness_weight[i] << "\t" << fitness_value[i] << "\t" << fitness_CP[i] << endl;
    }
    Chicken();
    cout << "After chicken\n";
    for(int i = 0 ;i < individual; i++) {
      cout << fitness_weight[i] << "\t" << fitness_value[i] << "\t" << fitness_CP[i] << endl;
    }

    for(int i = 0; i < individual; i++) {
    for(int j = 0; j < bit; j++) {
      cout << GA[i][j] << " ";
    }
    cout << endl;
    }

    Selection();
      cout << "Selection :" << endl;
      for(int i = 0; i < 5; i++) {
        cout << bestIndex[i] << " ";
      }
      puts("\n");
    cout << "Crossover : " << endl;
    Crossover();

    Mutation();
      for(int i = 0; i < 15; i++) {
        printf("%d\t%d\t%f\n",calculate_Fitness_Weight(child[i]), calculate_Fitness_Value(child[i]), calculate_Fitness_CP(child[i]));
      }
      
      for(int i = 0; i < individual; i++) {
      for(int j = 0; j < bit; j++) {
        cout << GA[i][j] << " ";
      }
      cout << endl;
      }
  }
}

void to_epin() {
  //srand(time(nullptr));
  int N = generation;
  ofstream epin("GA_Knapsack_Chicken_Last.epin");

  Init();
  epin << "Particle :\n";
  while(N--) {
    epin << "*" << generation - N << " ";
    for(int j = 0 ;j < individual; j++) {
      fitness_weight[j] = calculate_Fitness_Weight(GA[j]);
      fitness_value[j] = calculate_Fitness_Value(GA[j]);
      fitness_CP[j] = calculate_Fitness_CP(GA[j]);
    }
    Chicken();
    Selection();
    Crossover();
    Mutation();
    int optimal = fitness_value[findMax(fitness_value, individual)];
    epin << optimal << ": ";
    for(int k = 0; k < individual; k++) {
      epin << fitness_value[k] << " Bag" << k+1 << " ";
      //printf("%d Bag%d ", score[k], k+1);

      stringstream bitData;
      for(int l = 0; l < bit; l++) {
        bitData << GA[k][l] << ",0.5," << "bit" << l+1;
        //printf("%d,%.1f,%s%d",GA[k][l], 0.5, "bit", l+1);
        if(l < bit - 1) {
          bitData << " ";
        }
        else {
          bitData << "/";
        }
      }
      epin << bitData.str();
      if(k==individual-1) {
        epin << "\n";
      }
    }
  }
  epin.close();
} 

int main() {
  srand(114);
  to_epin();
  //functionCall();
  return 0;
}