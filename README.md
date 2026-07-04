# 🌍 **GeoFlow: High-Performance Routing & Spatial Engine**

**GeoFlow** is a full-stack, navigation engine designed to calculate optimal travel routes across massive road networks in real-time. The **entire Map Of India is currently loaded** in GeoFlow.
By implementing contraction hierarchy graph theory algorithms and low-level memory optimizations from scratch, 
**GeoFlow** reduces complex pathfinding queries from standard 5-second computation times down to **1 millisecond**.

---

## **Architecture Overview**

The system is decoupled into a highly resilient **microservice architecture**:
*   **API Gateway (Spring Cloud / NGINX):** Handles **rate limiting**, **JWT authentication**, and secure traffic routing.
*   **User Service (Java Spring Boot):** Manages higher-level **business logic**, **database operations**, and spatial search.
*   **Routing Engine (C++):** The core engine responsible for graph processing and route calculations.
*   **Frontend (Android / Java):** A native mobile application utilizing **MapLibre GL** for real-time vector map rendering.

---

##  **Core Technical Implementations**

### 1. **The Parser & Graph Construction**
To convert raw map data into a navigable graph, a custom parser is used to process massive OpenStreetMap`.pbf` files. 
*   **Node & Edge Extraction:** The parser extracts logical intersections (**nodes**) and road segments (**edges**), filtering for navigable pathways.
*   **Mathematical Foundation:** Edge weights (distances) are calculated using the **Haversine formula** to accurately compute the great-circle distance between two latitude/longitude points on a sphere.
*   **Memory Management:** Loading multi-gigabyte road networks directly into RAM causes severe memory bottlenecks. To solve this,Linux **POSIX `mmap`** calls have been used. This maps the graph data directly into **virtual memory**, allowing the OS to handle caching and enabling **zero-copy, low-overhead data processing**.

### 2. **Contraction Hierarchies (Pre-processing Phase)**
Standard routing algorithms fail under the heavy load of millions of edges. To achieve sub-millisecond latency, **Contraction Hierarchies (CH)** are implemented.
*   **Node Ordering:** Nodes are ranked by "importance" based on heuristics like **edge difference** and uniform spatial distribution.
*   **Contraction & Shortcuts:** The algorithm iterates through nodes from least to most important. When a node is "contracted," it is temporarily removed from the graph. If removing it forces a detour between its neighbors, a **shortcut edge** is added to preserve the shortest path distance. 
*   **Result:** A highly optimized, **augmented graph** where long-distance routes can be traversed using a minimal number of shortcut edges.

### 3. **Bi-Directional Dijkstra (Query Phase)**
With the contracted graph prepared, the actual routing query is executed using a modified **Bi-directional Dijkstra** algorithm.
*   **Upward Search:** The search algorithm runs simultaneously from the **Source node** and the **Target node**. However, it only traverses edges pointing to nodes with a **higher importance rank**.
*   **Meeting Point:** The forward and backward searches eventually intersect at a highly ranked node (often representing a major highway). 
*   **Path Unpacking:** Once the shortest path of shortcuts is found, the engine rapidly **unpacks** those shortcuts back into the original geographic road coordinates to send to the client.

### 4. **Spatial Search Logic (PostgreSQL + PostGIS)**
To allow users to search for destinations intuitively, the system relies on a heavily optimized database layer.
*   **Spatial Indexing:** The database utilizes **PostGIS** to store coordinates as spatial geometries. Spatial indexes (like **GiST**) are applied to allow for near-instantaneous bounding-box queries and **nearest-neighbor lookups**.
*   **Fuzzy Search:** To handle typos and incomplete location names gracefully, PostgreSQL schema is built, allowing the Java User Service to rapidly match user text input to the correct geospatial node.

### 5. **Frontend Route Visualization (MapLibre GL)**
The client-side application is built natively for Android using Java, ensuring the entire tech stack remains cohesive.
*   **Data Ingestion:** The client sends a routing request to the backend and receives a **JSON payload** containing an ordered array of latitude/longitude coordinates representing the path.
*   **GeoJSON Conversion:** The Android app parses these coordinates and constructs a standard **`GeoJSON` Feature Collection** (specifically, a **`LineString` geometry**).
*   **MapLibre Rendering:** Using the **MapLibre GL SDK**, a new **`GeoJsonSource`** is dynamically added to the map's style. A **`LineLayer`** is then attached to this source, styling the route with custom colors, widths, and line-caps (e.g., drawing a smooth blue line over the road network).
*   **Camera Animation:** The map camera automatically calculates a **bounding box** encompassing all coordinates in the route and smoothly animates to fit the entire journey on the user's screen.

---

## **Tech Stack Summary**
*   **Backend Core:** **C++**, **Java**, **Spring Boot**, **Spring Cloud Gateway**
*   **Database:** **PostgreSQL**, **PostGIS**
*   **Systems/OS:** **Linux**, **POSIX API (`mmap`)**
*   **Frontend:** **Android (Java)**, **MapLibre GL SDK**
*   **Mathematics:** **Graph Theory**, **Spherical Trigonometry (Haversine)**, **Markov Chains (in progress)**
