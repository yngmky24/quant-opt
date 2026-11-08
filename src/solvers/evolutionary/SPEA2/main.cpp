#include <algorithm>
#include <array>
#include <cctype>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "global.hpp"
#include "SPEA2.hpp"
#include "ParetoRecorder.hpp"

using namespace std;
using namespace chrono;

// Input file parameters
const string IN_DJIA    = "DJIA/";
const string IN_TSX     = "TSX/";
const string IN_NIKKEI  = "";
const string OUT_DJIA   = "";
const string OUT_TSX    = "";
const string OUT_NIKKEI = "";
string Directory;
string FileName;
string FileSource;
string OutDirectory;
string OutFileName;

// Output stream
ofstream ParetoStream;

// Input number of combinations
int DesiredMaxPortfolioSize;

// Initialize Begin and End period.
int BeginYYYY = 0;
int BeginQ    = 0;
int BeginMM   = 0;
int EndYYYY   = 0;
int EndQ      = 0;
int EndMM     = 0;

// Input preferences
string SlidingWindow; // H#, H2H, H2M, H2Q, M#, M2M, Q#, Q2M, Q2Q, Y2H, Y2M, Y2Q, Y2Y
char StockMarket;     // U.S.(A), (C)anada, (J)apan

// Execution Time
string ExecutionTime;

// S&P/TSX Composite Index
vector<string> TSX = {
  "RY.TO","TD.TO","CNR.TO","ENB.TO","CP.TO","BN.TO","CNQ.TO","BMO.TO","BNS.TO","TRI.TO",
  "ATD.TO","BCE.TO","NTR.TO","SU.TO","TRP.TO","CM.TO","CVE.TO","WCN.TO","MFC.TO","CSU.TO",
  "IMO.TO","T.TO","ABX.TO","L.TO","FNV.TO","SLF.TO","IFC.TO","RCI-B.TO","NA.TO","AEM.TO"
};

// NIKKEI 225
vector<string> NIKKEI = {
  "7203.T","6758.T","9432.T","8306.T","9984.T","9433.T","9983.T","4568.T","8035.T","4063.T",
  "6501.T","6367.T","8058.T","8316.T","8001.T","4502.T","4519.T","8031.T","6902.T","8766.T",
  "7267.T","2914.T","3382.T","8411.T","6954.T","4503.T","6702.T","5108.T","7733.T","9022.T"
};

// Dow Jones Industrial Average
vector<string> DJIA = {
  "AAPL", "MSFT", "UNH", "JNJ", "V", "WMT", "JPM", "PG", "CVX", "HD",
  "MRK", "KO", "PEP", "CSCO", "DIS", "IBM", "MCD", "AMGN", "CRM", "GS",
  "CAT", "INTC", "AXP", "BA", "MMM", "TRV", "DD", "HON", "NKE", "WBA"
};

// global variable
// double CSVPriceData[MaxPortfolioSize][MaxPeriod];
void ReadCSV(const string& CSV_FILE, const string& TICKER, double Destination[]) {
  ifstream file(CSV_FILE);
  if(!file.is_open()) {
    cerr << "Error opening file : " << CSV_FILE << endl;
    return;
  }
  string line;
  int ColumnIndex = -1;
  int ArrayIndex = 0;

  // Search for stock's ticker in the file

  if(getline(file, line)) {
    stringstream header_ss(line);
    string header;
    int CurrentIndex = 0;
    while(getline(header_ss, header, ',')) {
      if(header == TICKER) {
        ColumnIndex = CurrentIndex;
        break;
      }
      CurrentIndex++;
    }
  }

  // If not found then close the file

  if(ColumnIndex == -1) {
    cerr << "TICKER : " << TICKER << " not found." << endl;
    file.close();
    return;
  }

  // If found then proceed to read the data

  while(getline(file, line)) {
    vector<double> data;
    stringstream ss(line);
    string item;
    int CurrentIndex = 0;
    while(getline(ss, item, ',')) {
      if(CurrentIndex == ColumnIndex) {
        double value = stod(item);
        data.push_back(value);
        break;
      }
      CurrentIndex++;
    }

    if(!data.empty()) {
      Destination[ArrayIndex++] = data.front();
    }
  }
  DynamicPeriod = ArrayIndex;
  file.close();
}

void GetFileSource(string SW) {
  stringstream ss;
  ss << "train_";

  // H
  if(SW == "H#" || SW == "H2H") {
    ss << BeginYYYY << "_" << "Q" << BeginQ << "-" << "Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
  }
  else if(SW == "H2M") {
    if(BeginMM + 5 > 12) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 5 - 12 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 5 << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "H2Q") {
    if(BeginQ + 1 > 4) {
      ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ + 1 - 4 << "(" << BeginYYYY << " Q1)";
     }
    else {
      ss << BeginYYYY << "_Q" << BeginQ << "-Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
    }
  }
  // M
  else if(SW == "M#" || SW == "M2M") {
    ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "(" << BeginYYYY << " Q1)";
  }
  // Q
  else if(SW == "Q#" || SW == "Q2Q") {
    ss << BeginYYYY << "_" << "Q" << BeginQ << "(" << BeginYYYY << " Q1)";
  }
  else if(SW == "Q2M") {
    if(BeginMM + 2 > 12) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 2 - 12 << "(" << BeginYYYY << " Q1)"; 
    }
    else {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 2 << "(" << BeginYYYY << " Q1)"; 
    }
  }
  // Y
  else if(SW == "Y2H") {
    if(BeginQ == 3) {
      ss << BeginYYYY << "_Q3~" << BeginYYYY + 1 << "_Q2(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2Q") {
    if(BeginQ != 1) {
      ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ - 1 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2M") {
    if(BeginMM != 1) {
      ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM - 1 << "(" << BeginYYYY << " Q1)";
    }
    else {
      ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }
  }
  else if(SW == "Y2Y") {
    ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
  }

  FileName.append(ss.str());
  FileSource = Directory + SW + "/" + FileName + ".csv";

  cout << "Processing : " << FileName << endl;
}

void GetCSVData(double Destination[MaxPortfolioSize][MaxPeriod]) {
  // Clear CSVPriceData before inputing.
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    for(int Day = 0; Day < MaxPeriod; Day++){
      Destination[Stock][Day] = 0;
    }
  }

  GetFileSource(SlidingWindow);
  for(int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
    ReadCSV(FileSource, Exchange[Stock], Destination[Stock]);
  }
}

// Period Incrementor
void PeriodIncrementor(string SW) {
  // H#, H2H, Y2H
  if(SW == "H#" || SW == "H2H" || SW == "Y2H") {
    if(BeginQ == 1) {
      BeginQ = 3;
    }
    else if(BeginQ == 3) {
      BeginQ = 1;
      BeginYYYY += 1;
    }
  }
  // H2M, M#, M2M, Q2M, Y2M
  else if(SW == "H2M" || SW == "M#" || SW == "M2M" || SW == "Q2M" || SW == "Y2M") {
    BeginMM +=1;
      if(BeginMM > 12) {
        BeginMM -= 12;
        BeginYYYY +=1;
      }
  }
  // H2Q, Q#, Q2Q, Y2Q
  else if(SW == "H2Q" || SW == "Q#" || SW == "Q2Q" || SW == "Y2Q") {
    BeginQ += 1;
    if(BeginQ > 4) {
      BeginQ -= 4;
      BeginYYYY += 1;
    }
  }
  // Y2Y
  else if(SW == "Y2Y") {
    BeginYYYY += 1;
  }
}

// Execution Time
void GetExecutionTime(const steady_clock::time_point& start, const steady_clock::time_point& end) {
  stringstream ss;
  ss << "Execution time : ," 
  << duration_cast<milliseconds>(end-start).count() << "ms" << ","
  << duration_cast<seconds>(end-start).count() << "s" << ","
  << duration_cast<minutes>(end-start).count() << "mins" << ",,,";
  ExecutionTime = ss.str();
}

// SetOutputFileName
void SetOutputFileName() {
  OutFileName.clear();
  OutFileName.append("SPEA2_");
  if(StockMarket == 'A') {
    OutFileName.append("DJIA_");
  }
  else if(StockMarket == 'C') {
    OutFileName.append("TSX_");
  }
  else if(StockMarket == 'J') {
    OutFileName.append("NIKKEI_");
  }
  OutFileName += SlidingWindow + "_" + FileName;

  // Clear FileName, to be used for the next Period.
  FileName.clear();
}

// Recording function
void InitializeParetoRecorder() {
  // ParetoStream filename
  string out_loc = OutDirectory + OutFileName + "ParetoFront_Pop" + std::to_string(MaxPopulationSize) + "_Archive" + std::to_string(MaxArchiveSize) + "_Gen" + std::to_string(MaxGeneration) + ".csv";
  ParetoStream.open(out_loc);
  ParetoStream << "EXP,GEN,Risk,Return,#Portfolio,Portfolio\n";
  // ParetoRecorder
  Recorder.ER.resize(0);
  Recorder.R.resize(0);
  Recorder.Content.resize(0);
  Recorder.Size.resize(0);
  Recorder.AtExperiment.resize(0);
  Recorder.AtGeneration.resize(0);

  Recorder.ER.push_back(-DBL_MAX);
  Recorder.R.push_back(DBL_MAX);
  Recorder.Content.push_back("");
  Recorder.Size.push_back(0);
  Recorder.AtExperiment.push_back(-1);
  Recorder.AtGeneration.push_back(-1);
}

void RecordParetoFront() {
  if(Recorder.ER.size() == 1 && Recorder.ER[0] == (-DBL_MAX)) {
    Recorder.ER.resize(0);
    Recorder.R.resize(0);
    Recorder.Content.resize(0);
    Recorder.Size.resize(0);
    Recorder.AtExperiment.resize(0);
    Recorder.AtGeneration.resize(0);
  }
  
  // Sort by Risk, for plotting use.
  // Sort from min to max.
  for(int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
    for(int RecorderIndex2 = RecorderIndex + 1; RecorderIndex2 < Recorder.ER.size(); RecorderIndex2++) {
      if(Recorder.R[RecorderIndex] > Recorder.R[RecorderIndex2]) {
      swap(Recorder.ER[RecorderIndex], Recorder.ER[RecorderIndex2]);
      swap(Recorder.R[RecorderIndex], Recorder.R[RecorderIndex2]);
      swap(Recorder.Content[RecorderIndex], Recorder.Content[RecorderIndex2]);
      swap(Recorder.Size[RecorderIndex], Recorder.Size[RecorderIndex2]);
      swap(Recorder.AtExperiment[RecorderIndex], Recorder.AtExperiment[RecorderIndex2]);
      swap(Recorder.AtGeneration[RecorderIndex], Recorder.AtGeneration[RecorderIndex2]);
      }
    }
  } 
  

  // Write the record to csv file.
  for(int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
    ParetoStream << Recorder.AtExperiment[RecorderIndex] << ",";
    ParetoStream << Recorder.AtGeneration[RecorderIndex] << ",";
    ParetoStream 
    << fixed 
    << setprecision(30) 
    << Recorder.R[RecorderIndex] 
    << "," 
    << Recorder.ER[RecorderIndex] 
    << ","
    << Recorder.Size[RecorderIndex] 
    << ","
    << Recorder.Content[RecorderIndex] 
    << endl;
  }
  ParetoStream << ExecutionTime;
  ParetoStream.close();
}

void OptimizePortfolio() {
  WINDOWS_srand(114);
  GetCSVData(PriceData);
  SetOutputFileName();
  InitializeParetoRecorder();
  
  auto start = steady_clock::now();
  SPEA2 optimizer;
  optimizer.Optimize();
  auto end = steady_clock::now();
  
  GetExecutionTime(start, end);
  RecordParetoFront();
}

void Execute() {
  // for every Period until End do
  if(SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H" ||
    SlidingWindow == "H2Q" || SlidingWindow == "Q#" || SlidingWindow == "Q2Q" || SlidingWindow == "Y2Q") {
    while(BeginYYYY != EndYYYY || BeginQ != EndQ) {
      OptimizePortfolio();
      PeriodIncrementor(SlidingWindow);
    }
  }
  else if(SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
    while(BeginYYYY != EndYYYY || BeginMM != EndMM) {
      OptimizePortfolio();
      PeriodIncrementor(SlidingWindow);
    } 
  }
  else if(SlidingWindow == "Y2Y") {
    while(BeginYYYY != EndYYYY) {
      OptimizePortfolio();
      PeriodIncrementor(SlidingWindow);
    }
  }
}

void InputAndAdjustBeginEndPeriod() {
  if (SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "H2Q" || SlidingWindow == "Q#" || SlidingWindow == "Q2Q" || SlidingWindow == "Y2H" || SlidingWindow == "Y2Q") {
    cout << "BeginYYYY : ";
    cin >> BeginYYYY;
    cout << "BeginQ : ";
    cin >> BeginQ;
    cout << "EndYYYY : ";
    cin >> EndYYYY;
    cout << "EndQ : ";
    cin >> EndQ;
    if(SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H") {
      if(EndQ == 1) {
        EndQ += 2;
      }
      else if(EndQ == 3) {
        EndQ = 1;
        EndYYYY += 1;
      }
    }
    else {
      EndQ += 1;
      if(EndQ > 4) {
        EndQ -= 4;
        EndYYYY += 1;
      }
    }
  }
  else if(SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
    BeginYYYY = 2023;
    BeginMM =  1;
    EndYYYY = 2023;
    EndMM = 1;
    /*
      cout << "BeginYYYY : ";
      cin >> BeginYYYY;
      cout << "BeginMM : ";
      cin >> BeginMM;
      cout << "EndYYYY : ";
      cin >> EndYYYY;
      cout << "EndMM : ";
      cin >> EndMM;
    */
      EndMM += 1;
      if(EndMM > 12) {
        EndMM -= 12;
        EndYYYY += 1;
      }
  }
  else if (SlidingWindow == "Y2Y") {
      cout << "BeginYYYY : ";
      cin >> BeginYYYY;
      cout << "EndYYYY : ";
      cin >> EndYYYY;
      EndYYYY += 1;
  }
  else {
    cerr << "Check for mispelling" << endl;
    exit(0);
  }
}

void Input() {
  // Input the SlidingWindow and timeline.
  // cout << "Sliding Window : ";
  // cin >> SlidingWindow;
  SlidingWindow = "m2m";
  transform(SlidingWindow.begin(), SlidingWindow.end(), SlidingWindow.begin(), ::toupper);
  InputAndAdjustBeginEndPeriod();

  // Input Stock Market
  // cout << "U.S.(A), (C)anada, (J)apan" << endl;
  // cout << "Market : ";
  // cin >> StockMarket;
  StockMarket = 'C';
  StockMarket = toupper(StockMarket);
  if(StockMarket == 'A') {
    Directory = IN_DJIA;
    OutDirectory = OUT_DJIA;
    Exchange = DJIA;
  }
  else if(StockMarket == 'C') {
    Directory = IN_TSX;
    OutDirectory = OUT_TSX;
    Exchange = TSX;
  }
  else if(StockMarket == 'J') {
    Directory = IN_NIKKEI;
    OutDirectory = OUT_NIKKEI;
    Exchange = NIKKEI;
  }
  else {
    EXIT_FAILURE;
  }
}

int main() {
  Input();
  Execute();
  return 0;
}
