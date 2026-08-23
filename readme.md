# Shortest-Route Delivery Optimizer

## Project Overview

A C++/Qt desktop application that models a delivery road network as a weighted graph and uses Dijkstra's algorithm to find the fastest route based on travel time.

## Project Statement

"A delivery service needs to compute the fastest route between a warehouse and multiple delivery points on a road network with varying travel times. Design a system that finds the optimal route efficiently."

## Core Concepts

- Graph (weighted, undirected)
- Weighted adjacency list
- Dijkstra's shortest-path algorithm
- Min-Heap / Priority Queue
- Path reconstruction
- Algorithm visualization

## Optimization Criterion

**Travel time is used as the edge weight, so Dijkstra minimizes total travel time.**

Dijkstra finds the route with the minimum total travel time from the warehouse to each delivery point. Physical distance is calculated separately and displayed as supporting information.

## Distance vs Travel Time

- **Distance** = physical road length in kilometers
- **Travel time** = estimated time to traverse that edge in minutes
- Dijkstra optimizes **travel time**, not distance
- Route distance is calculated separately after Dijkstra finds the optimal path

## Travel-Time Model

Travel times are simulated estimates based on road distance and varying assumed vehicle speeds/road conditions.

**Formula:**
```
Travel Time (minutes) = (Distance (km) / Average Speed (km/h)) × 60
```

Different roads use different assumed speeds based on road condition:

| Road Condition | Speed Range |
|----------------|-------------|
| Main Road | 35 - 40 km/h |
| Urban | 28 - 35 km/h |
| Congested | 15 - 25 km/h |
| Local | 20 - 30 km/h |

**This is a simulated academic road network and does not represent live traffic or real-time navigation data.**

## Features

- Warehouse selection/display
- Multiple delivery point selection (8 delivery points)
- Dijkstra fastest-route optimization
- Min-Heap / Priority Queue implementation
- Step-by-step Dijkstra visualization
- Play / Pause / Step / Restart controls
- Playback speed control (Slow / Normal / Fast)
- Real-time algorithm state display (current node, checking node, travel times)
- Progress bar during visualization
- Route highlighting on graph
- Travel time and distance results
- DSA learning section with 9 educational sections
- Data/simulation transparency disclosure
- Automatic Results tab after visualization completes

## Architecture

```
main.cpp
    ↓
DeliveryPlannerWindow
    │
    ├── DeliveryData
    │       └── Graph/network data (22 nodes, 29 edges)
    │
    ├── RouteCalculator
    │       └── Dijkstra's algorithm (Min Heap / Priority Queue)
    │
    ├── DijkstraVisualizer
    │       └── Records algorithm states for step-by-step playback
    │
    ├── Visualization
    │       └── HTML generators for step info, results, explanations
    │
    └── DeliveryMapView
            └── Renders graph and visualization frames
```

## How It Works

```
Road Network (Chennai simulation)
    ↓
Weighted Graph (adjacency list)
    ↓
Travel Time as Edge Weight
    ↓
Dijkstra's Algorithm (min-heap priority queue)
    ↓
Minimum Total Travel Time routes
    ↓
Path Reconstruction (predecessor array)
    ↓
Display Time + Distance for each delivery point
```

## Complexity

| Metric | Value |
|--------|-------|
| Time | O((V + E) log V) |
| Space | O(V + E) |

Where V = 22 nodes, E = 29 edges (58 directed).

## Build and Run

### Prerequisites
- Qt 6.x (tested with Qt 6.10.3)
- MinGW 64-bit compiler (or compatible C++17 compiler)
- qmake

### Build Steps

1. Open `DeliveryOptimizer.pro` in Qt Creator
2. Select your kit (Qt 6 + MinGW 64-bit)
3. Click Build (or press Ctrl+B)
4. Click Run (or press Ctrl+R)

### Command Line Build
```bash
qmake DeliveryOptimizer.pro
make
./DeliveryOptimizer
```

## Project Structure

| File | Responsibility |
|------|----------------|
| `main.cpp` | Application entry point |
| `DeliveryPlannerWindow.h/.cpp` | Main window, UI layout, user interaction |
| `DeliveryData.h/.cpp` | Graph data, node/edge definitions, Chennai network |
| `RouteCalculator.h/.cpp` | Dijkstra's algorithm implementation |
| `DijkstraVisualizer.h/.cpp` | Step-by-step algorithm recording |
| `Visualization.h/.cpp` | HTML generation for results and step info |
| `DeliveryMapView.h/.cpp` | Graph rendering and visualization |
| `DeliveryOptimizer.pro` | Qt project file |

## Graph Data

- **Warehouse:** Pallavaram Logistics Hub
- **Delivery Points:** 8 locations (Mylapore, Nanganallur, Avadi, T Nagar, Sholinganallur, Red Hills, Perungudi, Thoraipakkam)
- **Junctions:** 13 intermediate locations
- **Edges:** 29 bidirectional road segments with varying travel times
- **Edge validation:** All edges verified — travelTime = (distanceKm / speedKmph) × 60
