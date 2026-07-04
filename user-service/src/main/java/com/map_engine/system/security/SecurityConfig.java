/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.security;

import org.springframework.context.annotation.Bean;
import org.springframework.context.annotation.Configuration;
import org.springframework.security.config.annotation.web.builders.HttpSecurity;
import org.springframework.security.config.annotation.web.configuration.EnableWebSecurity;
import org.springframework.security.config.annotation.web.configurers.AbstractHttpConfigurer;
import org.springframework.security.config.http.SessionCreationPolicy;
import org.springframework.security.crypto.bcrypt.BCryptPasswordEncoder;
import org.springframework.security.crypto.password.PasswordEncoder;
import org.springframework.security.web.SecurityFilterChain;

@Configuration
@EnableWebSecurity
public class SecurityConfig
{
    private final OAuth2LoginSuccessHandler oAuth2LoginSuccessHandler;

     public SecurityConfig(OAuth2LoginSuccessHandler oAuth2LoginSuccessHandler)
     {
         this.oAuth2LoginSuccessHandler = oAuth2LoginSuccessHandler;
     }
    @Bean
    public SecurityFilterChain filterChain(HttpSecurity http) throws Exception {
        return http
                .csrf(AbstractHttpConfigurer::disable)
                .sessionManagement(session -> session.sessionCreationPolicy(SessionCreationPolicy.STATELESS))
                .authorizeHttpRequests(auth -> auth
                        //oauth routes defined in gateway permitted here
                        .requestMatchers("/api/auth/**", "/oauth2/**","/api/locations/**", "/login/oauth2/**", "/callback","/error").permitAll()
                        .anyRequest().authenticated()
                )
                // Add the OAuth2 Login filter and attach your custom handler
                .oauth2Login(oauth2 -> oauth2
                        .successHandler(oAuth2LoginSuccessHandler)
                )
                .build();
    }
       @Bean
       public PasswordEncoder passwordEncoder() 
       {
             return new BCryptPasswordEncoder();
       }
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
