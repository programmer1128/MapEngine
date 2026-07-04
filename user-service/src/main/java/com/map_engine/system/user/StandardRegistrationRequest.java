/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import jakarta.validation.constraints.Email;
import jakarta.validation.constraints.NotBlank;
import jakarta.validation.constraints.Size;
import lombok.AllArgsConstructor;
import lombok.Builder;
import lombok.Data;
import lombok.NoArgsConstructor;

@Data
@Builder
@NoArgsConstructor
@AllArgsConstructor
public class StandardRegistrationRequest
{
       @NotBlank(message = "Email is required")
       @Email(message = "Must be a valid email format")
       private String email;

       @NotBlank(message="Username is required")
       private String username;

       @NotBlank(message = "Password is required")
       @Size(min = 8, message = "Password must be at least 8 characters")
       private String password;

       @NotBlank(message = "First name is required")
       private String firstName;

       private String lastName; // Optional field in frontend hence no constraint
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
