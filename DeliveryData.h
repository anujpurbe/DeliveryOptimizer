#ifndef DELIVERYDATA_H
#define DELIVERYDATA_H

#include <string>
#include <vector>

enum class NodeType { Warehouse, Junction, DeliveryPoint };

enum class RoadCondition { MAIN_ROAD, URBAN, CONGESTED, LOCAL };

const char *roadConditionName(RoadCondition rc);

struct Node
{
    int id;
    std::string name;
    NodeType type;
    double x;
    double y;
};

struct Edge
{
    int destination;
    double distanceKm;
    double averageSpeedKmph;
    double travelTimeMinutes;
    RoadCondition roadCondition;
};

void initializeDeliveryNetwork(std::vector<Node> &nodes, std::vector<std::vector<Edge>> &graph);

#endif // DELIVERYDATA_H
