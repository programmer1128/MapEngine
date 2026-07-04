/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.search;

import java.util.List;

public record GeoJsonFeature(
        String type,
        Geometry geometry
) {}

record Geometry(
        String type,
        List<List<Double>> coordinates
) {}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
