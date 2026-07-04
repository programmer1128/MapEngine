/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.mapengine.api_gateway.config;

import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.web.servlet.function.RouterFunction;
import org.springframework.web.servlet.function.ServerResponse;

import static org.springframework.cloud.gateway.server.mvc.handler.GatewayRouterFunctions.route;
import static org.springframework.cloud.gateway.server.mvc.handler.HandlerFunctions.http;
import static org.springframework.cloud.gateway.server.mvc.predicate.GatewayRequestPredicates.path;
import static org.springframework.cloud.gateway.server.mvc.filter.BeforeFilterFunctions.uri;

@Configuration
public class GatewayRoutingConfig {

    @Bean
    public RouterFunction<ServerResponse> authServiceRoute() {
        return route("user-auth-service")
                .route(path("/api/auth/**"), http())
                .before(uri("http://localhost:8081"))
                .build();
    }

    @Bean
    public RouterFunction<ServerResponse> oauthTriggerRoute() {
        return route("user-auth-oauth-trigger")
                .route(path("/oauth2/**"), http())
                .before(uri("http://localhost:8081"))
                .build();
    }

    @Bean
    public RouterFunction<ServerResponse> oauthCallbackRoute() {
        return route("user-auth-oauth-callback")
                .route(path("/login/oauth2/**").or(path("/callback")), http())
                .before(uri("http://localhost:8081"))
                .build();
    }


	@Bean
    public RouterFunction<ServerResponse> locationServiceRoute() {
        return route("location-search-service")
                // Matches your new Search REST API path
                .route(path("/api/locations/**"), http())
                .before(uri("http://localhost:8081"))
                .build();
    }

}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
