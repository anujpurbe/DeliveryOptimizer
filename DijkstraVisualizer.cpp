#include "DijkstraVisualizer.h"
#include <climits>
#include <queue>
#include <algorithm>
#include <sstream>
#include <iomanip>

using namespace std;

static string fmt(double v)
{
    ostringstream oss;
    oss << fixed << setprecision(1) << v;
    return oss.str();
}

void DijkstraVisualizer::run(int start, const vector<vector<Edge>> &graph,
                             const vector<Node> &nodes)
{
    steps.clear();
    int n = graph.size();
    finalMinTravelTimes.assign(n, 1e18);
    finalPrevious.assign(n, -1);
    finalMinTravelTimes[start] = 0.0;

    vector<bool> visited(n, false);

    typedef pair<double, int> pdi;
    priority_queue<pdi, vector<pdi>, greater<pdi>> pq;
    pq.push(pdi(0.0, start));

    // Record initialization
    {
        DijkstraStep step;
        step.type = DijkstraStepType::INIT_SOURCE;
        step.currentNode = start;
        step.neighborNode = -1;
        step.edgeTravelTime = 0.0;
        step.oldTime = 1e18;
        step.newTime = 0.0;
        step.minTravelTimes = finalMinTravelTimes;
        step.visited = visited;
        step.description = "Initialize: Set travel time to warehouse (node 0) = 0 min, all others = INF";
        steps.push_back(step);
    }

    while (!pq.empty())
    {
        pdi top = pq.top();
        double d = top.first;
        int u = top.second;
        pq.pop();

        // Record PQ snapshot before processing
        vector<int> pqIds;
        vector<double> pqTimesSnap;
        {
            priority_queue<pdi, vector<pdi>, greater<pdi>> copy = pq;
            while (!copy.empty())
            {
                pqTimesSnap.push_back(copy.top().first);
                pqIds.push_back(copy.top().second);
                copy.pop();
            }
        }

        if (d > finalMinTravelTimes[u])
        {
            DijkstraStep step;
            step.type = DijkstraStepType::SKIP_STALE;
            step.currentNode = u;
            step.neighborNode = -1;
            step.edgeTravelTime = 0.0;
            step.oldTime = finalMinTravelTimes[u];
            step.newTime = d;
            step.minTravelTimes = finalMinTravelTimes;
            step.visited = visited;
            step.pqNodeIds = pqIds;
            step.pqTimes = pqTimesSnap;

            ostringstream oss;
            oss << "Skip stale entry for " << nodes[u].name
                << " (queued time=" << fmt(d) << " min > current=" << fmt(finalMinTravelTimes[u]) << " min)";
            step.description = oss.str();
            steps.push_back(step);
            continue;
        }

        // Record selecting min node
        {
            DijkstraStep step;
            step.type = DijkstraStepType::SELECT_MIN;
            step.currentNode = u;
            step.neighborNode = -1;
            step.edgeTravelTime = 0.0;
            step.oldTime = finalMinTravelTimes[u];
            step.newTime = finalMinTravelTimes[u];
            step.minTravelTimes = finalMinTravelTimes;
            step.visited = visited;
            step.pqNodeIds = pqIds;
            step.pqTimes = pqTimesSnap;

            ostringstream oss;
            oss << "Select unvisited node with minimum travel time: " << nodes[u].name
                << " (time=" << fmt(finalMinTravelTimes[u]) << " min)";
            step.description = oss.str();
            steps.push_back(step);
        }

        // Mark visited
        visited[u] = true;
        {
            DijkstraStep step;
            step.type = DijkstraStepType::MARK_VISITED;
            step.currentNode = u;
            step.neighborNode = -1;
            step.edgeTravelTime = 0.0;
            step.oldTime = finalMinTravelTimes[u];
            step.newTime = finalMinTravelTimes[u];
            step.minTravelTimes = finalMinTravelTimes;
            step.visited = visited;
            step.pqNodeIds = pqIds;
            step.pqTimes = pqTimesSnap;

            ostringstream oss;
            oss << "Mark " << nodes[u].name << " as visited/finalized";
            step.description = oss.str();
            steps.push_back(step);
        }

        // Examine neighbors
        for (const Edge &e : graph[u])
        {
            int v = e.destination;
            double w = e.travelTimeMinutes;

            // Record examining neighbor
            {
                DijkstraStep step;
                step.type = DijkstraStepType::EXAMINE_NEIGHBOR;
                step.currentNode = u;
                step.neighborNode = v;
                step.edgeTravelTime = w;
                step.oldTime = finalMinTravelTimes[v];
                step.newTime = finalMinTravelTimes[u] + w;
                step.minTravelTimes = finalMinTravelTimes;
                step.visited = visited;
                step.pqNodeIds = pqIds;
                step.pqTimes = pqTimesSnap;

                ostringstream oss;
                oss << "Examine " << nodes[u].name << " -> " << nodes[v].name
                    << " (edge time=" << fmt(w) << " min, "
                    << "candidate=" << fmt(finalMinTravelTimes[u] + w)
                    << " min vs current=" << fmt(finalMinTravelTimes[v]) << " min)";
                step.description = oss.str();
                steps.push_back(step);
            }

            double candidateTime = finalMinTravelTimes[u] + w;
            if (candidateTime < finalMinTravelTimes[v])
            {
                double oldT = finalMinTravelTimes[v];
                finalMinTravelTimes[v] = candidateTime;
                finalPrevious[v] = u;
                pq.push(pdi(candidateTime, v));

                // Record relaxation
                {
                    DijkstraStep step;
                    step.type = DijkstraStepType::RELAX_EDGE;
                    step.currentNode = u;
                    step.neighborNode = v;
                    step.edgeTravelTime = w;
                    step.oldTime = oldT;
                    step.newTime = candidateTime;
                    step.minTravelTimes = finalMinTravelTimes;
                    step.visited = visited;

                    vector<int> pqIds2;
                    vector<double> pqTimes2;
                    {
                        priority_queue<pdi, vector<pdi>, greater<pdi>> copy = pq;
                        while (!copy.empty())
                        {
                            pqTimes2.push_back(copy.top().first);
                            pqIds2.push_back(copy.top().second);
                            copy.pop();
                        }
                    }
                    step.pqNodeIds = pqIds2;
                    step.pqTimes = pqTimes2;

                    ostringstream oss;
                    oss << "Relax " << nodes[u].name << " -> " << nodes[v].name
                        << ": " << fmt(oldT) << " -> " << fmt(candidateTime)
                        << " min (shorter travel-time path found!)";
                    step.description = oss.str();
                    steps.push_back(step);
                }
            }
        }
    }

    // Record completion
    {
        DijkstraStep step;
        step.type = DijkstraStepType::DONE;
        step.currentNode = -1;
        step.neighborNode = -1;
        step.edgeTravelTime = 0.0;
        step.oldTime = 0.0;
        step.newTime = 0.0;
        step.minTravelTimes = finalMinTravelTimes;
        step.visited = visited;
        step.description = "Dijkstra complete. All reachable nodes finalized.";
        steps.push_back(step);
    }
}

const vector<DijkstraStep> &DijkstraVisualizer::getSteps() const
{
    return steps;
}

const vector<double> &DijkstraVisualizer::getFinalMinTravelTimes() const
{
    return finalMinTravelTimes;
}

const vector<int> &DijkstraVisualizer::getFinalPrevious() const
{
    return finalPrevious;
}

int DijkstraVisualizer::getTotalSteps() const
{
    return static_cast<int>(steps.size());
}
