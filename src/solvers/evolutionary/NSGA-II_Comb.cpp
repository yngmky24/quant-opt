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
#include <vector>

// <algorithm>
using std::fill_n;
using std::swap;
// <array>
using std::array;
// <cctype>
using std::isupper;
using std::islower;
// <chrono>
using std::chrono::steady_clock;
using std::chrono::duration_cast;
using std::chrono::nanoseconds;
using std::chrono::microseconds;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::chrono::minutes;
using std::chrono::hours;
// <fstream>
using std::ifstream;
using std::ofstream;
// <iomanip>
using std::setw;
using std::setfill;
using std::fixed;
using std::setprecision;
// <iostream>
using std::cin;
using std::cout;
using std::cerr;
using std::endl;
using std::getline;
// <sstream>
using std::stringstream;
// <string>
using std::string;
// <vector>
using std::vector;

#define DoubleMax DBL_MAX // DBL_MAX

// Windows' Random Environment
#define WINDOWS_RAND_MAX 32767.0f
static int state;
void WINDOWS_srand(int seed) {
    state = seed;
}

int WINDOWS_rand() {
    state = (state * 214013 + 2531011) & 0xFFFFFFFF;
    return (state >> 16) & 0x7FFF;
}

// Trend Ratio Parameters
#define MaxPeriod         300 
#define MaxPortfolioSize  60

double InitialCapital;
double TotalRemainingCapital;
int CashAllocation;
double ReturnOnInvestment;
double ExpectedReturn;
double Risk;
double TrendRatio;

int SharesQuantity[MaxPortfolioSize];
double RemainingCapital[MaxPortfolioSize];
double TotalAssetValueAtEachDay[MaxPeriod];
double RealizedGainLoss[MaxPeriod];
double TrendOfExpectedReturn[MaxPeriod];
vector<double> DailyReturn(MaxPeriod);

double CSVPriceData[MaxPortfolioSize][MaxPeriod];
double DailyStockPrice[MaxPortfolioSize][MaxPeriod];
double DailyMarketValue[MaxPortfolioSize][MaxPeriod];

// Optimization(NSGA-II) Parameters
#define Individual          100
#define SetGeneration       1000
#define MaxExperimentCount  50
#define CrossoverRate       0.9
#define MutationRate        (1.0/static_cast<double>(MaxPortfolioSize))
int CurrentExperiment;
int CurrentGeneration;
double MaxF1; // max return
double MinF1; // min return
double MaxF2; // max risk
double MinF2; // min risk

int Portfolio[Individual][MaxPortfolioSize];

struct PopulationType {
    int n; // Domination counter
    int rank;
    double Distance[2]; // Crowding distance for 2 objective
    double CrowdingDistance; // Final crowding distance
    double Return; // Objective function 1(max)
    double Risk;  // Objective function 2(min)
    int Portfolio[MaxPortfolioSize];

    vector<int> S; // Keep track of dominated solutions index.
};

vector<PopulationType> P(Individual); // Parent 
vector<PopulationType> P_Next(Individual); // Next generation Parent
vector<PopulationType> Q(Individual); // Offspring
vector<PopulationType> R(2 * Individual); // Union of Parent and Offspring

struct SolutionSet {
    vector<PopulationType> Solution;
};
vector<SolutionSet> Front(MaxPortfolioSize);



// Input file parameters
const string IN_DJIA = "";
const string IN_TSX = "";
const string IN_NIKKEI = "";
const string IN_USCA = IN_DJIA;
const string OUT_DJIA = "";
const string OUT_TSX = "";
const string OUT_NIKKEI = "";
const string OUT_USCA = "USCA/";
string Directory;
string FileName;
string FileSource;
string OutDirectory;
string OutFileName;

// Output stream
ofstream ParetoStream;
ofstream debugstream;

// Record the number of days
int DynamicPeriod;

// Input number of combinations
int DesiredMaxPortfolioSize;

// Initialize Begin and End period.
int BeginYYYY = 0;
int BeginQ = 0;
int BeginMM = 0;
int EndYYYY = 0;
int EndQ = 0;
int EndMM = 0;

// Input preferences
string SlidingWindow; // H#, H2H, H2M, H2Q, M#, M2M, Q#, Q2M, Q2Q, Y2H, Y2M, Y2Q, Y2Y
char StockMarket;     // U.S.(A), (C)anada, (J)apan

// Execution Time
string ExecutionTime;

// Pareto Front Recorder
struct ParetoFront {
    vector<double> ER;        // Expected Return
    vector<double> R;         // Risk
    vector<string> Content;   // Stocks in the portfolio
    vector<int> Size;         // Number of stocks in the portfolio
    vector<int> AtExperiment; // Portfolio found at experiment ...
    vector<int> AtGeneration; // Portfolio found at generation ...
    // vector<int> IndividualNumber; // Which individual holds the PF portfolio
    vector<int> Rank;
    vector<int> n;
    vector<double> CD; // crowding distance
} Recorder;

// Stock Market 
vector<string> PICKED;
int NumberOfStocks;
vector<string> Exchange;
// S&P/TSX Composite Index
// BAM-A is BN in 2023.
vector<string> TSX = {
  "RY.TO","TD.TO","CNR.TO","ENB.TO","CP.TO","BAM-A.TO","CNQ.TO","BMO.TO","BNS.TO","TRI.TO",
  "ATD.TO","BCE.TO","NTR.TO","TRP.TO","SU.TO","CM.TO","CVE.TO","WCN.TO","MFC.TO","CSU.TO",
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
  "MRK", "KO", "CSCO", "MCD", "NKE", "DIS", "VZ", "AMGN", "HON", "IBM",
  "CRM", "GS", "CAT", "INTC", "AXP", "BA", "MMM", "TRV", "DD", "WBA"
};

// US Stock Market + CA stock market
vector<string> USCA = {
  "AAPL", "MSFT", "UNH", "JNJ", "V", "WMT", "JPM", "PG", "CVX", "HD",
  "MRK", "KO", "CSCO", "MCD", "NKE", "DIS", "VZ", "AMGN", "HON", "IBM",
  "CRM", "GS", "CAT", "INTC", "AXP", "BA", "MMM", "TRV", "DD", "WBA",
  "RY.TO","TD.TO","CNR.TO","ENB.TO","CP.TO","BAM-A.TO","CNQ.TO","BMO.TO","BNS.TO","TRI.TO",
  "ATD.TO","BCE.TO","NTR.TO","TRP.TO","SU.TO","CM.TO","CVE.TO","WCN.TO","MFC.TO","CSU.TO",
  "IMO.TO","T.TO","ABX.TO","L.TO","FNV.TO","SLF.TO","IFC.TO","RCI-B.TO","NA.TO","AEM.TO"
};

// ------------------------------ //

// Trend Ratio Part

void ReadCSV(const string& CSV_FILE, const string& TICKER, double Destination[]) {
    ifstream file(CSV_FILE);
    if (!file.is_open()) {
        cerr << "Error opening file : " << CSV_FILE << endl;
        return;
    }
    string line;
    int ColumnIndex = -1;
    int ArrayIndex = 0;

    // Search for stock's ticker in the file

    if (getline(file, line)) {
        stringstream header_ss(line);
        string header;
        int CurrentIndex = 0;
        while (getline(header_ss, header, ',')) {
            if (header == TICKER) {
                ColumnIndex = CurrentIndex;
                break;
            }
            CurrentIndex++;
        }
    }

    // If not found then close the file

    if (ColumnIndex == -1) {
        cerr << "TICKER : " << TICKER << " not found." << endl;
        file.close();
        return;
    }

    // If found then proceed to read the data

    while (getline(file, line)) {
        vector<double> data;
        stringstream ss(line);
        string item;
        int CurrentIndex = 0;
        while (getline(ss, item, ',')) {
            if (CurrentIndex == ColumnIndex) {
                double value = stod(item);
                data.push_back(value);
                break;
            }
            CurrentIndex++;
        }

        if (!data.empty()) {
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
    if (SW == "H#" || SW == "H2H") {
        ss << BeginYYYY << "_" << "Q" << BeginQ << "-" << "Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
    }
    else if (SW == "H2M") {
        if (BeginMM + 5 > 12) {
            ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 5 - 12 << "(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 5 << "(" << BeginYYYY << " Q1)";
        }
    }
    else if (SW == "H2Q") {
        if (BeginQ + 1 > 4) {
            ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ + 1 - 4 << "(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "_Q" << BeginQ << "-Q" << BeginQ + 1 << "(" << BeginYYYY << " Q1)";
        }
    }
    // M
    else if (SW == "M#" || SW == "M2M") {
        ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "(" << BeginYYYY << " Q1)";
    }
    // Q
    else if (SW == "Q#" || SW == "Q2Q") {
        ss << BeginYYYY << "_" << "Q" << BeginQ << "(" << BeginYYYY << " Q1)";
    }
    else if (SW == "Q2M") {
        if (BeginMM + 2 > 12) {
            ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM + 2 - 12 << "(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "-" << setw(2) << setfill('0') << BeginMM + 2 << "(" << BeginYYYY << " Q1)";
        }
    }
    // Y
    else if (SW == "Y2H") {
        if (BeginQ == 3) {
            ss << BeginYYYY << "_Q3~" << BeginYYYY + 1 << "_Q2(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
        }
    }
    else if (SW == "Y2Q") {
        if (BeginQ != 1) {
            ss << BeginYYYY << "_Q" << BeginQ << "~" << BeginYYYY + 1 << "_Q" << BeginQ - 1 << "(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
        }
    }
    else if (SW == "Y2M") {
        if (BeginMM != 1) {
            ss << BeginYYYY << "_" << setw(2) << setfill('0') << BeginMM << "~" << BeginYYYY + 1 << "_" << setw(2) << setfill('0') << BeginMM - 1 << "(" << BeginYYYY << " Q1)";
        }
        else {
            ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
        }
    }
    else if (SW == "Y2Y") {
        ss << BeginYYYY << "(" << BeginYYYY << " Q1)";
    }

    FileName.append(ss.str());
    FileSource = Directory + SW + "/" + FileName + ".csv";

    cout << "Processing : " << FileName << endl;
}

void GetCSVData() {
    // Clear CSVPriceData before inputing.
    for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
        for (int Day = 0; Day < MaxPeriod; Day++) {
            CSVPriceData[Stock][Day] = 0;
        }
    }

    if (StockMarket != 'Z') {
        GetFileSource(SlidingWindow);

        for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
            ReadCSV(FileSource, Exchange[Stock], CSVPriceData[Stock]);
        }
    }
    else {
        Directory = IN_DJIA;
        GetFileSource(SlidingWindow);
        for (int Stock = 0; Stock < MaxPortfolioSize / 2; Stock++) {
            ReadCSV(FileSource, Exchange[Stock], CSVPriceData[Stock]);
        }
        Directory = IN_TSX;
        FileName.clear();
        GetFileSource(SlidingWindow);
        for (int Stock = MaxPortfolioSize / 2; Stock < MaxPortfolioSize; Stock++) {
            ReadCSV(FileSource, Exchange[Stock], CSVPriceData[Stock]);
        }
    }
}

void PortfolioInitialization() {
    InitialCapital = 10000000;  // 10.000.000 / Ten Million
    TotalRemainingCapital = 0;

    // Calculate cash allocation to each stock.
    CashAllocation = InitialCapital / NumberOfStocks;

    // Calculate TotalRemainingCapital after CashAllocation.
    TotalRemainingCapital = InitialCapital - (CashAllocation * NumberOfStocks);

    // Get daily price from CSVPriceData data array.
    for (int Stock_I = 0; Stock_I < NumberOfStocks; Stock_I++) {
        for (int Stock_J = 0; Stock_J < MaxPortfolioSize; Stock_J++) {
            if (PICKED[Stock_I] == Exchange[Stock_J]) {
                for (int Day = 0; Day < DynamicPeriod; Day++) {
                    DailyStockPrice[Stock_I][Day] = CSVPriceData[Stock_J][Day];
                }
            }
        }
    }

    // Calculate how many shares can be bought using allocated cash.
    for (int Stock = 0; Stock < NumberOfStocks; Stock++) {
        SharesQuantity[Stock] = static_cast<double>(CashAllocation) / DailyStockPrice[Stock][0];
    }

    // Calculate RemainingCapital after purchasing an individual stock.
    for (int Stock = 0; Stock < NumberOfStocks; Stock++) {
        RemainingCapital[Stock] = static_cast<double>(CashAllocation) - static_cast<double>(SharesQuantity[Stock]) * DailyStockPrice[Stock][0];
    }
}

void CalculateDailyMarketValueOfEachStock() {
    for (int Stock = 0; Stock < NumberOfStocks; Stock++) {
        // Set DailyMarketValue of a stock at Day 0 equal to CashAllocation.
        DailyMarketValue[Stock][0] = CashAllocation;
        // Calculate DailyMarketValue of a stock at Day 1 until end of Period.
        for (int Day = 1; Day < DynamicPeriod; Day++) {
            DailyMarketValue[Stock][Day] = static_cast<double>(SharesQuantity[Stock]) * DailyStockPrice[Stock][Day] + RemainingCapital[Stock];
        }
    }
}

void CalculateDailyTotalAssetValue() {
    // Set TotalAssetValue at Day 0 equal to InitialCapital.
    TotalAssetValueAtEachDay[0] = InitialCapital;
    // Calculate Portfolio Value at each day from Day 1 until end of Period.
    for (int Day = 1; Day < DynamicPeriod; Day++) {
        for (int Stock = 0; Stock < NumberOfStocks; Stock++) {
            TotalAssetValueAtEachDay[Day] += DailyMarketValue[Stock][Day];
        }
        TotalAssetValueAtEachDay[Day] += TotalRemainingCapital;
    }
}

void CalculateRealizedGainLossROI() {
    double ValueOfInvestmentAtEndOfPeriod = TotalAssetValueAtEachDay[DynamicPeriod - 1];
    ReturnOnInvestment = ValueOfInvestmentAtEndOfPeriod - InitialCapital;
}

void CalculateExpectedReturn() {
    // Calculate Daily Expected Return
    double SumOfFunction = 0;
    double SumOfPower = 0;
    // Calculate m = Sum(xi*yi - xi*n)/Sum(xi^2)
    for (int Day = 0; Day < DynamicPeriod; Day++) {
        SumOfFunction += (double((Day + 1)) * TotalAssetValueAtEachDay[Day]) - (double((Day + 1)) * InitialCapital);
        SumOfPower += pow(double((Day + 1)), 2);
    }
    ExpectedReturn = SumOfFunction / SumOfPower;
    // Calculate Yi = m*xi + n
    for (int Day = 0; Day < DynamicPeriod; Day++) {
        TrendOfExpectedReturn[Day] = (ExpectedReturn * double((Day + 1))) + InitialCapital;
    }
}

void CalculateRisk() {
    double SumOfFunction = 0;
    for (int Day = 0; Day < DynamicPeriod; Day++) {
        SumOfFunction += pow((TotalAssetValueAtEachDay[Day] - TrendOfExpectedReturn[Day]), 2);
    }
    Risk = sqrt(SumOfFunction / double(DynamicPeriod));
}

void ClearParam() {
    CashAllocation = 0;
    ExpectedReturn = 0;
    Risk = 0;
    TrendRatio = 0;

    for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
        SharesQuantity[Stock] = 0;
        RemainingCapital[Stock] = 0;
    }
    for (int Day = 0; Day < DynamicPeriod; Day++) {
        TotalAssetValueAtEachDay[Day] = 0;
        RealizedGainLoss[Day] = 0;
        TrendOfExpectedReturn[Day] = 0;
    }
    for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
        for (int Day = 0; Day < DynamicPeriod; Day++) {
            DailyStockPrice[Stock][Day] = 0;
            DailyMarketValue[Stock][Day] = 0;
        }
    }
}

void CalculateReturnAndRisk(int NumberOfPickedStock) {
    NumberOfStocks = NumberOfPickedStock;
    ClearParam();
    PortfolioInitialization();
    CalculateDailyMarketValueOfEachStock();
    CalculateDailyTotalAssetValue();
    CalculateRealizedGainLossROI();
    CalculateExpectedReturn();
    CalculateRisk();
    if (ExpectedReturn >= 0) {
        if (Risk != 0) {
            TrendRatio = ExpectedReturn / Risk;
        }
        else if (Risk == 0) {
            TrendRatio = -DoubleMax;
        }
    }
    else if (ExpectedReturn < 0) {
        TrendRatio = ExpectedReturn * Risk;
    }
}

// SetOutputFileName
void SetOutputFileName() {
    OutFileName.clear();
    OutFileName.append("NSGA-II_");
    if (StockMarket == 'A') {
        OutFileName.append("DJIA_");
    }
    else if (StockMarket == 'C') {
        OutFileName.append("TSX_");
    }
    else if (StockMarket == 'J') {
        OutFileName.append("NIKKEI_");
    }
    else if (StockMarket == 'Z') {
        OutFileName.append("USCA_");
    }
    OutFileName += SlidingWindow + "_" + FileName;

    // Clear FileName, to be used for the next Period.
    FileName.clear();
}

// Period Incrementor
void PeriodIncrementor(string SW) {
    // H#, H2H, Y2H
    if (SW == "H#" || SW == "H2H" || SW == "Y2H") {
        if (BeginQ == 1) {
            BeginQ = 3;
        }
        else if (BeginQ == 3) {
            BeginQ = 1;
            BeginYYYY += 1;
        }
    }
    // H2M, M#, M2M, Q2M, Y2M
    else if (SW == "H2M" || SW == "M#" || SW == "M2M" || SW == "Q2M" || SW == "Y2M") {
        BeginMM += 1;
        if (BeginMM > 12) {
            BeginMM -= 12;
            BeginYYYY += 1;
        }
    }
    // H2Q, Q#, Q2Q, Y2Q
    else if (SW == "H2Q" || SW == "Q#" || SW == "Q2Q" || SW == "Y2Q") {
        BeginQ += 1;
        if (BeginQ > 4) {
            BeginQ -= 4;
            BeginYYYY += 1;
        }
    }
    // Y2Y
    else if (SW == "Y2Y") {
        BeginYYYY += 1;
    }
}

// Execution Time
void GetExecutionTime(const steady_clock::time_point& start, const steady_clock::time_point& end) {
    stringstream ss;
    ss << "Execution time : ,"
        << duration_cast<milliseconds>(end - start).count() << "ms" << ","
        << duration_cast<seconds>(end - start).count() << "s" << ","
        << duration_cast<minutes>(end - start).count() << "mins" << ",,,";
    ExecutionTime = ss.str();
}

// Recording function
void InitializeParetoRecorder() {
    // ParetoStream filename
    string out_loc = OutDirectory + OutFileName + "ParetoFront.csv";
    ParetoStream.open(out_loc);
    ParetoStream << "EXP,GEN,Risk,Return,CD,Rank,n,#Portfolio,Portfolio\n";
    // ParetoRecorder
    Recorder.ER.resize(0);
    Recorder.R.resize(0);
    Recorder.Content.resize(0);
    Recorder.Size.resize(0);
    Recorder.AtExperiment.resize(0);
    Recorder.AtGeneration.resize(0);
    Recorder.Rank.resize(0);
    Recorder.n.resize(0);
    Recorder.CD.resize(0);

    Recorder.ER.push_back(-DoubleMax);
    Recorder.R.push_back(DoubleMax);
    Recorder.Content.push_back("");
    Recorder.Size.push_back(0);
    Recorder.AtExperiment.push_back(-1);
    Recorder.AtGeneration.push_back(-1);
    Recorder.Rank.push_back(-1);
    Recorder.n.push_back(-1);
    Recorder.CD.push_back(-1.0);
}

void RecordParetoFront() {
    if (Recorder.ER.size() == 1 && Recorder.ER[0] == (-DoubleMax)) {
        Recorder.ER.resize(0);
        Recorder.R.resize(0);
        Recorder.Content.resize(0);
        Recorder.Size.resize(0);
        Recorder.AtExperiment.resize(0);
        Recorder.AtGeneration.resize(0);
        Recorder.Rank.resize(0);
        Recorder.n.resize(0);
        Recorder.CD.resize(0);
    }
    // Sort by Risk, for plotting use.
    // Sort from min to max.
    for (int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
        for (int RecorderIndex2 = RecorderIndex + 1; RecorderIndex2 < Recorder.ER.size(); RecorderIndex2++) {
            if (Recorder.R[RecorderIndex] > Recorder.R[RecorderIndex2]) {
                swap(Recorder.ER[RecorderIndex], Recorder.ER[RecorderIndex2]);
                swap(Recorder.R[RecorderIndex], Recorder.R[RecorderIndex2]);
                swap(Recorder.Content[RecorderIndex], Recorder.Content[RecorderIndex2]);
                swap(Recorder.Size[RecorderIndex], Recorder.Size[RecorderIndex2]);
                swap(Recorder.AtExperiment[RecorderIndex], Recorder.AtExperiment[RecorderIndex2]);
                swap(Recorder.AtGeneration[RecorderIndex], Recorder.AtGeneration[RecorderIndex2]);
                swap(Recorder.Rank[RecorderIndex], Recorder.Rank[RecorderIndex2]);
                swap(Recorder.n[RecorderIndex], Recorder.n[RecorderIndex2]);
                swap(Recorder.CD[RecorderIndex], Recorder.CD[RecorderIndex2]);
            }
        }
    }

    // Write the record to csv file.
    for (int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
        ParetoStream << Recorder.AtExperiment[RecorderIndex] << ",";
        ParetoStream << Recorder.AtGeneration[RecorderIndex] << ",";
        ParetoStream << fixed << setprecision(15) << Recorder.R[RecorderIndex] << "," << Recorder.ER[RecorderIndex] << "," << Recorder.CD[RecorderIndex] << ",";
        ParetoStream << fixed << Recorder.Rank[RecorderIndex] << "," << Recorder.n[RecorderIndex] << ",";
        ParetoStream << Recorder.Size[RecorderIndex] << ",";
        ParetoStream << Recorder.Content[RecorderIndex] << endl;
    }
    ParetoStream << ExecutionTime << endl;
    ParetoStream << "LargestRisk:" << Recorder.R[Recorder.R.size() - 1];
    ParetoStream.close();
}

void UpdateParetoFront(vector<PopulationType>& Pop) {
    stringstream ss;
    bool add = false;
    for (int IndividualI = 0; IndividualI < Pop.size(); IndividualI++) {
        for (int RecorderIndex = 0; RecorderIndex < Recorder.ER.size(); RecorderIndex++) {
            // Dominates Current
            if ((Pop[IndividualI].Return > Recorder.ER[RecorderIndex] && Pop[IndividualI].Risk < Recorder.R[RecorderIndex]) && (Pop[IndividualI].Return > 0.0)) {
                Recorder.ER.erase(Recorder.ER.begin() + RecorderIndex);
                Recorder.R.erase(Recorder.R.begin() + RecorderIndex);
                Recorder.Size.erase(Recorder.Size.begin() + RecorderIndex);
                Recorder.Content.erase(Recorder.Content.begin() + RecorderIndex);
                Recorder.AtExperiment.erase(Recorder.AtExperiment.begin() + RecorderIndex);
                Recorder.AtGeneration.erase(Recorder.AtGeneration.begin() + RecorderIndex);
                Recorder.Rank.erase(Recorder.Rank.begin() + RecorderIndex);

                RecorderIndex--;
                add = true;
            }
            // Dominates Either
            else if ((Pop[IndividualI].Return > Recorder.ER[RecorderIndex] || Pop[IndividualI].Risk < Recorder.R[RecorderIndex]) && (Pop[IndividualI].Return > 0.0)) {
                add = true;
            }
            // Dominated by Current
            else if ((Pop[IndividualI].Return < Recorder.ER[RecorderIndex] || Pop[IndividualI].Risk > Recorder.R[RecorderIndex]) && (Pop[IndividualI].Return > 0.0)) {
                add = false;
                break;
            }
            else if ((Pop[IndividualI].Return == Recorder.ER[RecorderIndex] || Pop[IndividualI].Risk == Recorder.R[RecorderIndex]) && (Pop[IndividualI].Return > 0.0)) {
                add = false;
                break;
            }
        }

        if (add == true) {
            // Add new elements
            Recorder.ER.push_back(Pop[IndividualI].Return);
            Recorder.R.push_back(Pop[IndividualI].Risk);
            Recorder.Rank.push_back(Pop[IndividualI].rank);
            Recorder.AtExperiment.push_back(CurrentExperiment + 1);
            Recorder.AtGeneration.push_back(CurrentGeneration);

            // Record contents
            int PortfolioSize = 0;
            stringstream PortfolioContent;
            for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
                if (Pop[IndividualI].Portfolio[Stock] == 1) {
                    PortfolioSize++;
                    PortfolioContent << Exchange[Stock] << "(" << Stock << ")";
                    if (Stock < MaxPortfolioSize - 1) PortfolioContent << "; ";
                }
            }
            Recorder.Content.push_back(PortfolioContent.str());
            Recorder.Size.push_back(PortfolioSize);
        }
    }
}

void RecordPop(vector<PopulationType>& Pop) {
    Recorder.ER.clear();
    Recorder.R.clear();
    Recorder.AtExperiment.clear();
    Recorder.AtGeneration.clear();
    Recorder.Content.clear();
    Recorder.Size.clear();
    Recorder.Rank.clear();
    Recorder.n.clear();
    Recorder.CD.clear();
    for (int IndividualI = 0; IndividualI < Pop.size(); IndividualI++) {
        bool isDuplicate = false;
        for (int IndividualJ = 0; IndividualJ < IndividualI; IndividualJ++) {
            if (Pop[IndividualI].Return == Pop[IndividualJ].Return && Pop[IndividualI].Risk == Pop[IndividualJ].Risk) {
                isDuplicate = true;
                break;
            }
        }
        if (isDuplicate) {
            continue; // Skip recording if it's a duplicate
        }
        // Add new elements
        Recorder.ER.push_back(Pop[IndividualI].Return);
        Recorder.R.push_back(Pop[IndividualI].Risk);
        Recorder.CD.push_back(Pop[IndividualI].CrowdingDistance);
        Recorder.Rank.push_back(Pop[IndividualI].rank);
        Recorder.n.push_back(Pop[IndividualI].n);
        Recorder.AtExperiment.push_back(CurrentExperiment + 1);
        Recorder.AtGeneration.push_back(CurrentGeneration);

        // Record contents
        int PortfolioSize = 0;
        stringstream PortfolioContent;
        for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
            if (Pop[IndividualI].Portfolio[Stock] == 1) {
                PortfolioSize++;
                PortfolioContent << Exchange[Stock] << "(" << Stock << ")";
                if (Stock < MaxPortfolioSize - 1) PortfolioContent << "; ";
            }
        }
        Recorder.Content.push_back(PortfolioContent.str());
        Recorder.Size.push_back(PortfolioSize);
    }
}

// Optimization(NSGA-II) Part
void ReturnAndRiskEvaluation(PopulationType& Population);
vector<PopulationType> Selection(vector<PopulationType>& selP);
vector<PopulationType> Crossover(vector<PopulationType>& TournamentResult, int OffspringSize);
vector<PopulationType> Mutation(vector<PopulationType>& Offspring);
vector<PopulationType> MakeNewPopulation(vector<PopulationType>& P_next);
void NonDominatedSorting(vector<PopulationType>& CombinedPop);

void Initialization() {
    CurrentGeneration = 0;

    // First Generation Parent Population Initialization
    for (int IndividualI = 0; IndividualI < Individual; IndividualI++) {
        for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
            double Probability = static_cast<double>(WINDOWS_rand()) / static_cast<double>(WINDOWS_RAND_MAX);
            if (Probability > 0.5) {
                P[IndividualI].Portfolio[Stock] = 1;
            }
            else {
                P[IndividualI].Portfolio[Stock] = 0;
            }
        }
        // Calculate objective functions value of parent individual
        ReturnAndRiskEvaluation(P[IndividualI]);
    }

    // Determine Parents' nondomination rank
    NonDominatedSorting(P);

    Q = MakeNewPopulation(P);

    // Initialization subroutine ends here
    // Includes : Creation of first generation Parent population and Offspring population using Selection, Crossover, and Mutation.
}

void ReturnAndRiskEvaluation(PopulationType& Population) {
    PICKED.clear();
    for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
        if (Population.Portfolio[Stock] == 1) {
            PICKED.push_back(Exchange[Stock]);
        }
    }
    CalculateReturnAndRisk(PICKED.size());
    Population.Return = ExpectedReturn;
    Population.Risk = Risk;
}

void InitializeRDataSet() {
    R.clear();
    if (CurrentGeneration > 0) {
        R.insert(R.end(), P_Next.begin(), P_Next.end());
    }
    else {
        R.insert(R.end(), P.begin(), P.end());
    }
    R.insert(R.end(), Q.begin(), Q.end());
}

void NonDominatedSorting(vector<PopulationType>& CombinedPop) {
    // Reinitialize Front
    Front.clear();
    Front.resize(MaxPortfolioSize);
    for (int IndividualP = 0; IndividualP < CombinedPop.size(); IndividualP++) {
        CombinedPop[IndividualP].S.clear();
        CombinedPop[IndividualP].n = 0;
        for (int IndividualQ = 0; IndividualQ < CombinedPop.size(); IndividualQ++) {
            // If p dominates q
            if (CombinedPop[IndividualP].Return > CombinedPop[IndividualQ].Return && CombinedPop[IndividualP].Risk < CombinedPop[IndividualQ].Risk) {
                // Add q to the set of solutions dominated by p
                CombinedPop[IndividualP].S.push_back(IndividualQ);
            }
            else if (CombinedPop[IndividualP].Return < CombinedPop[IndividualQ].Return && CombinedPop[IndividualP].Risk > CombinedPop[IndividualQ].Risk) {
                CombinedPop[IndividualP].n++; // Increment the domination counter of p
            }
        }
        if (CombinedPop[IndividualP].n == 0) { // p belongs to the first front
            // Add to the first front
            CombinedPop[IndividualP].rank = 0;
            Front[0].Solution.push_back(CombinedPop[IndividualP]);
        }
    }
    int FrontLevel = 0;
    int MaxFrontLevel = FrontLevel + 1;
    while (FrontLevel < MaxFrontLevel) {
        int SizeOfSolutionsInFrontI = Front[FrontLevel].Solution.size();
        for (int IndividualP = 0; IndividualP < SizeOfSolutionsInFrontI; IndividualP++) {
            int SizeOfSolutionsDominatedByIndividualP = Front[FrontLevel].Solution[IndividualP].S.size();
            for (int IndividualQ = 0; IndividualQ < SizeOfSolutionsDominatedByIndividualP; IndividualQ++) {
                int checkIndexInCombined = Front[FrontLevel].Solution[IndividualP].S[IndividualQ];
                CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].n--;
                // If domination count becomes zero, add the solution to the next front
                if (CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].n == 0) {
                    CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]].rank = FrontLevel + 1;
                    Front[FrontLevel + 1].Solution.push_back(CombinedPop[Front[FrontLevel].Solution[IndividualP].S[IndividualQ]]);
                }
            }
        }
        FrontLevel++;
        if (Front[FrontLevel].Solution.size() != 0) {
            MaxFrontLevel++;
        }
    }
}

bool CompareByReturn(const PopulationType& a, const PopulationType& b) {
    return a.Return < b.Return;
}

bool CompareByRisk(const PopulationType& a, const PopulationType& b) {
    return a.Risk < b.Risk;
}

bool CrowdedComparisonOperator(const PopulationType& a, const PopulationType& b) {
    return (a.rank <= b.rank) && (a.CrowdingDistance > b.CrowdingDistance);
}

void CrowdingDistanceAssignment(SolutionSet& Front) {
    int l = Front.Solution.size();  // number of solutions in Front
    for (auto& IndividualI : Front.Solution) {
        // Initialize distance
        IndividualI.CrowdingDistance = 0;
        IndividualI.Distance[0] = 0;
        IndividualI.Distance[1] = 0;
    }
    // Find MaxF1, MinF1, MaxF2, MinF2 from current front dataset
    MaxF1 = MaxF2 = -DoubleMax;
    MinF1 = MinF2 = DoubleMax;
    for (int IndividualI = 0; IndividualI < Front.Solution.size(); IndividualI++) {
        if (Front.Solution[IndividualI].Return > MaxF1) {
            MaxF1 = Front.Solution[IndividualI].Return;
        }
        if (Front.Solution[IndividualI].Risk > MaxF2) {
            MaxF2 = Front.Solution[IndividualI].Risk;
        }
        if (Front.Solution[IndividualI].Return < MinF1) {
            MinF1 = Front.Solution[IndividualI].Return;
        }
        if (Front.Solution[IndividualI].Risk < MinF2) {
            MinF2 = Front.Solution[IndividualI].Risk;
        }
    }

    // Sort using each objective value
    // Sort by risk first
    std::sort(Front.Solution.begin(), Front.Solution.end(), CompareByRisk);

    // Calculate return distance
    // std::sort(Front.Solution.begin(), Front.Solution.end(), CompareByReturn);
    // Set the boundary points to infinite
    Front.Solution.front().Distance[0] = Front.Solution.back().Distance[0] = DoubleMax;
    for (int IndividualI = 1; IndividualI < (l - 1); IndividualI++) {
        Front.Solution[IndividualI].Distance[0] = (Front.Solution[IndividualI + 1].Return - Front.Solution[IndividualI - 1].Return) / (MaxF1 - MinF1);
    }

    // Calculate risk distance
    // Set the boundary points to infinite
    Front.Solution.front().Distance[1] = Front.Solution.back().Distance[1] = DoubleMax;
    for (int IndividualI = 1; IndividualI < (l - 1); IndividualI++) {
        Front.Solution[IndividualI].Distance[1] = (Front.Solution[IndividualI + 1].Risk - Front.Solution[IndividualI - 1].Risk) / (MaxF2 - MinF2);
    }

    // Sum the crowding distance for each objective
    for (int IndividualI = 0; IndividualI < l; IndividualI++) {
        Front.Solution[IndividualI].CrowdingDistance = Front.Solution[IndividualI].Distance[0] + Front.Solution[IndividualI].Distance[1];
    }
}

vector<PopulationType> Selection(vector<PopulationType>& selP) {
    const int SizeOfParentPopType = 2; // 2 parents
    vector<PopulationType> Parent(SizeOfParentPopType);

    for (int ParentNum = 0; ParentNum < SizeOfParentPopType; ParentNum++) {
        int randIndividualI = WINDOWS_rand() % Individual;
        int randIndividualJ = WINDOWS_rand() % Individual;
        if (CurrentGeneration > 0) {
            if (CrowdedComparisonOperator(selP[randIndividualI], selP[randIndividualJ])) {
                Parent[ParentNum] = selP[randIndividualI];
            }
            else {
                Parent[ParentNum] = selP[randIndividualJ];
            }
        }
        else if (CurrentGeneration == 0) {
            if (selP[randIndividualI].rank < selP[randIndividualJ].rank) {
                Parent[ParentNum] = selP[randIndividualI];
            }
            else {
                Parent[ParentNum] = selP[randIndividualJ];
            }
        }
    }
    return Parent;
}

vector<PopulationType> Crossover(vector<PopulationType>& TournamentResult, int OffspringSize) {
    double Probability = static_cast<double>(WINDOWS_rand()) / static_cast<double>(WINDOWS_RAND_MAX);
    vector<PopulationType> Offspring(2);
    if (Probability > CrossoverRate) {
        Offspring = TournamentResult;
    }
    else {
        // Using random single point crossover
        int CrossoverPoint = WINDOWS_rand() % MaxPortfolioSize;
        for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
            if (Stock < CrossoverPoint) {
                Offspring[0].Portfolio[Stock] = TournamentResult[0].Portfolio[Stock];
                Offspring[1].Portfolio[Stock] = TournamentResult[1].Portfolio[Stock];
            }
            else {
                Offspring[0].Portfolio[Stock] = TournamentResult[1].Portfolio[Stock];
                Offspring[1].Portfolio[Stock] = TournamentResult[0].Portfolio[Stock];
            }
        }
        ReturnAndRiskEvaluation(Offspring[0]);
        ReturnAndRiskEvaluation(Offspring[1]);
    }
    return Offspring;
}

vector<PopulationType> Mutation(vector<PopulationType>& Offspring) {
    vector<PopulationType> MutatedOffspring(Individual);
    for (int IndividualI = 0; IndividualI < Individual; IndividualI++) {
        for (int Stock = 0; Stock < MaxPortfolioSize; Stock++) {
            double Probability = static_cast<double>(WINDOWS_rand()) / static_cast<double>(WINDOWS_RAND_MAX);
            if (Probability < MutationRate) {
                MutatedOffspring[IndividualI].Portfolio[Stock] = abs(1 - Offspring[IndividualI].Portfolio[Stock]);
            }
            else {
                MutatedOffspring[IndividualI].Portfolio[Stock] = Offspring[IndividualI].Portfolio[Stock];
            }
        }
        ReturnAndRiskEvaluation(MutatedOffspring[IndividualI]);
    }
    return MutatedOffspring;
}

vector<PopulationType> MakeNewPopulation(vector<PopulationType>& P_Next) {
    vector<PopulationType> TournamentResult(2);
    vector<PopulationType> Offspring(Individual);
    vector<PopulationType> MutatedOffspring(Individual);
    int OffspringSize = 0;
    while (OffspringSize < Individual) {
        TournamentResult = Selection(P_Next);
        vector<PopulationType> temp = Crossover(TournamentResult, OffspringSize);
        Offspring[OffspringSize] = temp[0];
        Offspring[OffspringSize + 1] = temp[1];
        OffspringSize += 2; // In each iteration, two offsprings will be produced.
    }
    MutatedOffspring = Mutation(Offspring);

    return MutatedOffspring;
}

void NSGA_II_PortfolioOptimization() {
    for (int Experiment = 0; Experiment < MaxExperimentCount; Experiment++) {
        CurrentExperiment = Experiment;
        Initialization();
        while (CurrentGeneration < SetGeneration) {
            InitializeRDataSet();
            NonDominatedSorting(R);
            P_Next.clear();
            int FrontLevel = 0;

            while (P_Next.size() + Front[FrontLevel].Solution.size() < Individual) {  // until the parent population is filled
                CrowdingDistanceAssignment(Front[FrontLevel]); // calculate crowding distance in Fi
                P_Next.insert(P_Next.end(), Front[FrontLevel].Solution.begin(), Front[FrontLevel].Solution.end()); // include ith nondominated front in the parent population
                FrontLevel++; // check the next front for inclusion
            }
            CrowdingDistanceAssignment(Front[FrontLevel]);
            std::sort(Front[FrontLevel].Solution.begin(), Front[FrontLevel].Solution.end(), CrowdedComparisonOperator); // sort in descending order using crowded-comparison operator
            int IndividualI = 0; // Individual in current front level
            while (P_Next.size() < Individual) { // choose the first (N-|P_next|) elements of Fi
                P_Next.push_back(Front[FrontLevel].Solution[IndividualI]);
                IndividualI++;
            }
            Q.clear();
            Q = MakeNewPopulation(P_Next); // make new population Q using P_next;
            CurrentGeneration++;
        }
        UpdateParetoFront(P_Next);
    }
    RecordPop(P_Next);

}

void MainPackage() {
    WINDOWS_srand(114);
    auto start = steady_clock::now();
    GetCSVData();
    SetOutputFileName();
    InitializeParetoRecorder();
    NSGA_II_PortfolioOptimization();
    auto end = steady_clock::now();
    GetExecutionTime(start, end);
    RecordParetoFront();
}

void Execute() {
    // for every Period until End do
    if (SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H" ||
        SlidingWindow == "H2Q" || SlidingWindow == "Q#" || SlidingWindow == "Q2Q" || SlidingWindow == "Y2Q") {
        while (BeginYYYY != EndYYYY || BeginQ != EndQ) {
            MainPackage();
            PeriodIncrementor(SlidingWindow);
        }
    }
    else if (SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
        while (BeginYYYY != EndYYYY || BeginMM != EndMM) {
            MainPackage();
            PeriodIncrementor(SlidingWindow);
        }
    }
    else if (SlidingWindow == "Y2Y") {
        while (BeginYYYY != EndYYYY) {
            MainPackage();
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
        if (SlidingWindow == "H#" || SlidingWindow == "H2H" || SlidingWindow == "Y2H") {
            if (EndQ == 1) {
                EndQ += 2;
            }
            else if (EndQ == 3) {
                EndQ = 1;
                EndYYYY += 1;
            }
        }
        else {
            EndQ += 1;
            if (EndQ > 4) {
                EndQ -= 4;
                EndYYYY += 1;
            }
        }
    }
    else if (SlidingWindow == "H2M" || SlidingWindow == "M#" || SlidingWindow == "M2M" || SlidingWindow == "Q2M" || SlidingWindow == "Y2M") {
        /*
        BeginYYYY = 2023;
        BeginMM =  1;
        EndYYYY = 2023;
        EndMM = 1;
        */
        cout << "BeginYYYY : ";
        cin >> BeginYYYY;
        cout << "BeginMM : ";
        cin >> BeginMM;
        cout << "EndYYYY : ";
        cin >> EndYYYY;
        cout << "EndMM : ";
        cin >> EndMM;
        EndMM += 1;
        if (EndMM > 12) {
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
    StockMarket = 'Z';
    StockMarket = toupper(StockMarket);
    if (StockMarket == 'A') {
        Directory = IN_DJIA;
        OutDirectory = OUT_DJIA;
        Exchange = DJIA;
    }
    else if (StockMarket == 'C') {
        Directory = IN_TSX;
        OutDirectory = OUT_TSX;
        Exchange = TSX;
    }
    else if (StockMarket == 'J') {
        Directory = IN_NIKKEI;
        OutDirectory = OUT_NIKKEI;
        Exchange = NIKKEI;
    }
    else if (StockMarket == 'Z') {
        Directory = IN_USCA;
        OutDirectory = OUT_USCA;
        Exchange = USCA;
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
