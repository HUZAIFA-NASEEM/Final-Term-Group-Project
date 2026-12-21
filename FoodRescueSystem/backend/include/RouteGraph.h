#ifndef ROUTE_GRAPH_H
#define ROUTE_GRAPH_H

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <queue>
#include <string>
#include <utility>
#include <vector>

struct RouteResult {
    bool found = false;
    double distance = 0;
    std::vector<std::string> path;
};

class RouteGraph {
private:
    std::map<std::string, std::vector<std::pair<std::string, double>>> graph;

    void addRoad(const std::string& a, const std::string& b, double km) {
        graph[a].push_back({b, km});
        graph[b].push_back({a, km});
    }

public:
    RouteGraph() {
        addRoad("G-10", "G-9", 2.0);
        addRoad("G-10", "F-10", 3.0);
        addRoad("G-9", "F-8", 4.0);
        addRoad("F-10", "F-8", 2.0);
        addRoad("F-10", "F-6", 3.5);
        addRoad("F-8", "F-6", 2.5);
        addRoad("F-6", "Blue Area", 4.0);
        addRoad("Blue Area", "PIMS", 2.0);
        addRoad("F-8", "PIMS", 5.0);
        addRoad("G-9", "PIMS", 8.0);
    }

    std::vector<std::string> locations() const {
        std::vector<std::string> result;
        for (const auto& item : graph) result.push_back(item.first);
        return result;
    }

    RouteResult shortestPath(const std::string& start, const std::string& destination) const {
        RouteResult result;
        if (!graph.count(start) || !graph.count(destination)) return result;

        using Item = std::pair<double, std::string>;
        std::priority_queue<Item, std::vector<Item>, std::greater<Item>> queue;
        std::map<std::string, double> distance;
        std::map<std::string, std::string> previous;

        for (const auto& item : graph) distance[item.first] = std::numeric_limits<double>::infinity();
        distance[start] = 0;
        queue.push({0, start});

        while (!queue.empty()) {
            auto [cost, node] = queue.top();
            queue.pop();
            if (cost > distance[node]) continue;
            if (node == destination) break;

            for (const auto& edge : graph.at(node)) {
                double nextCost = cost + edge.second;
                if (nextCost < distance[edge.first]) {
                    distance[edge.first] = nextCost;
                    previous[edge.first] = node;
                    queue.push({nextCost, edge.first});
                }
            }
        }

        if (!std::isfinite(distance[destination])) return result;
        result.found = true;
        result.distance = distance[destination];
        std::string current = destination;
        while (current != start) {
            result.path.push_back(current);
            current = previous[current];
        }
        result.path.push_back(start);
        std::reverse(result.path.begin(), result.path.end());
        return result;
    }
};

#endif
