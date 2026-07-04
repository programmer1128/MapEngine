/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.mapengine.api_gateway.config;

import com.mapengine.api_gateway.security.JwtAuthenticationFilter;
import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.security.config.annotation.web.builders.HttpSecurity;
import org.springframework.security.config.annotation.web.configuration.EnableWebSecurity;
import org.springframework.security.config.http.SessionCreationPolicy;
import org.springframework.security.web.SecurityFilterChain;
import org.springframework.security.web.authentication.UsernamePasswordAuthenticationFilter;

@Configuration
@EnableWebSecurity
public class SecurityConfig 
{
     @Bean
     public SecurityFilterChain securityFilterChain(HttpSecurity http) throws Exception
     {
         JwtAuthenticationFilter jwtFilter = new JwtAuthenticationFilter();
         return http
             //stateless architecture configuration for session management
             .sessionManagement(session->session.sessionCreationPolicy(SessionCreationPolicy.STATELESS))
             
             //double submit cookie pattern to prevent csrf attack
             .csrf(csrf -> csrf.disable())
    
        
             //auth is public
             .authorizeHttpRequests(auth -> auth
             .requestMatchers("/", "/index.html","/api/auth/**","/oauth2/**","/login/oauth2/**","/callback","/api/locations/**","/error").permitAll() 
             .anyRequest().authenticated() 
             )
             
             .addFilterBefore(jwtFilter, UsernamePasswordAuthenticationFilter.class)  
             
             .build();
     }

     
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
