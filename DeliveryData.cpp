#include "DeliveryData.h"
#include <vector>

using namespace std;

const char *roadConditionName(RoadCondition rc)
{
    switch (rc)
    {
    case RoadCondition::MAIN_ROAD:  return "Main Road";
    case RoadCondition::URBAN:      return "Urban";
    case RoadCondition::CONGESTED:  return "Congested";
    case RoadCondition::LOCAL:      return "Local";
    default:                        return "Unknown";
    }
}

void initializeDeliveryNetwork(vector<Node> &nodes, vector<vector<Edge>> &graph)
{
    nodes = {
        {0,  "Pallavaram Logistics Hub", NodeType::Warehouse,      0.0, 0.0},
        {1,  "Guindy",                   NodeType::Junction,       0.0, 0.0},
        {2,  "Chrompet",                 NodeType::Junction,       0.0, 0.0},
        {3,  "St. Thomas Mount",         NodeType::Junction,       0.0, 0.0},
        {4,  "Porur",                    NodeType::Junction,       0.0, 0.0},
        {5,  "Koyambedu",               NodeType::Junction,       0.0, 0.0},
        {6,  "Meenambakkam",            NodeType::Junction,       0.0, 0.0},
        {7,  "Ambattur Industrial Estate", NodeType::Junction,     0.0, 0.0},
        {8,  "Vadapalani",              NodeType::Junction,       0.0, 0.0},
        {9,  "Anna Nagar",              NodeType::Junction,       0.0, 0.0},
        {10, "Velachery",               NodeType::Junction,       0.0, 0.0},
        {11, "Tambaram",                NodeType::Junction,       0.0, 0.0},
        {12, "Adyar",                   NodeType::Junction,       0.0, 0.0},
        {13, "Perungudi",               NodeType::Junction,       0.0, 0.0},
        {14, "Mylapore",                NodeType::DeliveryPoint,  0.0, 0.0},
        {15, "T Nagar",                 NodeType::DeliveryPoint,  0.0, 0.0},
        {16, "Nanganallur",             NodeType::DeliveryPoint,  0.0, 0.0},
        {17, "Besant Nagar",            NodeType::DeliveryPoint,  0.0, 0.0},
        {18, "Avadi",                   NodeType::DeliveryPoint,  0.0, 0.0},
        {19, "Red Hills",               NodeType::DeliveryPoint,  0.0, 0.0},
        {20, "Sholinganallur",          NodeType::DeliveryPoint,  0.0, 0.0},
        {21, "Thoraipakkam",            NodeType::DeliveryPoint,  0.0, 0.0}
    };

    int n = nodes.size();
    graph.resize(n);

    // Travel time is computed from distance and speed:
    // travelTimeMinutes = (distanceKm / averageSpeedKmph) * 60
    // Speed varies by road condition to demonstrate Dijkstra optimizing
    // fastest delivery time rather than shortest physical distance.
    auto addEdge = [&](int from, int to, double distKm, double speedKmph, RoadCondition cond)
    {
        double timeMin = (distKm / speedKmph) * 60.0;
        graph[from].push_back({to, distKm, speedKmph, timeMin, cond});
        graph[to].push_back({from, distKm, speedKmph, timeMin, cond});
    };

    // Pallavaram -> Guindy
    addEdge(0, 1, 2.1, 30.0, RoadCondition::URBAN);
    // Pallavaram -> Porur
    addEdge(0, 4, 3.0, 36.0, RoadCondition::MAIN_ROAD);
    // Pallavaram -> Koyambedu
    addEdge(0, 5, 2.4, 38.0, RoadCondition::MAIN_ROAD);
    // Guindy -> St. Thomas Mount (congested — makes this path slower despite moderate distance)
    addEdge(1, 3, 4.0, 15.0, RoadCondition::CONGESTED);
    // Guindy -> Vadapalani
    addEdge(1, 8, 3.2, 30.0, RoadCondition::URBAN);
    // Guindy -> Koyambedu
    addEdge(1, 5, 1.6, 40.0, RoadCondition::MAIN_ROAD);
    // Porur -> Chrompet
    addEdge(4, 2, 2.6, 32.0, RoadCondition::URBAN);
    // Porur -> Ambattur
    addEdge(4, 7, 3.8, 30.0, RoadCondition::URBAN);
    // Koyambedu -> Meenambakkam
    addEdge(5, 6, 2.0, 22.0, RoadCondition::CONGESTED);
    // Koyambedu -> Vadapalani
    addEdge(5, 8, 1.5, 38.0, RoadCondition::MAIN_ROAD);
    // St. Thomas Mount -> Vadapalani
    addEdge(3, 8, 2.6, 30.0, RoadCondition::URBAN);
    // St. Thomas Mount -> Mylapore
    addEdge(3, 14, 1.2, 25.0, RoadCondition::LOCAL);
    // St. Thomas Mount -> Anna Nagar
    addEdge(3, 9, 2.5, 20.0, RoadCondition::CONGESTED);
    // Vadapalani -> Mylapore (congested — longer time despite direct connection)
    addEdge(8, 14, 5.0, 18.0, RoadCondition::CONGESTED);
    // Vadapalani -> T Nagar
    addEdge(8, 15, 2.0, 22.0, RoadCondition::CONGESTED);
    // Meenambakkam -> Nanganallur
    addEdge(6, 16, 3.5, 28.0, RoadCondition::URBAN);
    // Meenambakkam -> Tambaram
    addEdge(6, 11, 2.5, 35.0, RoadCondition::MAIN_ROAD);
    // Chrompet -> Besant Nagar
    addEdge(2, 17, 2.8, 30.0, RoadCondition::URBAN);
    // Chrompet -> Adyar
    addEdge(2, 12, 3.0, 22.0, RoadCondition::CONGESTED);
    // Ambattur -> Avadi
    addEdge(7, 18, 4.5, 38.0, RoadCondition::MAIN_ROAD);
    // Ambattur -> Velachery (congested — shorter but slower)
    addEdge(7, 10, 2.0, 18.0, RoadCondition::CONGESTED);
    // Anna Nagar -> Red Hills
    addEdge(9, 19, 2.2, 36.0, RoadCondition::MAIN_ROAD);
    // Anna Nagar -> Tambaram
    addEdge(9, 11, 3.0, 28.0, RoadCondition::URBAN);
    // Velachery -> Sholinganallur
    addEdge(10, 20, 2.6, 30.0, RoadCondition::URBAN);
    // Velachery -> Adyar
    addEdge(10, 12, 2.5, 28.0, RoadCondition::LOCAL);
    // Tambaram -> Perungudi
    addEdge(11, 13, 3.5, 36.0, RoadCondition::MAIN_ROAD);
    // Perungudi -> Thoraipakkam
    addEdge(13, 21, 2.0, 26.0, RoadCondition::LOCAL);
    // Adyar -> Thoraipakkam
    addEdge(12, 21, 4.8, 20.0, RoadCondition::CONGESTED);
    // Adyar -> Besant Nagar
    addEdge(12, 17, 2.1, 35.0, RoadCondition::MAIN_ROAD);
}
