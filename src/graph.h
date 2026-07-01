#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <vector>
#include <unordered_map>

// One resolved route (shortest / fastest / cheapest) ready to print.
struct RouteResult {
    bool found = false;
    std::vector<std::string> stationCodes;   // ordered path, one entry per station visited
    std::vector<std::string> linesUsed;      // line travelled on each edge (size = stationCodes.size()-1)
    int totalFareRs   = 0;
    int totalTimeMin  = 0;
    int totalStops    = 0;                   // number of edges / stations passed through
    int interchanges  = 0;                   // number of line changes
};

class Graph {
public:
    Graph();

    // Load station/line/sequence data from stations.txt
    bool loadStations(const std::string& filename);

    // Build internal adjacency structures. Call once, after loadStations().
    void buildGraph();

    // The three route types requested.
    RouteResult findShortestRoute(const std::string& src, const std::string& dst) const; // min stations travelled
    RouteResult findFastestRoute(const std::string& src, const std::string& dst)  const; // min travel time
    RouteResult findCheapestRoute(const std::string& src, const std::string& dst) const; // min fare

    bool isValidStation(const std::string& code) const;
    std::string getStationName(const std::string& code) const;

    // Utility for the CLI - print every station grouped by line.
    void listAllStations() const;

    // Pretty-print a RouteResult to stdout.
    void printRoute(const RouteResult& r, const std::string& title) const;

private:
    struct PhysEdge {   // an edge between two physically adjacent stations
        std::string to;
        std::string line;
    };
    struct FareEdge {   // a direct priced connection taken straight from a fare table
        std::string to;
        int fare;
        std::string line;
    };

    // Timing model constants (minutes). Real timetable not published in the
    // fare charts supplied, so these are reasonable, documented estimates:
    // ~3 min average run time between adjacent stations, ~7 min to walk
    // across a platform / level and board a train on another line.
    static const int TIME_PER_HOP = 3;
    static const int INTERCHANGE_PENALTY = 7;

    std::unordered_map<std::string, std::string> stationNames;                 // code -> name
    std::unordered_map<std::string, std::vector<std::string>> lineOrder;       // line -> ordered codes
    std::unordered_map<std::string, std::vector<std::string>> stationLines;    // code -> lines it sits on

    std::unordered_map<std::string, std::vector<PhysEdge>> adjacency;          // physical topology
    std::unordered_map<std::string, std::vector<FareEdge>> fareAdj;            // priced connections

    void addFareTable(const std::vector<std::string>& codes,
                       const std::vector<std::vector<int>>& matrix,
                       const std::string& line);
    void addBridgeFare(const std::string& a, const std::string& b, int fare, const std::string& line);

    int directFare(const std::string& a, const std::string& b) const;
    std::vector<std::string> expandSegment(const std::string& a, const std::string& b, const std::string& line) const;
    int fareForPhysicalPath(const std::vector<std::string>& codes, const std::vector<std::string>& lines) const;
};

#endif // GRAPH_H
