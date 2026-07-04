/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

#include<iostream>
#include<string>
#include<osmium/io/any_input.hpp>
#include<osmium/handler.hpp>
#include<osmium/visitor.hpp>
#include<fstream>
#include<unordered_set>
#include <osmium/index/map/flex_mem.hpp>
#include <osmium/handler/node_locations_for_ways.hpp>
#include<vector>
#include <cstdlib>
#include<cmath>
#include <algorithm>
#include<iomanip>

typedef struct Edge
{
     uint32_t source;
     uint32_t target;
     uint32_t weight;
}Edges;


// Custom Map Engine Data Handler inheriting from Osmium base class
class MapDataParser : public osmium::handler::Handler 
{
    

     inline double calculateDist(double lat1,double long1,double lat2,double long2)
     {
         double pi=std::acos(-1);
         double radLat1=lat1*(pi/180.0);
         double radLong1=long1*(pi/180.0);

         double radLat2=lat2*(pi/180.0);
         double radLong2=long2*(pi/180.0);

         double deltaLat=(radLat1-radLat2);
         double deltaLong=(radLong1-radLong2);

         double l1= std::pow(std::sin(deltaLat/2.0),2);

         double l2= std::pow(std::sin(deltaLong/2.0),2)*(std::cos(radLat1)*std::cos(radLat2));

         double L=l1+l2;

         double dist = 2.0*6371000.0*std::asin(std::sqrt(L));



         return dist;
     }
     
     public:

     std::ofstream& m_out_file; 
     std::unordered_map<int64_t, uint32_t> osmToInternalMap;
     std::vector<Edges> rawEdges;
     uint32_t next_internal_id = 0;
     std::ofstream& m_road_nodes_out; 

     explicit MapDataParser(std::ofstream& out_file,std::ofstream& road_out) :m_out_file(out_file),m_road_nodes_out(road_out) {}
     
     void node(const osmium::Node& node) noexcept 
     {
         const char* name = node.tags().get_value_by_key("name");
        
         if (name) 
         {
             const char* place = node.tags().get_value_by_key("amenity");
             if (!place) place = node.tags().get_value_by_key("tourism");
            
             std::string place_str = place ? place : "unknown";
            
             // Clean the name: Replace tabs and newlines with spaces so it doesn't break our TSV format
             std::string clean_name = name;
             std::replace(clean_name.begin(), clean_name.end(), '\t', ' ');
             std::replace(clean_name.begin(), clean_name.end(), '\n', ' ');

             int64_t osm_id = node.id();
             double lat = node.location().lat();
             double lon = node.location().lon();

             // Write the row to our buffer file using tabs (\t) as separators
             // Format: osm_id \t name \t place_type \t PostGIS_Geometry
             m_out_file << osm_id << "\t" 
                        << clean_name << "\t" 
                        << place_str << "\t" 
                        << "SRID=4326;POINT(" << lon << " " << lat << ")\n";
         }
     }

    // Helper function to extract or infer road speed in km/h
     inline double get_road_speed_kmh(const osmium::Way& way) 
     {   
         //check osmium to see if it has speed tag
         const char* maxspeed_str = way.tags().get_value_by_key("maxspeed");
        
         if (maxspeed_str) 
         {
             std::string speed_val = maxspeed_str;
             // Convert the string to a double (stops parsing at the first non-numeric character)
             double speed = std::atof(maxspeed_str); 
            
             if (speed > 0.0) 
             {
                 // Handle edge case where a mapper specifically tagged miles per hour
                 if (speed_val.find("mph") != std::string::npos) 
                 {
                     return speed * 1.60934;
                 }
                 return speed; // Assume km/h
             }
         }

         //if no valid maxspeed exists, fall back to the highway hierarchy
         const char* highway = way.tags().get_value_by_key("highway");
         if (!highway) return 20.0; // Absolute safety fallback

         std::string road_type = highway;

         // Speeds tuned for realistic Indian traffic conditions
         if (road_type == "motorway" || road_type == "motorway_link") return 90.0;
         if (road_type == "trunk" || road_type == "trunk_link") return 80.0;
         if (road_type == "primary" || road_type == "primary_link") return 60.0;
         if (road_type == "secondary" || road_type == "secondary_link") return 40.0;
         if (road_type == "tertiary" || road_type == "tertiary_link") return 30.0;
        
         if (road_type == "residential" || road_type == "unclassified" || road_type == "living_street") return 20.0;
         if (road_type == "service") return 15.0;

         return 20.0; // Universal default for unknown car-routable paths
     }


     void way(const osmium::Way& way) noexcept 
     {
         const char* name = way.tags().get_value_by_key("name");
         if (name) 
         {
             const char* place = way.tags().get_value_by_key("place");
             const char* landuse = way.tags().get_value_by_key("landuse");
 
             if (place || (landuse && std::string(landuse) == "residential")) {
                 
                 double sum_lat = 0.0;
                 double sum_lon = 0.0;
                 int valid_nodes = 0;
 
                 for (const auto& node_ref : way.nodes()) 
                 {
                     sum_lat += node_ref.location().lat();
                     sum_lon += node_ref.location().lon();
                     valid_nodes++;
                 }
 
                 if (valid_nodes > 0) 
                 {
                     double center_lat = sum_lat / valid_nodes;
                     double center_lon = sum_lon / valid_nodes;

                     std::string clean_name = name;
                     std::replace(clean_name.begin(), clean_name.end(), '\t', ' ');
                     std::replace(clean_name.begin(), clean_name.end(), '\n', ' ');
 
                     std::string type_str = place ? place : "residential_area";

                     m_out_file << way.id() << "\t" 
                            << clean_name << "\t" 
                            << type_str << "\t" 
                            << std::fixed << std::setprecision(7)
                            << "SRID=4326;POINT(" << center_lon << " " << center_lat << ")\n";
                 }
             }
         }

         const char* highway = way.tags().get_value_by_key("highway");

         if (highway) 
         { 
             // A. Add the street name to the search TSV (if it has a name)
             // We only need one point to represent the street in the search bar, 
             // so we grab the coordinates of its very first node.
             if (name && way.nodes().size() > 0) 
             {
                 auto first_node = *way.nodes().begin();
                 
                 std::string clean_name = name;
                 std::replace(clean_name.begin(), clean_name.end(), '\t', ' ');
                 std::replace(clean_name.begin(), clean_name.end(), '\n', ' ');

                 m_out_file << way.id() << "\t" 
                        << clean_name << "\t" 
                        << "street\t" 
                        << std::fixed << std::setprecision(7)
                        << "SRID=4326;POINT(" << first_node.location().lon() << " " << first_node.location().lat() << ")\n";
             }

             static const std::unordered_set<std::string> omni_routable_roads = 
             {
                 // High-Speed Arterials
                 "motorway", "motorway_link", "trunk", "trunk_link",
                 "primary", "primary_link", "secondary", "secondary_link",
                 "tertiary", "tertiary_link", 
                
                 // Standard Local Streets
                 "unclassified", "residential", "living_street", "service",
                
                 // The Deep Granularity (Alleys, Dirt Roads, and Walkways)
                 "road", "track", "path", "pedestrian", "footway", 
                 "cycleway", "steps", "alley"
             };
             const char* oneway_tag = way.tags().get_value_by_key("oneway");
             bool is_forward_only = false;
             bool is_backward_only = false;

             if (oneway_tag) 
             {
                 std::string ow = oneway_tag;
                 if (ow == "yes" || ow == "true" || ow == "1") 
                 {
                     is_forward_only = true;
                 } 
                 else if (ow == "-1") 
                 {
                     is_backward_only = true;
                 }
             }
             std::string road_type=highway;

             // Only process the way if it is in our approved list
             if (omni_routable_roads.find(road_type) != omni_routable_roads.end()) 
             {      
                 // Iterate through the nodes in the road segment
                 auto it = way.nodes().begin();
                 auto end = way.nodes().end();
                
                 if (it != end) 
                 {
                     auto prev_node = *it;
                     ++it;
                    
                     while (it != end) 
                     {
                         auto curr_node = *it;
                        
                         //latitued and longitude coordinates in ram 
                         double lat1 = prev_node.location().lat();
                         double lon1 = prev_node.location().lon();
                         double lat2 = curr_node.location().lat();
                         double lon2 = curr_node.location().lon();

                         //now the id convention for openstreet maps expands upto to
                         //billions. storing uint64_t id for a billion nodes can require
                         //30 to 40gb ram alone. hence we need to map a 64bit id to a 32 bit id
                         //using our osmToInternalMap and then push that to the edges array

                         uint64_t rawOsmSource=prev_node.ref();
                         uint64_t rawOsmTarget=curr_node.ref();

                         //now we need to convert these to out uint32_t id if it does not
                         //exist
                         if(osmToInternalMap.find(rawOsmSource)==osmToInternalMap.end())
                         {
                             //this node if has not been mapped yet and hence we map it
                             //to the current rolling id
                             uint32_t newId=next_internal_id++;
                             osmToInternalMap[rawOsmSource]=newId;
                             m_road_nodes_out << newId << "\tSRID=4326;POINT(" 
                                 << std::fixed << std::setprecision(7) << lon1 << " " << lat1 << ")\n";
                             //next internal node id is a raw counter that we keep on rolling 
                             //for tracking the id in real time
                         }

                         uint32_t internalSourceNodeId=osmToInternalMap[rawOsmSource];


                         if(osmToInternalMap.find(rawOsmTarget)==osmToInternalMap.end())
                         {
                             uint32_t newId=next_internal_id++;
                             osmToInternalMap[rawOsmTarget]=newId;
                             m_road_nodes_out << newId << "\tSRID=4326;POINT(" 
                                 << std::fixed << std::setprecision(7) << lon2 << " " << lat2 << ")\n";
                             //map the rawOsmTarget to the next rolling counter id
                         }

                         uint32_t internalTargetNodeId=osmToInternalMap[rawOsmTarget];

                         //now we calculate the dist bewteen the 2 lat and long coordinates
                         //using the haversine formula
                         double distMeters=calculateDist(lat1,lon1,lat2,lon2);

                         double speed_kmh = get_road_speed_kmh(way);

                         double speed_mps = (speed_kmh * 1000.0) / 3600.0;

                         //calculate travel time in seconds
                         uint32_t travel_time_seconds = static_cast<uint32_t>(distMeters/ speed_mps);

                         //Ensure no edge has a weight of 0 seconds (which breaks Dijkstra)
                         if (travel_time_seconds == 0) 
                         {
                             travel_time_seconds = 1; 
                         }

                         // Push to your edges vector
                         if (!is_backward_only) 
                         {
                             rawEdges.push_back({internalSourceNodeId, internalTargetNodeId, travel_time_seconds});
                         }

                         // Push this if the road is two-way OR strictly backward (-1)
                         if (!is_forward_only) 
                         {
                             rawEdges.push_back({internalTargetNodeId, internalSourceNodeId, travel_time_seconds});
                         }
                        
                         prev_node = curr_node; 
                         ++it;
                     }
                 }
             }
         }
     }
};


void compile_and_serialize_graph(std::vector<Edges>& edges, uint32_t max_node_id) 
{
     std::cout << "\nStarting Graph Compilation\n";
     std::cout << "Total Edges to Process: " << edges.size() << "\n";
     std::cout << "Max Node ID: " << max_node_id << "\n";

     std::cout << "Sorting edges by source node" << std::endl;
    
     std::sort(edges.begin(), edges.end(), [](const Edges& a, const Edges& b) 
     {
         if (a.source == b.source) 
         {
             return a.target < b.target;
         }
         return a.source < b.source;
     });

     std::cout << "Computing flat array" << std::endl;

     // first_out requires exactly (max_node_id + 2) spaces to handle boundaries
     std::vector<uint32_t> first_out(max_node_id + 2, 0);
     std::vector<uint32_t> head(edges.size());
     std::vector<uint32_t> weight(edges.size());

     // Populate head and weight, and count the degree (number of outgoing edges) for each node
     for (size_t i = 0; i < edges.size(); ++i) 
     {
         head[i] = edges[i].target;
         weight[i] = edges[i].weight;
         // Shift the index by +1. We store the degree of node N at index N+1.
         first_out[edges[i].source + 1]++; 
     }

     // Prefix Sum (Cumulative addition)
     for (size_t i = 1; i < first_out.size(); ++i) 
     {
         first_out[i] += first_out[i - 1];
     }

     std::cout << "Serializing raw bytes to disk" << std::endl;

     // Lambda helper to safely write vectors as raw binary blocks
     auto write_binary = [](const std::string& filename, const auto& vec) 
     {
         // Open file in binary mode
         std::ofstream out(filename, std::ios::binary);
         if (!out) 
         {
             std::cerr << "Failed to open " << filename << " for writing.\n";
             return;
         }
        
         // reinterpret_cast converts the typed pointer into a raw byte pointer
         // We write exactly: (number of elements) * (size of each element in bytes)
         out.write(reinterpret_cast<const char*>(vec.data()), vec.size() * sizeof(vec[0]));
         out.close();
     };

     // Output files directly to the current working directory (which will be your build/ folder)
     write_binary("wb_first_out.bin", first_out);
     write_binary("wb_head.bin", head);
     write_binary("wb_weight.bin", weight);
    
     std::cout << "Graph Compilation Successfully Finished\n";
}

int main(int argc, char* argv[]) 
{
     if (argc < 2) 
     {
         std::cerr << "Usage: " << argv[0] << " <input_file.osm.pbf>\n";
         return 1;
     }

     std::string input_filename = argv[1];
     std::string output_filename = "wb_named_locations_dump.tsv";
     std::string roadFileName="wb_road_node_file.tsv";
     try 
     {
         //Open the output file buffer
         std::ofstream out_file(output_filename);
         std::ofstream road_node_file(roadFileName);
         if (!out_file.is_open()) 
         {
             std::cerr << "Failed to open output file: " << output_filename << "\n";
             return 1;
         }

         // Initialize osmium Reader
         using index_type = osmium::index::map::FlexMem<osmium::unsigned_object_id_type, osmium::Location>;
         index_type location_index;

         osmium::handler::NodeLocationsForWays<index_type> location_handler{location_index};
         osmium::io::Reader reader{input_filename, osmium::io::read_meta::no};

         MapDataParser custom_handler(out_file,road_node_file);

         std::cout << "Parsing map data...\n";
         osmium::apply(reader, location_handler, custom_handler);
         reader.close();
         out_file.close(); 

         std::cout << "Extraction complete! Total unique routable nodes: " << custom_handler.next_internal_id << "\n";

         custom_handler.osmToInternalMap.clear();

         compile_and_serialize_graph(custom_handler.rawEdges, custom_handler.next_internal_id - 1);

     } 

     catch (const std::exception& e) 
     {
         std::cerr << "Error: " << e.what() << "\n";
         return 1;
     }
    
     return 0;
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
