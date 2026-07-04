/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

#include "ContractionHierarchyPreprocessor.hpp"
#include <iostream>

CHPreprocessor::CHPreprocessor(uint32_t nodes, AdjacencyGraph& g) 
    : num_nodes(nodes), graph(g),final_ch_graph(nodes), current_search_id(0) 
{
     is_contracted.assign(num_nodes, false);
     node_level.assign(num_nodes, 0);
     contracted_neighbors.assign(num_nodes, 0);
    
     //mem allocated before to prevent ram thrashing
     final_node_ranks.assign(num_nodes, 0);
     witness_distances.assign(num_nodes, std::numeric_limits<uint32_t>::max());
     witness_search_ids.assign(num_nodes, 0);
}

void CHPreprocessor::reset_witness_distances() 
{ 
     current_search_id++; 
}

uint32_t CHPreprocessor::get_dist(uint32_t node) 
{
     if (witness_search_ids[node] != current_search_id) 
     {  
         return std::numeric_limits<uint32_t>::max();
     }
     return witness_distances[node];
}

void CHPreprocessor::set_dist(uint32_t node, uint32_t dist) 
{
     witness_search_ids[node] = current_search_id;
     witness_distances[node] = dist;
}

std::vector<Edge> CHPreprocessor::get_uncontracted_incoming(uint32_t v) 
{
     std::vector<Edge> incoming;
     for (const auto& edge : graph.backward[v]) 
     {
         if (!is_contracted[edge.target]) incoming.push_back(edge);
     }
     return incoming;
}

std::vector<Edge> CHPreprocessor::get_uncontracted_outgoing(uint32_t v) 
{
     std::vector<Edge> outgoing;
     for (const auto& edge : graph.forward[v]) 
     {
         if (!is_contracted[edge.target]) 
         { 
             outgoing.push_back(edge);
         }
     }
     return outgoing;
}



std::vector<ProposedShortcut> CHPreprocessor::find_shortcuts(uint32_t v, uint32_t& search_space) 
{
     std::vector<ProposedShortcut> shortcuts;
    
     auto incoming = get_uncontracted_incoming(v);
     auto outgoing = get_uncontracted_outgoing(v);

     for (const auto& in_edge : incoming) 
     {
         uint32_t u = in_edge.target;
         uint32_t dist_u_to_v = in_edge.weight;

         uint32_t max_witness_limit = 0;
         for (const auto& out_edge : outgoing) 
         {
             max_witness_limit = std::max(max_witness_limit, dist_u_to_v + out_edge.weight);
         }

         // Localized Dijkstra
         reset_witness_distances();
         std::priority_queue<std::pair<uint32_t, uint32_t>, 
                            std::vector<std::pair<uint32_t, uint32_t>>, 
                            std::greater<std::pair<uint32_t, uint32_t>>> witness_pq;

         set_dist(u, 0);
         witness_pq.push({0, u});

         while (!witness_pq.empty()) 
         {
             auto [current_dist, current_node] = witness_pq.top();
             witness_pq.pop();

             search_space++;
             if (current_dist > max_witness_limit) break; 
             if (current_dist > get_dist(current_node)) continue;

             for (const auto& out_edge : graph.forward[current_node]) 
             {
                 uint32_t neighbor = out_edge.target;
                 uint32_t travel_time = out_edge.weight;

                 if (neighbor == v || is_contracted[neighbor]) continue;
 
                 if (current_dist + travel_time < get_dist(neighbor)) 
                 {
                     set_dist(neighbor, current_dist + travel_time);
                     witness_pq.push({get_dist(neighbor), neighbor});
                 }
             }
         }

         // Evaluate and storeshortcuts
         for (const auto& out_edge : outgoing) 
         {
             uint32_t w = out_edge.target;
             uint32_t path_through_v = dist_u_to_v + out_edge.weight;

             if (get_dist(w) > path_through_v) 
             {
                 shortcuts.push_back({u, w, path_through_v});
             }
         }
     }
     return shortcuts;
}

//witness searcch for determining if shortcut to be added ot not
int32_t CHPreprocessor::simulate_contraction(uint32_t v, uint32_t& search_space) 
{
     // no of shortcuts for the Geisberger formula
     std::vector<ProposedShortcut> required_shortcuts = find_shortcuts(v, search_space);
     return static_cast<int32_t>(required_shortcuts.size());
}

int32_t CHPreprocessor::compute_priority(uint32_t v) 
{
     uint32_t search_space = 0;
     int32_t shortcuts = simulate_contraction(v, search_space);
    
     int32_t edges_removed = static_cast<int32_t>(get_uncontracted_incoming(v).size() + get_uncontracted_outgoing(v).size());
     int32_t edge_difference = shortcuts - edges_removed;

     return edge_difference + contracted_neighbors[v] + search_space + node_level[v];
}

void CHPreprocessor::contract_node(uint32_t v) 
{
     uint32_t dummy_space = 0; // We don't need to track search space during the final contraction
    
     // Get the exact same shortcuts
     std::vector<ProposedShortcut> required_shortcuts = find_shortcuts(v, dummy_space);

     //changeable graph struct
     for (const auto& sc : required_shortcuts) 
     {
         // forward array gets: target = w, weight, middle_node = v
         graph.forward[sc.u].push_back(Edge(sc.w, sc.weight, v));
        
         // backward array gets: target = u, weight, middle_node = v
         graph.backward[sc.w].push_back(Edge(sc.u, sc.weight, v));
     }
}

void CHPreprocessor::run_preprocessing() 
{
     std::priority_queue<QueueNode, std::vector<QueueNode>, std::greater<QueueNode>> pq;

     std::cout << "Calculating initial priority scores for all " << num_nodes << " nodes...\n";
     for (uint32_t i = 0; i < num_nodes; ++i) 
     {
         pq.push({i, compute_priority(i)});
     }

     uint32_t contracted_count = 0;
     std::cout << "Starting contraction process\n";

     // 2. The Core Lazy Loop
     while (!pq.empty()) 
     {
         if (contracted_count >= 123700000) 
         {
             std::cout << "stop  contraction.\n";
             break;
         }
         QueueNode top = pq.top();
         pq.pop();

         // If we already contracted this node, throw it away (stale duplicate in the queue)
         if (is_contracted[top.id]) continue;

         //Recompute the priority right before execution to determine if it is the node to be
         //contracted
         int32_t current_priority = compute_priority(top.id);

         // Check if it's still the best candidate
         if (!pq.empty() && current_priority > pq.top().priority) 
         {
             //if this node is not the min contraction node then we push it again to the 
             //queue and we wait for the min node
             pq.push({top.id, current_priority});
             continue;
         }

         //if node is min contract
         contract_node(top.id);

         auto incoming = get_uncontracted_incoming(top.id);
         auto outgoing = get_uncontracted_outgoing(top.id);

         for (const auto& edge : graph.forward[top.id])
         {
             if (!is_contracted[edge.target])
             {
                 final_ch_graph.forward[top.id].push_back(edge);
             }
         }

         for (const auto& edge : graph.backward[top.id])
         {
             if (!is_contracted[edge.target])
             {
                 final_ch_graph.backward[top.id].push_back(edge);
             }
         }

         //remove from ram for mem
         graph.forward[top.id].clear();
         graph.forward[top.id].shrink_to_fit();

         graph.backward[top.id].clear();
         graph.backward[top.id].shrink_to_fit();

         //mark as done
         is_contracted[top.id] = true;
         final_node_ranks[top.id] = contracted_count;
         contracted_count++;

         //Update the Level L(v) and Contracted Neighbors count for all adjacent nodes
         
         for (const auto& in_edge : incoming)
         {
             uint32_t neighbor = in_edge.target;
             node_level[neighbor] = std::max(node_level[neighbor], node_level[top.id] + 1);
             contracted_neighbors[neighbor]++;
         }

         for (const auto& out_edge : outgoing)
         {
             uint32_t neighbor = out_edge.target;
             node_level[neighbor] = std::max(node_level[neighbor], node_level[top.id] + 1);
             contracted_neighbors[neighbor]++;
         }

         if (contracted_count % 100000 == 0)
         {
             std::cout << "Contracted " << contracted_count << " / " << num_nodes << " nodes...\n";
         }
     }


     std::cout << "Preserving the uncontracted nodes\n";
     for (uint32_t i = 0; i < num_nodes; ++i)
     {
         if (!is_contracted[i])
         {
             // Give the uncontracted node a top-tier rank
             final_node_ranks[i] = contracted_count;
             contracted_count++;

             // Copy its remaining physical edges into the permanent graph
             for (const auto& edge : graph.forward[i]) 
             {
                 if (!is_contracted[edge.target]) 
                 {
                     final_ch_graph.forward[i].push_back(edge);
                 }
             }
             for (const auto& edge : graph.backward[i]) 
             {
                 if (!is_contracted[edge.target]) 
                 {
                     final_ch_graph.backward[i].push_back(edge);
                 }
             }
         }
     }
     std::cout << "Core Clique successfully preserved. Hierarchy Complete!\n";
}

std::vector<uint32_t> CHPreprocessor::get_final_ranks() 
{
     return final_node_ranks;
}

AdjacencyGraph& CHPreprocessor::get_final_graph()
{
     return final_ch_graph;
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
