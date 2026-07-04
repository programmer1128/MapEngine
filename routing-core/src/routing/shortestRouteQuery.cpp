/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

#include <iostream>
#include <vector>
#include <queue>
#include <limits>
#include <string>
#include <algorithm>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include<cstdint>

constexpr uint32_t INF = std::numeric_limits<uint32_t>::max();
constexpr uint32_t NO_MIDDLE_NODE = std::numeric_limits<uint32_t>::max();

// Helper structure to handle memory-mapped binary arrays safely
struct MappedArray {
    uint32_t* data = nullptr;
    size_t element_count = 0;
    size_t byte_size = 0;
    int fd = -1;

    void map_file(const std::string& filepath) {
        fd = open(filepath.c_str(), O_RDONLY);
        if (fd < 0) {
            std::cerr << " : Failed to open file " << filepath << "\n";
            exit(1);
        }

        struct stat sb;
        if (fstat(fd, &sb) == -1) {
            std::cerr << " : Failed to get stat for " << filepath << "\n";
            exit(1);
        }

        byte_size = sb.st_size;
        element_count = byte_size / sizeof(uint32_t);

        if (byte_size == 0) {
            std::cerr << " : File is empty " << filepath << "\n";
            exit(1);
        }

        data = reinterpret_cast<uint32_t*>(mmap(nullptr, byte_size, PROT_READ, MAP_SHARED, fd, 0));
        if (data == MAP_FAILED) {
            std::cerr << " : Memory mapping failed for " << filepath << "\n";
            exit(1);
        }
    }

    void unmap() {
        if (data && data != MAP_FAILED) {
            munmap(data, byte_size);
        }
        if (fd >= 0) {
            close(fd);
        }
    }

    // Direct bracket operator access mirroring standard arrays
    inline uint32_t operator[](size_t index) const {
        return data[index];
    }
};

// Container for the  CH binary files
struct CHGraphMmap {
    uint32_t num_nodes;
    
    MappedArray forward_first_out;
    MappedArray forward_head;
    MappedArray forward_weight;
    MappedArray forward_middle;

    MappedArray backward_first_out;
    MappedArray backward_head;
    MappedArray backward_weight;
    MappedArray backward_middle;

    MappedArray node_rank;

    CHGraphMmap(const std::string& dir) {
        forward_first_out.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_forward_first_out.bin");
        forward_head.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_forward_head.bin");
        forward_weight.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_forward_weight.bin");
        forward_middle.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_forward_middle.bin");

        backward_first_out.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_backward_first_out.bin");
        backward_head.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_backward_head.bin");
        backward_weight.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_backward_weight.bin");
        backward_middle.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_backward_middle.bin");

        node_rank.map_file("/home/aritra/map-engine/routing-core/src/contractionHierarchies/augmented_graph/wb_node_rank.bin");

        // The number of physical nodes is equal to the size of the rank array
        num_nodes = node_rank.element_count;
    }

    ~CHGraphMmap() {
        forward_first_out.unmap();
        forward_head.unmap();
        forward_weight.unmap();
        forward_middle.unmap();
        backward_first_out.unmap();
        backward_head.unmap();
        backward_weight.unmap();
        backward_middle.unmap();
        node_rank.unmap();
    }
};

// Priority Queue Node
struct PQNode 
{
    uint32_t id;
    uint32_t dist;
    bool operator>(const PQNode& other) const { return dist > other.dist; }
};

// Search Tracking Struct for the Bidirectional passes
struct PathTracker {
    uint32_t parent = INF;
    uint32_t edge_index = INF; // Index in the head array to track shortcuts
};

class CHQueryEngine {
private:
    const CHGraphMmap& graph;
    
    // Auxiliary search states reused across queries to eliminate continuous heap reallocations
    std::vector<uint32_t> dist_f, dist_b;
    std::vector<PathTracker> parent_f, parent_b;
    std::vector<uint32_t> visited_nodes;

     // Recursive resolution of shortcut edges using the middle_node array
     void unpack_shortcut(uint32_t u, uint32_t v, uint32_t edge_idx, bool is_forward, std::vector<uint32_t>& path) {
    
    // 1. Get the middle node
    uint32_t mid = is_forward ? graph.forward_middle[edge_idx] : graph.backward_middle[edge_idx];

     //If mid is INF, this is a physical street andstop recursion. 
     if (mid == INF) 
     {
         return; 
     }

     //left child of mid
     uint32_t left_idx = INF;
     for (uint32_t i = graph.backward_first_out[mid]; i < graph.backward_first_out[mid + 1]; ++i) 
     {
         if (graph.backward_head[i] == u) 
         { 
             left_idx = i; 
             break; 
         }
     }

     //right child of mib forward graph
     uint32_t right_idx = INF;
     for (uint32_t i = graph.forward_first_out[mid]; i < graph.forward_first_out[mid + 1]; ++i) 
     {
         if (graph.forward_head[i] == v) 
         { 
             right_idx = i; 
             break; 
         }
     }

     // If either child is missing, the CH graph is not correct Exit cleanly, do not segfault.
     if (left_idx == INF || right_idx == INF) 
     {
         std::cerr << "bad path" << mid << "\n";
         exit(1);
     }


     // Left half was found in the backward graph so is_forward  is false
     unpack_shortcut(u, mid, left_idx, false, path);
    
     // Add the middle intersection to our final route
     path.push_back(mid);
    
     // Right half was found in the forward graph so is_forward is be true
     unpack_shortcut(mid, v, right_idx, true, path);
}

public:
     CHQueryEngine(const CHGraphMmap& g) : graph(g) 
     {
         dist_f.assign(graph.num_nodes, INF);
         dist_b.assign(graph.num_nodes, INF);
        
         // Explicitly set the default parent to INF so it does not default to Node 0
         parent_f.assign(graph.num_nodes, {INF, INF});
         parent_b.assign(graph.num_nodes, {INF, INF});
     }

     uint32_t compute_route(uint32_t source, uint32_t target, std::vector<uint32_t>& full_route) 
     {
        
         if (source >= graph.num_nodes || target >= graph.num_nodes) 
         {
             std::cerr << " Node ID out of bounds Graph has " 
                  << graph.num_nodes << " nodes.\n";
             return INF;
         }
         
         full_route.clear();



         if (source == target) 
         {
             full_route.push_back(source);
             return 0;
         }

         // Fast clearing of prior search parameters
         for (uint32_t node : visited_nodes) 
         {
             dist_f[node] = INF;
             dist_b[node] = INF;
         }
         visited_nodes.clear();

         std::priority_queue<PQNode, std::vector<PQNode>, std::greater<PQNode>> pq_f;
         std::priority_queue<PQNode, std::vector<PQNode>, std::greater<PQNode>> pq_b;

         dist_f[source] = 0;
         dist_b[target] = 0;
         pq_f.push({source, 0});
         pq_b.push({target, 0});
         visited_nodes.push_back(source);
         visited_nodes.push_back(target);

         uint32_t best_estimate = INF;
         uint32_t meeting_node = INF;

         uint32_t source_rank = graph.node_rank[source];
         uint32_t target_rank = graph.node_rank[target];


        

         int loop_counter = 0;
         // Process search frontiers
         while (!pq_f.empty() || !pq_b.empty()) 
         {
             // Forward Search Step
             if (!pq_f.empty()) 
             {
                 //std::cout<<"hello\n";
                 PQNode curr = pq_f.top();
                 pq_f.pop();

                 if (curr.dist > dist_f[curr.id]) 
                 {
                     //std::cout<<"skipping\n";
                     continue;
                 }

                 if (loop_counter == 1) std::cout << "Forward popping source node: " << curr.id << "\n";

                 if (curr.dist <= best_estimate) 
                 {
                     uint32_t u = curr.id;
                     uint32_t u_rank = graph.node_rank[u];
                     uint32_t start_edge = graph.forward_first_out[u];
                     uint32_t end_edge = graph.forward_first_out[u + 1];

                     if (loop_counter == 1) std::cout << "Forward expanding edges: " << start_edge << " to " << end_edge << "\n";

                     for (uint32_t i = start_edge; i < end_edge; ++i) 
                     {
                         uint32_t v = graph.forward_head[i];

                         if (v >= graph.num_nodes) 
                         {
                             exit(1); 
                         }

                         //CH Restriction only climb upward in rank
                         if (graph.node_rank[v] <= u_rank) 
                         {
                             continue;
                         }

                         uint32_t w = graph.forward_weight[i];
                         if (dist_f[u] + w < dist_f[v]) 
                         {
                             dist_f[v] = dist_f[u] + w;
                             parent_f[v] = {u, i};
                             if (dist_b[v] != INF && dist_f[v] + dist_b[v] < best_estimate) 
                             {
                                 best_estimate = dist_f[v] + dist_b[v];
                                 meeting_node = v;
                             }
                             pq_f.push({v, dist_f[v]});
                             visited_nodes.push_back(v);
                         }
                     }
                 }
             }

             // Backward Search Step
             if (!pq_b.empty()) 
             {
                 PQNode curr = pq_b.top();
                 pq_b.pop();

                 if (curr.dist > dist_b[curr.id])
                 {
                     //std::cout<<"skipping\n";
                     continue;
                 } 

                 if (curr.dist <= best_estimate) 
                 {
                     uint32_t v = curr.id;
                     uint32_t v_rank = graph.node_rank[v];
                     uint32_t start_edge = graph.backward_first_out[v];
                     uint32_t end_edge = graph.backward_first_out[v + 1];

                     for (uint32_t i = start_edge; i < end_edge; ++i) 
                     {
                         uint32_t u = graph.backward_head[i];
                         // Strict CH Restriction: Only climb upward in rank

                         if (u >= graph.num_nodes) 
                         {
                             exit(1); 
                         }

                         if (graph.node_rank[u] <= v_rank) continue;
 
                         uint32_t w = graph.backward_weight[i];
                         if (dist_b[v] + w < dist_b[u]) 
                         {
                             dist_b[u] = dist_b[v] + w;
                             parent_b[u] = {v, i};
                             if (dist_f[u] != INF && dist_f[u] + dist_b[u] < best_estimate) 
                             {
                                 best_estimate = dist_f[u] + dist_b[u];
                                 meeting_node = u;
                             }
                             pq_b.push({u, dist_b[u]});
                             visited_nodes.push_back(u);
                         }
                     }
                 }
             }
            
         }

         std::cout << "dijkstra doen\n";
         if (best_estimate == INF) return INF;

         // Path Unpacking Segment
         std::vector<uint32_t> forward_segments;
         uint32_t curr = meeting_node;
        

         while (curr != source) 
         {
             uint32_t p = parent_f[curr].parent;
             uint32_t idx = parent_f[curr].edge_index;
            

             std::vector<uint32_t> local_unpacked;
             unpack_shortcut(p, curr, idx, true, local_unpacked);
             
             // Move backward up the chain
             curr = p;
         }

         std::reverse(forward_segments.begin(), forward_segments.end());
         full_route.push_back(source);
         full_route.insert(full_route.end(), forward_segments.begin(), forward_segments.end());

         // Resolve structural shortcuts within the backward search space
         curr = meeting_node;
         while (curr != target) 
         {
             uint32_t next_node = parent_b[curr].parent;
             uint32_t idx = parent_b[curr].edge_index;
             std::vector<uint32_t> local_unpacked;
             unpack_shortcut(curr, next_node, idx, false, local_unpacked);
            
             full_route.insert(full_route.end(), local_unpacked.begin(), local_unpacked.end());
             curr = next_node;
         }

         return best_estimate;
     }
};




int main() {
    std::cout << "Initializing Memory-Mapped Routing Engine...\n";
    CHGraphMmap graph("wb_");

    CHQueryEngine engine(graph);
    

    // Example coordinates query mapping to node indexes
    uint32_t start_node =896186; 
    uint32_t end_node = 795763;

    std::vector<uint32_t> path;
    uint32_t cost = engine.compute_route(start_node, end_node, path);

    if (cost == INF) {
        std::cout << "No route exists between node " << start_node << " and " << end_node << "\n";
    } else {
        std::cout << "Route computed in milliseconds!\n";
        std::cout << "Total Spatial Travel Weight: " << cost << "\n";
        std::cout << "Total Unpacked Nodes for UI Layer: " << path.size() << "\n";
        std::cout << "Sample Pathway Sequence: ";
        for (size_t i = 0; i < path.size(); ++i) 
        {
            std::cout << path[i] << " ";
        }
        std::cout << "Total" << path.size() << " nodes]\n";
    }

    return 0;
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
