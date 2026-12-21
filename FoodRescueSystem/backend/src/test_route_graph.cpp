#include <iostream>
#include "RouteGraph.h"

int main() {
    RouteGraph graph;
    RouteResult route = graph.shortestPath("G-10", "PIMS");
    if (!route.found) {
        std::cout << "Route test failed.\n";
        return 1;
    }
    std::cout << "DIJKSTRA ROUTE TEST\n";
    std::cout << "Distance: " << route.distance << " km\n";
    std::cout << "Path: ";
    for (size_t i = 0; i < route.path.size(); ++i) {
        if (i) std::cout << " -> ";
        std::cout << route.path[i];
    }
    std::cout << "\n";
    RouteResult invalid = graph.shortestPath("Unknown", "PIMS");
    if (invalid.found) return 1;
    std::cout << "Invalid-location test passed.\n";
    return 0;
}
