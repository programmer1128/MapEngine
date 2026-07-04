/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import jakarta.validation.Valid;
import org.apache.kafka.common.errors.IllegalGenerationException;
import org.springframework.http.HttpStatus;
import org.springframework.http.HttpStatusCode;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.PostMapping;
import org.springframework.web.bind.annotation.RequestBody;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;

@RestController
@RequestMapping("api/auth")
public class UserController 
{
     private final UserService userService;

     public UserController(UserService userService)
     {
         this.userService = userService;
     }

     @PostMapping("/register")
     public ResponseEntity<?> registerStandardUser(@Valid @RequestBody StandardRegistrationRequest standardRegistrationRequest)
     {
         try
         {
              AuthResponse response=userService.registerUserStandard(standardRegistrationRequest);
              return ResponseEntity.status(HttpStatus.CREATED).body(response);
         }
         catch(IllegalArgumentException e)
         {
              return ResponseEntity.status(HttpStatus.CONFLICT).body(e.getMessage());
         }
         catch(Exception e)
         {
              return ResponseEntity.status(HttpStatus.INTERNAL_SERVER_ERROR).body(e.getMessage());
         }
     }

     @PostMapping("/login")
     public ResponseEntity<?> loginStandardUser(@Valid @RequestBody StandardLoginRequest standardLoginRequest)
     {
          try
          {
              AuthResponse response=userService.loginUserStandard(standardLoginRequest);
              return ResponseEntity.status(HttpStatus.OK).body(response);
          }
          catch(IllegalArgumentException e)
          {
              return ResponseEntity.status(HttpStatus.UNAUTHORIZED).body(e.getMessage());
          }
          catch(Exception e)
          {
           return ResponseEntity.status(HttpStatus.INTERNAL_SERVER_ERROR).body(e.getMessage());
          }
     }
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
