/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import lombok.AllArgsConstructor;
import lombok.Data;

@Data
@AllArgsConstructor
public class AuthResponse
{
    private String accessToken;
    private String refreshToken;
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
