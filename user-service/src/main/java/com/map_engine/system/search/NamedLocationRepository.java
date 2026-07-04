/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.search;


import org.springframework.data.domain.Pageable;
import org.springframework.data.jpa.repository.JpaRepository;
import org.springframework.data.jpa.repository.Query;
import org.springframework.data.repository.query.Param;
import org.springframework.stereotype.Repository;
import java.util.List;

@Repository
public interface NamedLocationRepository extends JpaRepository<NamedLocations, Long>
{

     @Query(value = """
        SELECT *
        FROM named_locations
        WHERE ST_DWithin(geom, ST_SetSRID(ST_MakePoint(:lon, :lat), 4326)::geography, 50000)
          AND (name ILIKE CONCAT(:query, '%') OR name % :query)
        ORDER BY (name <-> :query) ASC
        """, nativeQuery = true)
     List<NamedLocations> searchLocations(
             @Param("query") String query,
             @Param("lat") double lat,
             @Param("lon") double lon,
             Pageable pageable
     );


     /**
      * Performs a fast fuzzy search using PostgreSQL pg_trgm.
      * It prioritizes exact prefix matches (e.g., typing "Cen" finds "Central")
      * but falls back to fuzzy matching for typos (e.g., "Cntral").
      */
     @Query(value = """
        SELECT * FROM named_locations 
        WHERE name ILIKE :query || '%' 
           OR name % :query 
        ORDER BY 
            (name ILIKE :query || '%') DESC, 
            similarity(name, :query) DESC
        """,
             nativeQuery = true)
     List<NamedLocations> searchLocationsFuzzy(@Param("query") String query, Pageable pageable);
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
