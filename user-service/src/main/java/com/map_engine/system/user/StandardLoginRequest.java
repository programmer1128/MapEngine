/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import jakarta.validation.constraints.NotBlank;
import lombok.Data;

@Data
public class StandardLoginRequest 
{
     @NotBlank(message = "Email is required")
     private String email;

     @NotBlank(message = "Password is required")
     private String password;
}

/*
curl -i -X POST http://localhost:8080/api/auth/login \
     -H "Content-Type: application/json" \
     -d '{
           "email": "aritra@example.com",
           "password": "SuperSecretPassword123!"
         }'

         curl -i -X POST https://map-engine.aritra-projects.com/api/auth/register      -H "Content-Type: application/json"      -d '{
           "email": "aritratest@gmail.com",
           "username": "test",
           "password": "12345678",
           "firstName": "Aritra",
           "lastName": "Banerjee"
         }'

 */
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
