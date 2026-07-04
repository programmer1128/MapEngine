/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <filesystem>

#include "GraphStructures.hpp"
#include "ContractionHierarchyPreprocessor.hpp" 

std::vector<uint32_t> load_vector_from_binary(const std::string& filename) 
{
     // Open at the end (ate) to instantly get file size
     std::ifstream in_file(filename, std::ios::binary | std::ios::ate);
     if (!in_file) 
     {
         std::cerr << "Cannot open " << filename << " for reading.\n";
         exit(1);
     }
    
     std::streamsize size = in_file.tellg();
     in_file.seekg(0, std::ios::beg);
    
     std::vector<uint32_t> vec(size / sizeof(uint32_t));
     if (in_file.read(reinterpret_cast<char*>(vec.data()), size)) 
     {
         return vec;
     }  
     else 
     {
         std::cerr << " : Failed to read " << filename << ".\n";
         exit(1);
     }
}

void save_vector_to_binary(const std::string& filename, const std::vector<uint32_t>& vec)
{
     if (vec.empty()) {
         std::cerr << " : Empty vector for " << filename << "!\n";
         exit(1);
     }

     std::ofstream out_file(filename, std::ios::binary);
     if (!out_file) {
         std::cerr << " : Cannot open " << filename << ".\n";
         exit(1);
     }

     size_t total_elements = vec.size();
     size_t elements_per_chunk = 1000000; 
     
     for (size_t i = 0; i < total_elements; i += elements_per_chunk) {
         size_t remaining = std::min(elements_per_chunk, total_elements - i);
         out_file.write(reinterpret_cast<const char*>(&vec[i]), remaining * sizeof(uint32_t));
     }

     if (out_file.bad()) {
         std::cerr << "Disk write failed for " << filename << ".\n";
         exit(1);
     }
     out_file.close();
}

CSRGraph flatten_bidirectional_to_csr(AdjacencyGraph& adj_graph) 
{
     CSRGraph flat_graph;
     uint32_t num_nodes = adj_graph.forward.size();
    
     // Allocate arrays for Forward
     flat_graph.forward_first_out.reserve(num_nodes + 1);
     flat_graph.forward_first_out.push_back(0);
    
     // Allocate arrays for Backward
     flat_graph.backward_first_out.reserve(num_nodes + 1);
     flat_graph.backward_first_out.push_back(0);

     std::cout << "Flattening Forward Graph...\n";
     for (uint32_t i = 0; i < num_nodes; ++i) 
     {
         for (const auto& edge : adj_graph.forward[i]) 
         {
             flat_graph.forward_head.push_back(edge.target);
             flat_graph.forward_weight.push_back(edge.weight);
             flat_graph.forward_middle_node.push_back(edge.middle_node);
         }
         flat_graph.forward_first_out.push_back(flat_graph.forward_head.size());

         //Destroy the old list instantly to save RAM
         adj_graph.forward[i].clear();
         adj_graph.forward[i].shrink_to_fit();
     }

     std::cout << "Flattening Backward Graph\n";
     for (uint32_t i = 0; i < num_nodes; ++i) 
     {
         for (const auto& edge : adj_graph.backward[i]) 
         {
             flat_graph.backward_head.push_back(edge.target);
             flat_graph.backward_weight.push_back(edge.weight);
             flat_graph.backward_middle_node.push_back(edge.middle_node);
         }
         flat_graph.backward_first_out.push_back(flat_graph.backward_head.size());

         adj_graph.backward[i].clear();
         adj_graph.backward[i].shrink_to_fit();
     }

     return flat_graph;
}

int main() 
{
     std::cout << "Starting Contraction Hierarchy Pipeline\n";
    
     //Load the Raw Graph from Disk
     std::cout << "Loading Raw CSR Arrays...\n";
     std::vector<uint32_t> raw_first_out = load_vector_from_binary("wb_first_out.bin");
     std::vector<uint32_t> raw_head      = load_vector_from_binary("wb_head.bin");
     std::vector<uint32_t> raw_weight    = load_vector_from_binary("wb_weight.bin");
    
     uint32_t num_nodes = raw_first_out.size() - 1;
     std::cout << "Raw Graph Loaded. Nodes: " << num_nodes << " | Edges: " << raw_head.size() << "\n";

     //Inflate into Mutable Adjacency Graph
     std::cout << "Inflating into Bidirectional Adjacency Graph\n";
     AdjacencyGraph dynamic_graph(num_nodes);
    
     for (uint32_t u = 0; u < num_nodes; ++u) 
     {
         uint32_t start_idx = raw_first_out[u];
         uint32_t end_idx = raw_first_out[u + 1];
         
         for (uint32_t i = start_idx; i < end_idx; ++i)
          {
             uint32_t v = raw_head[i];
             uint32_t w = raw_weight[i];
            
             // Populate Forward Graph
             dynamic_graph.forward[u].push_back(Edge(v, w, NO_MIDDLE_NODE));
             // Populate Backward Graph
             dynamic_graph.backward[v].push_back(Edge(u, w, NO_MIDDLE_NODE));
         }
     }
    
     //Free the raw arrays to clear memory for the math engine
     std::cout << "Freeing raw arrays to reclaim memory...\n";
     raw_first_out.clear(); raw_first_out.shrink_to_fit();
     raw_head.clear();      raw_head.shrink_to_fit();
     raw_weight.clear();    raw_weight.shrink_to_fit();

     //Execute Contraction Hierarchies
     std::cout << "Initialise CH\n";
     CHPreprocessor preprocessor(num_nodes, dynamic_graph);
    
     std::cout << "exec pq\n";
     preprocessor.run_preprocessing();
     std::cout << "contract complete\n";

     //Deflate and Save the Final Production Graph
     std::cout << "Flattening Augmented Graph...\n";
     CSRGraph augmented_graph = flatten_bidirectional_to_csr(preprocessor.get_final_graph());
     augmented_graph.node_rank = preprocessor.get_final_ranks(); 
    
     // We create an output directory to keep things clean
     std::string out_dir = "./augmented_graph";
     std::filesystem::create_directory(out_dir);

     std::cout << "Saving Binary Arrays to Disk...\n";
     save_vector_to_binary(out_dir + "/wb_forward_first_out.bin", augmented_graph.forward_first_out);
     save_vector_to_binary(out_dir + "/wb_forward_head.bin", augmented_graph.forward_head);
     save_vector_to_binary(out_dir + "/wb_forward_weight.bin", augmented_graph.forward_weight);
     save_vector_to_binary(out_dir + "/wb_forward_middle.bin", augmented_graph.forward_middle_node);

     save_vector_to_binary(out_dir + "/wb_backward_first_out.bin", augmented_graph.backward_first_out);
     save_vector_to_binary(out_dir + "/wb_backward_head.bin", augmented_graph.backward_head);
     save_vector_to_binary(out_dir + "/wb_backward_weight.bin", augmented_graph.backward_weight);
     save_vector_to_binary(out_dir + "/wb_backward_middle.bin", augmented_graph.backward_middle_node);
    
     save_vector_to_binary(out_dir + "/wb_node_rank.bin", augmented_graph.node_rank);

     std::cout << "inished\n";
     return 0;
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
