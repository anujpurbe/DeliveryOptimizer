#ifndef VISUALIZATION_H
#define VISUALIZATION_H

#include "DeliveryData.h"
#include <vector>
#include <QString>

struct DeliveryResult
{
    int nodeId;
    std::vector<int> path;
    double travelTimeMinutes;
    double distanceKm;
};

// Multi-destination results HTML for the route details panel.
// minTravelTimes/selectedIds drive the dynamic "Minimum Travel Times" table;
// values must come from the real Dijkstra run, never hardcoded.
QString getDeliveryResultsHTML(const std::vector<DeliveryResult> &results,
                               const std::vector<Node> &nodes,
                               int warehouseId,
                               const std::vector<double> &minTravelTimes = {},
                               const std::vector<int> &selectedIds = {});

// Single route explanation HTML (shown when clicking a route)
QString getRouteExplanationHTML(const DeliveryResult &result,
                                const std::vector<Node> &nodes,
                                const std::vector<std::vector<Edge>> &graph,
                                int warehouseId);

// Step info HTML for visualization panel
QString getStepInfoHTML(int currentStep, int totalSteps,
                        const std::string &description,
                        const std::vector<double> &minTravelTimes,
                        const std::vector<Node> &nodes,
                        const std::vector<int> &pqNodeIds,
                        const std::vector<double> &pqTimes,
                        const std::vector<bool> &visited);

#endif // VISUALIZATION_H
