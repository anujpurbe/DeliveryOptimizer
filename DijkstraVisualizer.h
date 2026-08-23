#ifndef DIJKSTRAVISUALIZER_H
#define DIJKSTRAVISUALIZER_H

#include "DeliveryData.h"
#include <vector>
#include <string>
#include <set>

enum class DijkstraStepType {
    INIT_SOURCE,
    SELECT_MIN,
    EXAMINE_NEIGHBOR,
    RELAX_EDGE,
    SKIP_STALE,
    MARK_VISITED,
    DONE
};

struct DijkstraStep {
    DijkstraStepType type;
    int currentNode;
    int neighborNode;
    double edgeTravelTime;
    double oldTime;
    double newTime;
    std::vector<double> minTravelTimes;
    std::vector<bool> visited;
    std::vector<int> pqNodeIds;
    std::vector<double> pqTimes;
    std::string description;
};

class DijkstraVisualizer {
public:
    void run(int start, const std::vector<std::vector<Edge>> &graph,
             const std::vector<Node> &nodes);
    const std::vector<DijkstraStep> &getSteps() const;
    const std::vector<double> &getFinalMinTravelTimes() const;
    const std::vector<int> &getFinalPrevious() const;
    int getTotalSteps() const;

private:
    std::vector<DijkstraStep> steps;
    std::vector<double> finalMinTravelTimes;
    std::vector<int> finalPrevious;
};

#endif // DIJKSTRAVISUALIZER_H
