/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import com.map_engine.system.security.JwtUtils;
import com.map_engine.system.security.OAuth2LoginSuccessHandler;
import com.map_engine.system.security.SecurityConfig;
import org.springframework.http.HttpStatus;
import org.springframework.http.ResponseEntity;
import org.springframework.security.crypto.password.PasswordEncoder;
import org.springframework.stereotype.Service;

import java.net.PasswordAuthentication;

@Service
public class UserService
{
     private final UserRepository userRepository;
     private final JwtUtils jwtUtils;
     private final OAuth2LoginSuccessHandler oAuth2LoginSuccessHandler;
     private final PasswordEncoder passwordEncoder;

     UserService(UserRepository repository,JwtUtils utils,OAuth2LoginSuccessHandler auth2LoginSuccessHandler,PasswordEncoder passwordEncoder)
     {
         this.userRepository = repository;
         this.jwtUtils = utils;
         this.oAuth2LoginSuccessHandler = auth2LoginSuccessHandler;
         this.passwordEncoder=passwordEncoder;
     }

     //standard registration req of user using email,passwd,first,last name
     public AuthResponse registerUserStandard(StandardRegistrationRequest request)
     {
         //for normal login of users first we need to check if there exists user by same email
          boolean exists=userRepository.existsByEmail(request.getEmail());
          if(exists)
          {
                throw new IllegalArgumentException("Email is already registered");
          }
          exists=userRepository.existsByUsername(request.getUsername());
          if(exists)
          {
                throw new IllegalArgumentException("Username is already registered");
          }

          User user = new User();

          user.setUsername(request.getUsername());
          user.setEmail(request.getEmail());
          user.setFirstName(request.getFirstName());
          user.setLastName(request.getLastName());
          user.setIsEnabled(true);

          String hashedPassword=passwordEncoder.encode(request.getPassword());

          user.setPassword(hashedPassword);
          userRepository.save(user);

          //generate the access token and the refresh token for the signed in user
          String accessToken=jwtUtils.generateAccessToken(user.getUsername());
          String refreshToken=jwtUtils.generateRefreshToken(user.getUsername());

          return new AuthResponse(accessToken,refreshToken);
     }

     public AuthResponse loginUserStandard(StandardLoginRequest request)
     {
          User user = userRepository.findByEmail(request.getEmail())
                  .orElseThrow(() -> new RuntimeException("User not found"));

          //match the password
          if (!passwordEncoder.matches(request.getPassword(), user.getPassword()))
          {
                throw new IllegalArgumentException("Wrong password");
          }

          //if the email and password are correct then we generate the refresh token and access token
          //for the user and send it
          String acccessToken=jwtUtils.generateAccessToken(user.getUsername());
          String refreshToken=jwtUtils.generateRefreshToken(user.getUsername());

          return new AuthResponse(acccessToken,refreshToken);
     }

     public ResponseEntity<?> loginUser(StandardLoginRequest request)

     {
         return ResponseEntity.ok("");
     }   
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
