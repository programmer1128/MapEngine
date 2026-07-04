/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.search;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import org.springframework.cache.annotation.Cacheable;
import org.springframework.data.domain.Page;
import org.springframework.data.domain.PageRequest;
import org.springframework.stereotype.Service;
import org.springframework.web.client.RestTemplate;

import java.util.Collections;
import java.util.List;

@Service
public class LocationSearchService {

    private final NamedLocationRepository repository;

    private final ObjectMapper objectMapper = new ObjectMapper();
    private final RestTemplate restTemplate = new RestTemplate();
    private final String cpp_URL = "http://localhost:1024";

    public LocationSearchService(NamedLocationRepository repository) {
        this.repository = repository;
    }

    public class LocationMapper
    {
         public static LocationSearchResultDTO toDTO(NamedLocations entity)
         {
            return new LocationSearchResultDTO(
                    entity.getName(),
                    entity.getPlaceType(),
                    entity.getGeom().getY(), // Latitude
                    entity.getGeom().getX()  // Longitude
            );
        }
    }
    // Cache results using dynamic parameter interpolation
    @Cacheable(
            value = "locationSearchCache",
            key = "{#query.toLowerCase().trim(), #page, #size}",
            unless = "#result.isEmpty()"
    )
    public List<LocationSearchResultDTO> getAutocompleteSuggestions(String query, double lat, double lon,
                                                                     PageRequest pageRequest)
    {
        // Guard clause for early keystrokes
         if (query == null || query.trim().length() < 3)
         {
             return Collections.emptyList();
         }

        return repository.searchLocations(query, lat, lon, pageRequest)
                .stream()
                .map(LocationMapper::toDTO) //returning query result in java record
                .toList();
    }


    public List<LocationSearchResultDTO> autocompleteLocations(String query, PageRequest pageRequest)
    {

        // Guard clause for early keystrokes (saves database traffic)
        if (query == null || query.trim().length() < 3) {
            return Collections.emptyList();
        }

        // Call the fuzzy search repository method
        return repository.searchLocationsFuzzy(query.trim(), pageRequest)
                .stream()
                .map(LocationMapper::toDTO)
                .toList();
    }


    public String getRouteFrom(double startLat, double startLon, double endLat, double endLon)
    {
        //lon,lat;lon,lat
       String url = UriComponentsBuilder.fromHttpUrl(cpp_URL)
            .path("/route")
            .queryParam("start", String.format(Locale.US, "%f,%f", startLon, startLat))
            .queryParam("end", String.format(Locale.US, "%f,%f", endLon, endLat))
            .queryParam("optimize", "time")
            .toUriString();

        try {
            String rawResponse = restTemplate.getForObject(url, String.class);
            JsonNode root = objectMapper.readTree(rawResponse);

            // Ensure we are getting the actual geometry
            JsonNode geometryNode = root.path("routes").get(0).path("geometry");

            // Build the Feature string of the format
            return "{\"type\": \"Feature\", \"geometry\": " + geometryNode.toString() + "}";

        } catch (Exception e) {
            return "{}";
        }
    }
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
