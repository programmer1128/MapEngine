/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.mapengine.api_gateway.security;

import io.jsonwebtoken.Claims;
import io.jsonwebtoken.ExpiredJwtException;
import io.jsonwebtoken.Jwts;
import io.jsonwebtoken.security.Keys;
import jakarta.servlet.FilterChain;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.util.*;
import javax.crypto.SecretKey;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.security.authentication.UsernamePasswordAuthenticationToken;
import org.springframework.security.core.context.SecurityContextHolder;
import org.springframework.util.AntPathMatcher;
import org.springframework.web.filter.OncePerRequestFilter;

public class JwtAuthenticationFilter extends OncePerRequestFilter
{
      @Value("${jwt.secret}")
      private String jwtSecretKey;

      private final AntPathMatcher pathMatcher = new AntPathMatcher();
    
       // Define the exact paths that must skip token validation entirely
      private final List<String> excludeUrlPatterns = Arrays.asList(
            "/api/auth/**",
            "/api/locations/**",
            "/oauth2/**",
            "/login/oauth2/**",
            "/error"
      );

     @Override
      protected boolean shouldNotFilter(HttpServletRequest request) throws ServletException 
      {
           String path = request.getServletPath();
           return excludeUrlPatterns.stream()
                .anyMatch(pattern -> pathMatcher.match(pattern, path));
      }

      @Override
      protected void doFilterInternal(HttpServletRequest request,HttpServletResponse response,
           FilterChain filterChain) throws ServletException,IOException
      {
           //get the header of the http request containing the authorisation
           String authHeader = request.getHeader("Authorization");

           //if this is a mobile request then we know it will be protected with bearer
           //if it is not and auth is null then we filter it out in SecurityConfig
           if(authHeader==null||!authHeader.startsWith("Bearer "))
           {    
                filterChain.doFilter(request, response);
                return;
           }

           String token=authHeader.substring(7);

           try
           {
                SecretKey key = Keys.hmacShaKeyFor(jwtSecretKey.getBytes(StandardCharsets.UTF_8));

                //the entire part of verifying the token and understanding if it has been
                //tampered with happens here the jjwt library has a engine which takes our
                //secret key perform the procedure and does the string matching

                //Jwts.parser is the engine. we provide the JWT secret key
                //build builds up the instance to parse the strings

                //token consists of header.payload.signature
                //parser takes header,payload applied hash on them like 
                // hash (base64 encode(hash)+"."+base64endcode(payload),secretkey)

                //this hash is matched with the signature coming and hence if the payload
                //has been tampered with it will throw the forbidden exception and return
                //back without touching the business logic
                Claims claims=Jwts.parser().verifyWith(key).build().
                               parseSignedClaims(token).getPayload();
               
                //if the check is done then we can be sure that the request is safe and we can
                //continue to process it
                String userId=claims.getSubject();

                //now that we have the user id, we need to verify if it is null or not
                //also since this is a distributed system, multiple services can access
                //the gateway. to avoid latency, the multiple services of this software will be 
                //talking via gRPC in the backend iover a VPN network like wireguard.
                //this service will just authenticate, extract user id and send it over wireguard
                //to the backend injecting header propagation -> X-User-id: user1

                //when multiple user access at same time, spring will allocate virtual thread
                //for them. now for each thread request, spring allocates a small block of
                //memory called ThreadLocal. each thread has it's own thread local and one
                //cannot access the other
                //this part SecurityContextHolder.getContext().getAuthentication() == null
                //checks if this req has already been authenticated by some other filter
                //chain before as all services may not have JWT req as it mught be a backend
                //service too. this part checks that only. if this has already been authenticated
                //then we have no need to check for the JWT and we can pass onto next filter in
                //filterChain
                if (userId != null && SecurityContextHolder.getContext().getAuthentication() == null) 
                {
                     //if this has not been authenticated then we need to authenticate it
                     //put a identity of it in the ThreadLocal and move it along the filterChains
                     //now this object stays till the req leaves out of the API gateway with header
                     //propagation
                     UsernamePasswordAuthenticationToken authToken = 
                          new UsernamePasswordAuthenticationToken(userId, null, new ArrayList<>());
                     SecurityContextHolder.getContext().setAuthentication(authToken);
                }

                filterChain.doFilter(request, response);

           }
           catch(ExpiredJwtException e)
           {
                response.setStatus(HttpServletResponse.SC_UNAUTHORIZED);
                response.setContentType("application/json");
                response.getWriter().write("{\"error\": \"Token Expired\", \"message\": \"Initiate refresh loop\"}");
           }
           catch(Exception e)
           {
                response.setStatus(HttpServletResponse.SC_FORBIDDEN);
                response.setContentType("application/json");
                response.getWriter().write("{\"error\": \"Signature Tampered or Invalid\"}");
           }
      }

}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
