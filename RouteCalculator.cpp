#include "RouteCalculator.h"
#include <climits>
#include <queue>
#include <algorithm>

using namespace std;

void dijkstra(int start, const vector<vector<Edge>> &graph,
              vector<double> &minTravelTime, vector<int> &previous)
{
    int n = graph.size();
    minTravelTime.assign(n, 1e18);
    previous.assign(n, -1);
    minTravelTime[start] = 0.0;

    typedef pair<double, int> pdi;
    priority_queue<pdi, vector<pdi>, greater<pdi>> pq;
    pq.push(pdi(0.0, start));

    while (!pq.empty())
    {
        pdi top = pq.top();
        double d = top.first;
        int u = top.second;
        pq.pop();

        if (d > minTravelTime[u])
            continue;

        for (const Edge &e : graph[u])
        {
            double candidateTime = d + e.travelTimeMinutes;
            if (candidateTime < minTravelTime[e.destination])
            {
                minTravelTime[e.destination] = candidateTime;
                previous[e.destination] = u;
                pq.push(pdi(candidateTime, e.destination));
            }
        }
    }
}

vector<int> reconstructPath(int start, int end, const vector<int> &previous,
                            const vector<Node> & /*nodes*/)
{
    vector<int> path;
    for (int at = end; at != -1; at = previous[at])
    {
        path.push_back(at);
    }
    reverse(path.begin(), path.end());

    if (!path.empty() && path[0] == start)
        return path;

    return {};
}

double calculatePathTime(const vector<int> &path, const vector<vector<Edge>> &graph)
{
    double totalTime = 0.0;
    for (size_t i = 0; i + 1 < path.size(); i++)
    {
        for (const Edge &edge : graph[path[i]])
        {
            if (edge.destination == path[i + 1])
            {
                totalTime += edge.travelTimeMinutes;
                break;
            }
        }
    }
    return totalTime;
}

double calculatePathDistance(const vector<int> &path, const vector<vector<Edge>> &graph)
{
    double totalDist = 0.0;
    for (size_t i = 0; i + 1 < path.size(); i++)
    {
        for (const Edge &edge : graph[path[i]])
        {
            if (edge.destination == path[i + 1])
            {
                totalDist += edge.distanceKm;
                break;
            }
        }
    }
    return totalDist;
}
