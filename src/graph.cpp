#include "graph.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <queue>
#include <algorithm>
#include <climits>

Graph::Graph() {}

// ---------------------------------------------------------------------------
// Loading
// ---------------------------------------------------------------------------

bool Graph::loadStations(const std::string& filename) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::cerr << "ERROR: could not open " << filename << "\n";
        return false;
    }

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::stringstream ss(line);
        std::string code, name, lineName, seqStr;
        if (!std::getline(ss, code, ',')) continue;
        if (!std::getline(ss, name, ',')) continue;
        if (!std::getline(ss, lineName, ',')) continue;
        if (!std::getline(ss, seqStr, ',')) continue;

        stationNames[code] = name;                // duplicates just overwrite w/ same name, harmless
        stationLines[code].push_back(lineName);
        lineOrder[lineName].push_back(code);       // rows are already written in sequence order
    }
    return true;
}

// ---------------------------------------------------------------------------
// Fare tables (transcribed directly from the official fare charts supplied)
// ---------------------------------------------------------------------------

void Graph::addFareTable(const std::vector<std::string>& codes,
                          const std::vector<std::vector<int>>& matrix,
                          const std::string& lineName) {
    size_t n = codes.size();
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            if (i == j) continue;
            fareAdj[codes[i]].push_back({codes[j], matrix[i][j], lineName});
        }
    }
}

void Graph::addBridgeFare(const std::string& a, const std::string& b, int fare, const std::string& line) {
    fareAdj[a].push_back({b, fare, line});
    fareAdj[b].push_back({a, fare, line});
}

void Graph::buildGraph() {
    // ---- physical adjacency: connect consecutive stations on each line ----
    for (auto& kv : lineOrder) {
        const std::string& lineName = kv.first;
        const std::vector<std::string>& codes = kv.second;
        for (size_t i = 0; i + 1 < codes.size(); ++i) {
            adjacency[codes[i]].push_back({codes[i + 1], lineName});
            adjacency[codes[i + 1]].push_back({codes[i], lineName});
        }
    }

    // ---- GREEN LINE, table 1 (Salt Lake Sector V ... Sealdah) ----
    {
        std::vector<std::string> c = {"SVSA","KESA","CPSA","CCSC","BCSD","SSSA","PBGB","SDHM"};
        std::vector<std::vector<int>> m = {
            {0, 5,10,10,10,10,20,20},
            {5, 0, 5, 5,10,10,20,20},
            {10,5, 0, 5,10,10,10,20},
            {10,5, 5, 0, 5,10,10,20},
            {10,10,10,5, 0, 5,10,10},
            {10,10,10,10,5, 0, 5,10},
            {20,20,10,10,10,5, 0,10},
            {20,20,20,20,10,10,10,0}
        };
        addFareTable(c, m, "GREEN");
    }

    // ---- GREEN LINE, table 2 (Howrah Maidan ... Esplanade) ----
    {
        std::vector<std::string> c = {"HWMM","HWHM","MKNA","KESP"};
        std::vector<std::vector<int>> m = {
            {0, 5,10,10},
            {5, 0,10,10},
            {10,10,0, 5},
            {10,10,5, 0}
        };
        addFareTable(c, m, "GREEN");
    }

    // Bridge between the two GREEN fare tables: Esplanade <-> Sealdah are
    // physically adjacent but no direct fare is published for that pair in
    // the two source tables. Estimated at the minimum (single-hop) tier,
    // matching every other adjacent-station fare in the chart.
    addBridgeFare("KESP", "SDHM", 5, "GREEN");

    // ---- PURPLE LINE (Joka ... Majerhat) ----
    {
        std::vector<std::string> c = {"KJKA","KTKP","KSKB","KBCR","KBBR","KTRT","KMJH"};
        std::vector<std::vector<int>> m = {
            {0, 5,10,10,20,20,20},
            {5, 0, 5,10,10,20,20},
            {10,5, 0, 5,10,10,20},
            {10,10,5, 0, 5,10,10},
            {20,10,10,5, 0, 5,10},
            {20,20,10,10,5, 0, 5},
            {20,20,20,10,10,5, 0}
        };
        addFareTable(c, m, "PURPLE");
    }

    // ---- ORANGE LINE (Kavi Subhash ... Hemanta Mukhopadhyay) ----
    {
        std::vector<std::string> c = {"KKVS","KSJR","KJNN","KKSK","KHMD"};
        std::vector<std::vector<int>> m = {
            {0, 5,10,10,20},
            {5, 0, 5,10,10},
            {10,5, 0, 5,10},
            {10,10,5, 0, 5},
            {20,10,10,5, 0}
        };
        addFareTable(c, m, "ORANGE");
    }

    // ---- BLUE LINE (Dakshineswar ... Kavi Subhash) ----
    {
        std::vector<std::string> c = {
            "KDSW","KBAR","KNAP","KDMI","KBEL","KSHY","KSHO","KGPK","KMHR","KCEN",
            "KCWC","KESP","KPSK","KMDI","KRSD","KNBN","KJPK","KKHG","KRSB","KMUK",
            "KNTJ","KMSN","KGTN","KKNZ","KSKD","KKVS"
        };
        std::vector<std::vector<int>> m = {
            {0, 5,10,15,15,20,20,20,20,20,20,20,20,20,20,20,20,25,25,25,25,25,25,25,25,25},
            {5, 0,10,10,15,15,15,20,20,20,20,20,20,20,20,20,20,20,20,25,25,25,25,25,25,25},
            {10,10,0,10,10,15,15,15,15,15,20,20,20,20,20,20,20,20,20,20,25,25,25,25,25,25},
            {15,10,10,0,10,10,10,15,15,15,15,15,15,20,20,20,20,20,20,20,20,20,25,25,25,25},
            {15,15,10,10,0, 5,10,10,10,15,15,15,15,15,15,20,20,20,20,20,20,20,20,25,25,25},
            {20,15,15,10,5, 0, 5, 5,10,10,10,15,15,15,15,15,15,20,20,20,20,20,20,20,20,25},
            {20,15,15,10,10,5, 0, 5, 5,10,10,10,10,15,15,15,15,15,20,20,20,20,20,20,20,25},
            {20,20,15,15,10,5, 5, 0, 5, 5,10,10,10,10,15,15,15,15,15,20,20,20,20,20,20,20},
            {20,20,15,15,10,10,5, 5, 0, 5, 5,10,10,10,10,15,15,15,15,15,20,20,20,20,20,20},
            {20,20,15,15,15,10,10,5, 5, 0, 5, 5,10,10,10,10,15,15,15,15,20,20,20,20,20,20},
            {20,20,20,15,15,10,10,10,5, 5, 0, 5, 5,10,10,10,15,15,15,15,20,20,20,20,20,20},
            {20,20,20,15,15,15,10,10,10,5, 5, 0, 5, 5,10,10,10,15,15,15,15,20,20,20,20,20},
            {20,20,20,15,15,15,10,10,10,10,5, 5, 0, 5, 5,10,10,10,15,15,15,20,20,20,20,20},
            {20,20,20,20,15,15,15,10,10,10,10,5, 5, 0, 5, 5,10,10,10,15,15,15,20,20,20,20},
            {20,20,20,20,15,15,15,15,10,10,10,10,5, 5, 0, 5, 5,10,10,15,15,15,15,20,20,20},
            {20,20,20,20,20,15,15,15,15,10,10,10,10,5, 5, 0, 5, 5,10,10,15,15,15,20,20,20},
            {20,20,20,20,20,15,15,15,15,15,15,10,10,10,5, 5, 0, 5, 5,10,15,15,15,15,20,20},
            {25,20,20,20,20,20,15,15,15,15,15,15,10,10,10,5, 5, 0, 5,10,10,15,15,15,15,20},
            {25,20,20,20,20,20,20,15,15,15,15,15,15,10,10,10,5, 5, 0, 5,10,10,15,15,15,20},
            {25,25,20,20,20,20,20,20,15,15,15,15,15,15,15,10,10,10,5, 0, 5,10,10,15,15,15},
            {25,25,25,20,20,20,20,20,20,20,20,15,15,15,15,15,15,10,10,5, 0, 5,10,10,15,15},
            {25,25,25,20,20,20,20,20,20,20,20,20,20,15,15,15,15,15,10,10,5, 0, 5,10,10,15},
            {25,25,25,25,20,20,20,20,20,20,20,20,20,20,15,15,15,15,15,10,10,5, 0, 5,10,10},
            {25,25,25,25,25,20,20,20,20,20,20,20,20,20,20,20,15,15,15,15,10,10,5, 0, 5,10},
            {25,25,25,25,25,20,20,20,20,20,20,20,20,20,20,20,20,15,15,15,15,10,10,5, 0, 5},
            {25,25,25,25,25,25,25,20,20,20,20,20,20,20,20,20,20,20,20,15,15,15,10,10,5, 0}
        };
        addFareTable(c, m, "BLUE");
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

bool Graph::isValidStation(const std::string& code) const {
    return stationNames.find(code) != stationNames.end();
}

std::string Graph::getStationName(const std::string& code) const {
    auto it = stationNames.find(code);
    return it == stationNames.end() ? "" : it->second;
}

int Graph::directFare(const std::string& a, const std::string& b) const {
    if (a == b) return 0;
    auto it = fareAdj.find(a);
    if (it == fareAdj.end()) return -1;
    for (auto& e : it->second) {
        if (e.to == b) return e.fare;
    }
    return -1;
}

// Given two stations that sit on the same line, return the full list of
// physical stations between them (inclusive), so a "one fare-table hop"
// can still be displayed as the real sequence of stations it passes through.
std::vector<std::string> Graph::expandSegment(const std::string& a, const std::string& b, const std::string& line) const {
    std::vector<std::string> result;
    auto it = lineOrder.find(line);
    if (it == lineOrder.end()) { result = {a, b}; return result; }
    const std::vector<std::string>& codes = it->second;
    int ia = -1, ib = -1;
    for (size_t i = 0; i < codes.size(); ++i) {
        if (codes[i] == a) ia = (int)i;
        if (codes[i] == b) ib = (int)i;
    }
    if (ia == -1 || ib == -1) { result = {a, b}; return result; }
    if (ia <= ib) {
        for (int i = ia; i <= ib; ++i) result.push_back(codes[i]);
    } else {
        for (int i = ia; i >= ib; --i) result.push_back(codes[i]);
    }
    return result;
}

// Sum the fare of a physical (station-by-station) path by grouping it into
// contiguous same-line segments and computing each segment's real fare via
// a small Dijkstra restricted to that line's fare edges. Fares are NOT
// simply additive hop-by-hop in general, and a single line's published fare
// data can be split across more than one table (e.g. GREEN has one table
// for SVSA..SDHM and another for HWMM..KESP, joined by a bridge edge) -
// the restricted Dijkstra correctly chains through any such bridge.
int Graph::fareForPhysicalPath(const std::vector<std::string>& codes, const std::vector<std::string>& lines) const {
    if (codes.empty()) return 0;
    int total = 0;
    size_t i = 0;
    while (i < lines.size()) {
        size_t j = i;
        while (j < lines.size() && lines[j] == lines[i]) ++j; // [i, j) is one same-line run
        const std::string& line = lines[i];
        const std::string& from = codes[i];
        const std::string& to = codes[j];

        // Small Dijkstra restricted to edges of this one line.
        std::unordered_map<std::string, int> dist;
        std::priority_queue<std::pair<int,std::string>, std::vector<std::pair<int,std::string>>, std::greater<std::pair<int,std::string>>> pq;
        dist[from] = 0;
        pq.push(std::make_pair(0, from));
        while (!pq.empty()) {
            std::pair<int,std::string> top = pq.top(); pq.pop();
            int d = top.first;
            const std::string& cur = top.second;
            if (dist.count(cur) && d > dist[cur]) continue;
            if (cur == to) break;
            auto it = fareAdj.find(cur);
            if (it == fareAdj.end()) continue;
            for (auto& e : it->second) {
                if (e.line != line) continue;
                int nd = d + e.fare;
                if (!dist.count(e.to) || nd < dist[e.to]) {
                    dist[e.to] = nd;
                    pq.push(std::make_pair(nd, e.to));
                }
            }
        }
        total += dist.count(to) ? dist[to] : 0;
        i = j;
    }
    return total;
}

// ---------------------------------------------------------------------------
// Route 1: SHORTEST (fewest stations travelled through) - plain BFS
// ---------------------------------------------------------------------------

RouteResult Graph::findShortestRoute(const std::string& src, const std::string& dst) const {
    RouteResult res;
    if (!isValidStation(src) || !isValidStation(dst)) return res;
    if (src == dst) { res.found = true; res.stationCodes = {src}; return res; }

    std::unordered_map<std::string, std::string> parent, parentLine;
    std::unordered_map<std::string, bool> visited;
    std::queue<std::string> q;
    q.push(src);
    visited[src] = true;

    while (!q.empty()) {
        std::string cur = q.front(); q.pop();
        if (cur == dst) break;
        auto it = adjacency.find(cur);
        if (it == adjacency.end()) continue;
        for (auto& e : it->second) {
            if (!visited[e.to]) {
                visited[e.to] = true;
                parent[e.to] = cur;
                parentLine[e.to] = e.line;
                q.push(e.to);
            }
        }
    }

    if (!visited[dst]) return res; // unreachable

    std::vector<std::string> path, lines;
    std::string cur = dst;
    while (cur != src) {
        path.push_back(cur);
        lines.push_back(parentLine[cur]);
        cur = parent[cur];
    }
    path.push_back(src);
    std::reverse(path.begin(), path.end());
    std::reverse(lines.begin(), lines.end());

    res.found = true;
    res.stationCodes = path;
    res.linesUsed = lines;
    res.totalStops = (int)path.size() - 1;
    for (size_t i = 1; i < lines.size(); ++i) if (lines[i] != lines[i - 1]) res.interchanges++;
    res.totalTimeMin = res.totalStops * TIME_PER_HOP + res.interchanges * INTERCHANGE_PENALTY;
    res.totalFareRs = fareForPhysicalPath(path, lines);
    return res;
}

// ---------------------------------------------------------------------------
// Route 2: FASTEST (minimum travel time, penalising line changes)
// State = (station, current line). Dijkstra over the expanded graph.
// ---------------------------------------------------------------------------

RouteResult Graph::findFastestRoute(const std::string& src, const std::string& dst) const {
    RouteResult res;
    if (!isValidStation(src) || !isValidStation(dst)) return res;
    if (src == dst) { res.found = true; res.stationCodes = {src}; return res; }

    auto key = [](const std::string& c, const std::string& l) { return c + "#" + l; };

    std::unordered_map<std::string, int> dist;
    std::unordered_map<std::string, std::string> parentKey; // key -> parent key
    std::unordered_map<std::string, bool> isSwitch;         // key -> was this edge a line switch?

    using PQItem = std::pair<int, std::string>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;

    auto slIt = stationLines.find(src);
    if (slIt == stationLines.end()) return res;
    for (auto& l : slIt->second) {
        std::string k = key(src, l);
        dist[k] = 0;
        pq.push({0, k});
    }

    std::string endKey;
    while (!pq.empty()) {
        PQItem top = pq.top(); pq.pop();
        int d = top.first;
        std::string k = top.second;
        if (dist.count(k) && d > dist[k]) continue;

        size_t pos = k.find('#');
        std::string code = k.substr(0, pos);
        std::string line = k.substr(pos + 1);

        if (code == dst) { endKey = k; break; }

        auto adjIt = adjacency.find(code);
        if (adjIt != adjacency.end()) {
            for (auto& e : adjIt->second) {
                if (e.line != line) continue; // travel edges stay on the same line
                std::string nk = key(e.to, line);
                int nd = d + TIME_PER_HOP;
                if (!dist.count(nk) || nd < dist[nk]) {
                    dist[nk] = nd; parentKey[nk] = k; isSwitch[nk] = false;
                    pq.push({nd, nk});
                }
            }
        }
        auto lsIt = stationLines.find(code);
        if (lsIt != stationLines.end()) {
            for (auto& l2 : lsIt->second) {
                if (l2 == line) continue; // interchange edges hop to another line, same station
                std::string nk = key(code, l2);
                int nd = d + INTERCHANGE_PENALTY;
                if (!dist.count(nk) || nd < dist[nk]) {
                    dist[nk] = nd; parentKey[nk] = k; isSwitch[nk] = true;
                    pq.push({nd, nk});
                }
            }
        }
    }

    if (endKey.empty()) return res; // unreachable

    // Walk back through expanded-node keys, collapsing "switch" steps
    // (same station, different line) so the printed path has no duplicates.
    std::vector<std::string> keys;
    std::string cur = endKey;
    while (true) {
        keys.push_back(cur);
        auto it = parentKey.find(cur);
        if (it == parentKey.end()) break;
        cur = it->second;
    }
    std::reverse(keys.begin(), keys.end());

    std::vector<std::string> path, lines;
    for (auto& k : keys) {
        size_t pos = k.find('#');
        std::string code = k.substr(0, pos);
        std::string line = k.substr(pos + 1);
        if (path.empty() || path.back() != code) {
            path.push_back(code);
        }
        lines.push_back(line);
    }
    // lines currently has one entry per key (including the very first);
    // we need one entry per EDGE of the final (deduped) path, in order.
    std::vector<std::string> edgeLines;
    for (size_t i = 1; i < keys.size(); ++i) {
        if (!isSwitch[keys[i]]) {
            size_t pos = keys[i].find('#');
            edgeLines.push_back(keys[i].substr(pos + 1));
        }
    }

    res.found = true;
    res.stationCodes = path;
    res.linesUsed = edgeLines;
    res.totalTimeMin = dist[endKey];
    res.totalStops = (int)path.size() - 1;
    for (size_t i = 1; i < edgeLines.size(); ++i) if (edgeLines[i] != edgeLines[i - 1]) res.interchanges++;
    res.totalFareRs = fareForPhysicalPath(path, edgeLines);
    return res;
}

// ---------------------------------------------------------------------------
// Route 3: CHEAPEST (minimum fare) - Dijkstra over the priced fare graph,
// then each priced "hop" (which can span many physical stations) is
// expanded back out to the real station-by-station sequence for display.
// ---------------------------------------------------------------------------

RouteResult Graph::findCheapestRoute(const std::string& src, const std::string& dst) const {
    RouteResult res;
    if (!isValidStation(src) || !isValidStation(dst)) return res;
    if (src == dst) { res.found = true; res.stationCodes = {src}; return res; }

    std::unordered_map<std::string, int> dist;
    std::unordered_map<std::string, std::string> parent;
    std::unordered_map<std::string, std::string> parentLine;

    using PQItem = std::pair<int, std::string>;
    std::priority_queue<PQItem, std::vector<PQItem>, std::greater<PQItem>> pq;
    dist[src] = 0;
    pq.push({0, src});

    while (!pq.empty()) {
        PQItem top = pq.top(); pq.pop();
        int d = top.first;
        std::string cur = top.second;
        if (dist.count(cur) && d > dist[cur]) continue;
        if (cur == dst) break;
        auto it = fareAdj.find(cur);
        if (it == fareAdj.end()) continue;
        for (auto& e : it->second) {
            int nd = d + e.fare;
            if (!dist.count(e.to) || nd < dist[e.to]) {
                dist[e.to] = nd;
                parent[e.to] = cur;
                parentLine[e.to] = e.line;
                pq.push({nd, e.to});
            }
        }
    }

    if (!dist.count(dst)) return res;

    // Reconstruct the sequence of priced hops, cheapest-first order reversed.
    std::vector<std::string> hopStations; // e.g. [dst, ..., src] before reverse
    std::vector<std::string> hopLines;
    std::string cur = dst;
    while (cur != src) {
        hopStations.push_back(cur);
        hopLines.push_back(parentLine[cur]);
        cur = parent[cur];
    }
    hopStations.push_back(src);
    std::reverse(hopStations.begin(), hopStations.end());
    std::reverse(hopLines.begin(), hopLines.end());

    // Expand each priced hop into the real physical station sequence.
    // edgeLine[k] = line used for the edge fullPath[k] -> fullPath[k+1].
    std::vector<std::string> fullPath;
    std::vector<std::string> edgeLine;
    for (size_t i = 0; i + 1 < hopStations.size(); ++i) {
        std::vector<std::string> seg = expandSegment(hopStations[i], hopStations[i + 1], hopLines[i]);
        size_t startIdx = fullPath.empty() ? 0 : 1; // avoid duplicating the joint station
        for (size_t s = startIdx; s < seg.size(); ++s) {
            fullPath.push_back(seg[s]);
            edgeLine.push_back(hopLines[i]); // edge leading into this station
        }
    }
    // The very first push above (start of the first segment) has no
    // preceding station, so it doesn't represent a real edge - drop it.
    if (!edgeLine.empty()) edgeLine.erase(edgeLine.begin());
    std::vector<std::string>& fullLines = edgeLine;

    res.found = true;
    res.stationCodes = fullPath;
    res.linesUsed = fullLines;
    res.totalFareRs = dist[dst];
    res.totalStops = (int)fullPath.size() - 1;
    for (size_t i = 1; i < fullLines.size(); ++i) if (fullLines[i] != fullLines[i - 1]) res.interchanges++;
    res.totalTimeMin = res.totalStops * TIME_PER_HOP + res.interchanges * INTERCHANGE_PENALTY;
    return res;
}

// ---------------------------------------------------------------------------
// Display helpers
// ---------------------------------------------------------------------------

void Graph::listAllStations() const {
    for (auto& kv : lineOrder) {
        std::cout << "\n== " << kv.first << " LINE ==\n";
        for (auto& code : kv.second) {
            std::cout << "  " << code << "  -  " << getStationName(code) << "\n";
        }
    }
}

void Graph::printRoute(const RouteResult& r, const std::string& title) const {
    std::cout << "\n--- " << title << " ---\n";
    if (!r.found) {
        std::cout << "No route found.\n";
        return;
    }
    for (size_t i = 0; i < r.stationCodes.size(); ++i) {
        std::cout << getStationName(r.stationCodes[i]) << " (" << r.stationCodes[i] << ")";
        if (i + 1 < r.stationCodes.size()) {
            std::cout << "  --[" << (i < r.linesUsed.size() ? r.linesUsed[i] : "?") << "]-->  ";
        }
    }
    std::cout << "\n";
    std::cout << "Stations travelled : " << r.totalStops << "\n";
    std::cout << "Interchanges        : " << r.interchanges << "\n";
    std::cout << "Estimated time      : " << r.totalTimeMin << " min\n";
    std::cout << "Fare                : Rs " << r.totalFareRs << "\n";
}
