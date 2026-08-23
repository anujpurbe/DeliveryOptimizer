#ifndef ROUTECALCULATOR_H
#define ROUTECALCULATOR_H

#include "DeliveryData.h"
#include <vector>

// Dijkstra's algorithm — finds minimum total travel time from source.
// Edge weights are travelTimeMinutes (double).
// Returns minTravelTime[i] = minimum travel time from start to node i.
void dijkstra(int start, const std::vector<std::vector<Edge>> &graph,
              std::vector<double> &minTravelTime, std::vector<int> &previous);

// Reconstruct path from previous[] array
std::vector<int> reconstructPath(int start, int end, const std::vector<int> &previous,
                                 const std::vector<Node> &nodes);

// Sum travelTimeMinutes for each edge on the reconstructed path
double calculatePathTime(const std::vector<int> &path, const std::vector<std::vector<Edge>> &graph);

// Sum distanceKm for each edge on the reconstructed path
double calculatePathDistance(const std::vector<int> &path, const std::vector<std::vector<Edge>> &graph);

#endif // ROUTECALCULATOR_H
