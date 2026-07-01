#include "graph.h"
#include <iostream>
#include <algorithm>
#include <cctype>

static std::string toUpper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::toupper(c); });
    return s;
}

static void printMenu() {
    std::cout << "\n============================================\n";
    std::cout << "        KOLKATA METRO ROUTE PLANNER\n";
    std::cout << "============================================\n";
    std::cout << "1. Find routes between two stations\n";
    std::cout << "2. List all stations (by line)\n";
    std::cout << "3. Exit\n";
    std::cout << "Choose an option: ";
}

int main() {
    Graph graph;
    if (!graph.loadStations("data/stations.txt")) {
        std::cerr << "Failed to load data/stations.txt - run this program from the repo root.\n";
        return 1;
    }
    graph.buildGraph();

    std::cout << "Kolkata Metro network loaded (GREEN, PURPLE, ORANGE, BLUE lines).\n";
    std::cout << "Tip: stations are referred to by their short code, e.g. KESP = Esplanade.\n";
    std::cout << "     Use option 2 to see the full list.\n";

    while (true) {
        printMenu();
        int choice;
        if (!(std::cin >> choice)) break;

        if (choice == 3) {
            std::cout << "Goodbye!\n";
            break;
        } else if (choice == 2) {
            graph.listAllStations();
        } else if (choice == 1) {
            std::string src, dst;
            std::cout << "Enter source station code (e.g. SVSA): ";
            std::cin >> src;
            std::cout << "Enter destination station code (e.g. KKVS): ";
            std::cin >> dst;
            src = toUpper(src);
            dst = toUpper(dst);

            if (!graph.isValidStation(src) || !graph.isValidStation(dst)) {
                std::cout << "One or both station codes are invalid. Use option 2 to see valid codes.\n";
                continue;
            }
            if (src == dst) {
                std::cout << "Source and destination are the same station.\n";
                continue;
            }

            std::cout << "\nFrom: " << graph.getStationName(src) << " (" << src << ")";
            std::cout << "  To: " << graph.getStationName(dst) << " (" << dst << ")\n";

            RouteResult shortest = graph.findShortestRoute(src, dst);
            RouteResult fastest  = graph.findFastestRoute(src, dst);
            RouteResult cheapest = graph.findCheapestRoute(src, dst);

            graph.printRoute(shortest, "SHORTEST ROUTE (fewest stations)");
            graph.printRoute(fastest,  "FASTEST ROUTE (least travel time)");
            graph.printRoute(cheapest, "CHEAPEST ROUTE (lowest fare)");
        } else {
            std::cout << "Invalid option.\n";
        }
    }

    return 0;
}
