#include <string>
#include <vector>

using namespace std;

// Input file parameters
const string IN_DJIA    = "";
const string IN_TSX     = "";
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
ofstream debugstream;

// Record the number of days
int DynamicPeriod;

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
