/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.search;

import org.springframework.data.domain.PageRequest;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.*;

import java.util.List;

@RestController
@RequestMapping("/api/locations")
public class LocationSearchController {

    private final LocationSearchService service;

    public LocationSearchController(LocationSearchService service) {
        this.service = service;
    }

    @GetMapping("/search")
    public ResponseEntity<List<LocationSearchResultDTO>> search(
            @RequestParam String query,
            @RequestParam double lat,
            @RequestParam double lon)
            {

        return ResponseEntity.ok(service.getAutocompleteSuggestions(query,lat, lon, PageRequest.of(0, 10)));
    }

    @GetMapping("/autocomplete")
    public ResponseEntity<List<LocationSearchResultDTO>> searchLocations(
            @RequestParam String query)
    {
        return ResponseEntity.ok(service.autocompleteLocations(query,PageRequest.of(0, 10)));
    }

    @PostMapping("/route")
    public ResponseEntity<String> getRoute(@RequestParam double startLat, @RequestParam double startLon,
                                           @RequestParam double endLat, @RequestParam double endLon)
    {

        String geojson = service.getRouteFrom(startLat, startLon, endLat, endLon);
        //System.out.println(geojson);
        // Return the JSON directly to the Android app
        return ResponseEntity.ok(geojson);
    }
}

/*
curl -i -X GET "https://map-engine.aritra-projects.com/api/locations/search?
query=Sakher&lat=22.5726&lon=88.3639"
-H "Authorization: Bearer eyJhbGciOiJIUzUxMiJ9.eyJzdWIiOiJhcml0cmFfZGV2IiwiaWF0IjoxNzgyNDA5MzE0LCJleHAiOjE3ODI0MTAyMTR9.O_S_ZfK15d5DNxsQbsIDYIsM-Q8tQRLGbHleBTgpbTSc6PNEOJn70wwvDy8_GHdD6b4UuYaXGyXexQaLEaTvLg"

 */
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
