/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.security;

import java.util.Date;
import java.util.HashMap;
import java.util.Map;

import javax.crypto.SecretKey;

import org.springframework.beans.factory.annotation.Value;
import org.springframework.stereotype.Service;

import io.jsonwebtoken.Claims;
import io.jsonwebtoken.Jwts;
import io.jsonwebtoken.security.Keys;


@Service
public class JwtUtils 
{
     
     @Value("${jwt.secret}")
     private String jwtSecretKey;

     @Value("${jwt.access-expiry}")
     private long accessExpiration;

     @Value("${jwt.refresh-expiry}")
     private long refreshExpiration;


    private SecretKey getSigningKey()
    {
        // standard UTF-8 string bytes
        byte[] keyBytes = jwtSecretKey.getBytes(java.nio.charset.StandardCharsets.UTF_8);
        return Keys.hmacShaKeyFor(keyBytes);
    }

     public String generateAccessToken(String username) 
     {
         return buildToken(username, accessExpiration);
     }

     public String generateRefreshToken(String username) 
     {
         return buildToken(username, refreshExpiration);
     }

     public String generateTempRegistrationToken(String provider, String oauthId, String firstName) 
     {
         Map<String, Object> customClaims = new HashMap<>();
         customClaims.put("provider", provider);
         customClaims.put("oauthId", oauthId);
         customClaims.put("firstName", firstName);
         customClaims.put("token_type", "temp_registration"); // Prevents use as an access token

         // Set a short expiration time (e.g., 15 minutes)
         long tempExpirationTime = 15 * 60 * 1000L; 

         return Jwts.builder()
             .claims(customClaims) // Inject the custom data
             .subject(oauthId)     // Use oauthId as the temporary subject
             .issuedAt(new Date(System.currentTimeMillis()))
             .expiration(new Date(System.currentTimeMillis() + tempExpirationTime))
             .signWith(getSigningKey())
             .compact();
     }

     public Claims extractAllClaims(String token) 
     {
         return Jwts.parser()
             .verifyWith(getSigningKey())
             .build()
             .parseSignedClaims(token)
             .getPayload();
     }

     private String buildToken(String username, long expiration) 
     {
         return Jwts.builder()
             .subject(username)
             .issuedAt(new Date(System.currentTimeMillis()))
             .expiration(new Date(System.currentTimeMillis() + expiration))
             .signWith(getSigningKey())
             .compact();
     }
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
