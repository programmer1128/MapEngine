/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import jakarta.validation.constraints.Email;
import jakarta.validation.constraints.NotBlank;
import lombok.Data;

@Data
public class CompleteOAuthRequest 
{
     //temporary JWT token generated for oauth
     @NotBlank(message = "Temporary registration token is required")
     private String tempToken; 

     @NotBlank(message = "Email is required")
     @Email(message = "Must be a valid email format")
     private String email;
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
