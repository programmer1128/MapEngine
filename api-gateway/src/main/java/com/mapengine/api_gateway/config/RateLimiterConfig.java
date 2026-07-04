/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.mapengine.api_gateway.config;

import java.time.Duration;

import static org.springframework.cloud.gateway.server.mvc.filter.BeforeFilterFunctions.uri;
import static org.springframework.cloud.gateway.server.mvc.filter.Bucket4jFilterFunctions.rateLimit;
import static org.springframework.cloud.gateway.server.mvc.handler.GatewayRouterFunctions.route;
import static org.springframework.cloud.gateway.server.mvc.handler.HandlerFunctions.http;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import static org.springframework.web.servlet.function.RequestPredicates.path;
import org.springframework.web.servlet.function.RouterFunction;
import org.springframework.web.servlet.function.ServerResponse;

@Configuration
public class RateLimiterConfig 
{
     @Bean
     public RouterFunction<ServerResponse> protectedMapRoutes() 
     {
         return route("user-core-service")
             //req api endpoints to diif services
             .route(path("/api/users/**").or(path("/api/places/**")), http())
            
             //backend service having java business logic
             .before(uri("http://localhost:8081"))
            
             //Attach the MVC Bucket4j Rate Limiter
             .filter(rateLimit(config -> config
                 .setCapacity(20) //setting max capa of bucket 20
                .setTokens(10)   //refill rate of bucket=10 for every 1 sec
                 .setPeriod(Duration.ofSeconds(1))
                
                 //The MVC Key Resolver (Synchronous Extraction)
                 .setKeyResolver(request -> 
                    // Spring MVC automatically maps the SecurityContext Principal to the request
                     request.principal()
                           .map(principal -> principal.getName()) // Extracts userid
                           .orElse("anonymous")
                 )
             ))
             .build();
     }
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
