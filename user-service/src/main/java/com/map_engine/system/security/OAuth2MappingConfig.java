/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.security;

import org.springframework.boot.context.properties.ConfigurationProperties;
import org.springframework.context.annotation.Configuration;
import java.util.*;
import lombok.Getter;
import lombok.Setter;

@Getter
@Setter
@Configuration
@ConfigurationProperties(prefix = "app.oauth2")
class OAuth2MappingConfig
{
     private String frontendRedirectUri; // Captures the URI property
     private Map<String, ProviderMapping> providerMappings;

     @Getter
     @Setter
     public static class ProviderMapping 
     {
         private String idKey;
         private String emailKey;
         private String firstNameKey;
         private String lastNameKey;
     }
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
