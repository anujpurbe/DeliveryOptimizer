# Shortest-Route Delivery Optimizer

## Project Overview

A **C++ / Qt desktop application** built as a Data Structures & Algorithms (DSA) project. It models a delivery road network as a **weighted graph** and uses **Dijkstra's Algorithm** with a **Min-Heap / Priority Queue** to find the **fastest route** from a warehouse to selected delivery points.

> The optimization criterion is **minimum total travel time** — not physical distance.

The application includes a step-by-step algorithm visualization, playback controls, a results dashboard, and a DSA learning section.

---

## Problem Statement

> A delivery service needs to compute the fastest route between a warehouse and multiple delivery points on a road network with varying travel times. Design a system that finds the optimal route efficiently.

---

## Objective

Find the fastest route from the warehouse to each selected delivery point by **minimizing total travel time**.

The road network is represented as a weighted graph where every edge has a **non-negative travel-time weight**, which makes Dijkstra's Algorithm directly applicable.

---

## Core DSA Concepts

| Concept | Role in This Project |
|---|---|
| Weighted Graph | Road network: nodes are locations, edges are road segments |
| Adjacency List | `vector<vector<Edge>>` storage of the graph |
| Dijkstra's Algorithm | Computes minimum travel time from the warehouse to all nodes |
| Min-Heap / Priority Queue | `std::priority_queue` with `greater<>` — always picks the smallest known travel time |
| Edge Relaxation | Updates a neighbor's best travel time when a shorter route is found |
| Predecessor Array | Stores each node's best previous node |
| Path Reconstruction | Traces the predecessor array back from a destination to build the route |

---

## How the System Works

```text
Road Network (simulated)
      ↓
Weighted Graph
      ↓
Adjacency List
      ↓
Travel Time as Edge Weight
      ↓
Dijkstra + Min-Heap
      ↓
Minimum Total Travel Time
      ↓
Fastest Route
      ↓
Display Route, Travel Time and Distance
```

Each road stores a distance and an assumed average speed. From these, an estimated travel time is computed and used as the edge weight. Dijkstra then propagates best-known travel times outward from the warehouse until every destination is finalized. Final displayed values are summed **per edge along the chosen route**:

- **Total Travel Time** = sum of the travel times of all edges in the selected route
- **Total Distance** = sum of the distances of those same edges

The route itself is selected purely by travel time; distance is supporting information shown alongside it.

---

## Travel-Time Model

Travel time is derived per edge from physical distance and an assumed average speed:

```text
Travel Time (minutes) = (Distance (km) / Average Speed (km/h)) × 60
```

**Example**

```text
Distance      = 3 km
Average Speed = 30 km/h
Travel Time   = (3 / 30) × 60 = 6 minutes
```

- **Distance** represents the physical road length.
- **Average Speed** is an assumed value based on road condition.
- **Travel Time** is the resulting estimate and becomes the edge weight.
- Different roads carry different assumed speeds, so a shorter road can be slower than a longer one.

These are simulated estimates — not live traffic data.

---

## Distance vs Travel Time

| Value | Meaning | Used by Dijkstra? |
|---|---|---|
| Distance | Physical road length (km) | No |
| Average Speed | Assumed speed for the road | No |
| Travel Time | Estimated minutes to traverse the road | **Yes** |

Dijkstra selects routes by **total travel time**. Physical distance is calculated separately afterward and displayed as supporting information.

---

## Network Data

- **Warehouse:** Pallavaram Logistics Hub (source node)
- **Delivery Points (8):** Mylapore, T Nagar, Nanganallur, Besant Nagar, Avadi, Red Hills, Sholinganallur, Thoraipakkam
- **Junctions (13):** intermediate intersections such as Guindy, Vadapalani, Adyar, Perungudi, Koyambedu
- **Road Segments:** 29 bidirectional edges (58 directed arcs)

Every edge satisfies `travelTime = (distanceKm / speedKmph) × 60`.

---

## Features

- Warehouse display and multiple delivery-point selection (8 locations)
- Two dedicated tabs: **Optimize** shows the clean road network; **Results** explains the algorithm
- Selected delivery points highlighted with amber rings on the map
- Weighted road network with per-edge travel-time weights
- Dijkstra shortest-path calculation using a Min-Heap priority queue
- Step-by-step Dijkstra visualization (optional toggle) on a large dedicated graph in the Results tab
- Results tab opens automatically when *Optimize Routes* is clicked
- Play / Pause / Step / Restart playback controls under the graph
- Adjustable playback speed (Slow / Normal / Fast) — changes timing only, never the algorithm
- Live algorithm state panel (step, current node, checking, candidate time, status)
- Graph legend placed as a strip below the graph (never covers nodes or labels)
- Route highlighting on both maps after optimization
- Final route results appear automatically below the visualization when Dijkstra completes
- Dynamic *Minimum Travel Times* table generated from the actual run
- Travel-time and distance display for every route
- DSA learning section explaining the concepts used

All graph time labels use minutes (`4.2 min`), and the objective is always labeled *Minimum Travel Time*. No live traffic, GPS, real-time navigation, Google Maps, or external routing APIs are used.

---

## Dijkstra Algorithm

As implemented in `RouteCalculator.cpp`:

1. Start from the warehouse.
2. Set the warehouse travel time to `0`.
3. Set every other node's travel time to infinity (`1e18` sentinel).
4. Push the source into the min-heap.
5. Extract the node with the **smallest known travel time**.
6. Skip stale heap entries whose recorded time exceeds the current best.
7. For each neighboring road, compute the **candidate travel time**: `best[current] + edge.travelTimeMinutes`.
8. If the candidate is smaller than the neighbor's best, **relax the edge**: update the best time and record the **predecessor**.
9. Repeat until the heap is empty.
10. Reconstruct any route by tracing `previous[]` from the destination back to the warehouse.

### Min-Heap / Priority Queue

A binary min-heap (`std::priority_queue<std::pair<double,int>, std::vector<...>, std::greater<...>>`) efficiently retrieves the unprocessed node with the smallest known travel time, which keeps Dijkstra fast on sparse graphs.

---

## Visualization

The UI separates two concerns into two tabs sharing the same underlying graph data:

- **Optimize tab** — a clean road map: warehouse, junctions, delivery points (amber-ringed when selected), roads and names. No algorithm internals are drawn here. After an optimization it keeps showing the final routes on top of the clean network.
- **Results tab** — opens automatically when *Optimize Routes* is clicked. It shows the Dijkstra teaching graph (temporary times, `INF`, visited states), playback controls, a legend strip below the graph, a live algorithm-step panel, and — once the animation completes — the final route results below.

When enabled, the application records the algorithm's internal states and plays them back step-by-step:

```text
DijkstraVisualizer
      ↓
DijkstraStep        (recorded algorithm states)
      ↓
VisualizationState
      ↓
DeliveryMapView     (Qt Graphics rendering)
      ↓
Rendered Frame
```

Recorded step types:

| Step Type | Meaning |
|---|---|
| `INIT_SOURCE` | Warehouse initialized with time 0 |
| `SELECT_MIN` | Node with smallest known travel time selected |
| `EXAMINE_NEIGHBOR` | Neighbor road being inspected |
| `RELAX_EDGE` | Shorter route found — best time updated |
| `SKIP_STALE` | Outdated priority-queue entry ignored |
| `MARK_VISITED` | Node finalized |
| `DONE` | Algorithm complete |

**Graph legend** (strip below the Results graph)

| Color | Meaning |
|---|---|
| Blue | Current node |
| Orange | Node being examined |
| Gray | Visited / finalized node |
| Red | Recently relaxed edge |
| Green | Final optimal route |

Edge labels on the Dijkstra graph show **travel time in minutes** (e.g. `4.2 min`), never physical distance; unreached nodes display `INF`.

---

## Architecture

```text
main.cpp
    ↓
DeliveryPlannerWindow          (main window, tabs, sidebar, playback logic)
    ├── DeliveryData           → graph / road network definition
    ├── RouteCalculator        → Dijkstra + min-heap + path reconstruction
    ├── DijkstraVisualizer     → records algorithm states for playback
    ├── Visualization          → HTML generation for results & step info
    └── DeliveryMapView ×2     → clean Optimize map + Results Dijkstra graph

Theme.h                        → shared dark-theme color constants
```

---

## Complexity

With `V` nodes and `E` edges, using an adjacency list and a binary min-heap:

| Metric | Complexity |
|---|---|
| Time | O((V + E) log V) |
| Space | O(V + E) |

For this network: V = 22, E = 29 (58 directed arcs).

---

## Project Structure

```text
├── main.cpp                     Application entry point
├── DeliveryOptimizer.pro        Qt project file (qmake)
├── Theme.h                      Dark-theme color system
├── DeliveryData.h / .cpp        Nodes, edges, simulated Chennai network
├── RouteCalculator.h / .cpp     Dijkstra, path reconstruction, path sums
├── DijkstraVisualizer.h / .cpp  Step recording for visualization
├── Visualization.h / .cpp       HTML generators (results / step info)
├── DeliveryMapView.h / .cpp     QGraphicsView graph rendering
├── DeliveryPlannerWindow.h/.cpp Main window and UI orchestration
└── README.md
```

---

## Build and Run

**Requirements:** Qt 6.x (Qt Widgets), C++17 compiler, qmake.

### Qt Creator

1. Open `DeliveryOptimizer.pro` in Qt Creator.
2. Select a Qt 6 kit.
3. Build (Ctrl+B).
4. Run (Ctrl+R).

### Command Line

```bash
qmake DeliveryOptimizer.pro
make
./DeliveryOptimizer
```

### Linux Users

This project is built and tested on Windows. To run on Linux, use one of the following:

- **VirtualBox:** Install Windows in a VirtualBox VM, then follow the Windows deployment instructions in `DEPLOY-WINDOWS.md`.
- **Docker:** Use a Windows container or Wine-based image to run the compiled executable.

---

## License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for details.

**Copyright © 2026 Anuj Purbe.** All rights reserved.

---

## Simulation Disclaimer

This project uses a **simulated academic road network**. Travel times are estimated from road distances and assumed average speeds by road condition. The application does **not** use live traffic, GPS data, Google Maps, or external routing APIs. It is a DSA demonstration rather than a real-world navigation system.
