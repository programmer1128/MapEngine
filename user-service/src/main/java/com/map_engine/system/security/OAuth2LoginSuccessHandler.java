/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.security;

import java.io.IOException;
import java.util.Map;
import java.util.UUID;

import org.springframework.security.core.Authentication;
import org.springframework.security.oauth2.client.authentication.OAuth2AuthenticationToken;
import org.springframework.security.web.authentication.SimpleUrlAuthenticationSuccessHandler;
import org.springframework.stereotype.Component;

import com.map_engine.system.user.User;
import com.map_engine.system.user.UserRepository;

import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;

@Component
public class OAuth2LoginSuccessHandler  extends SimpleUrlAuthenticationSuccessHandler
{
      private final UserRepository userRepository;
      private final JwtUtils jwtUtils;
      private final OAuth2MappingConfig mappingConfig;

      public OAuth2LoginSuccessHandler(UserRepository userRepository, JwtUtils jwtUtils, OAuth2MappingConfig mappingConfig) 
      {
           this.userRepository = userRepository;
           this.jwtUtils=jwtUtils;
           this.mappingConfig = mappingConfig;
      }

      @Override
      public void onAuthenticationSuccess(HttpServletRequest request, HttpServletResponse response, 
           Authentication authentication) throws IOException
      {
        
           OAuth2AuthenticationToken oauthToken = (OAuth2AuthenticationToken) authentication;
           String provider = oauthToken.getAuthorizedClientRegistrationId();
           Map<String, Object> attributes = oauthToken.getPrincipal().getAttributes();

           // Fetch the rules for this specific provider
           OAuth2MappingConfig.ProviderMapping rules = mappingConfig.getProviderMappings().get(provider);
           if (rules == null) 
           {
                throw new IllegalArgumentException("No OAuth mapping rules configured for provider: " + provider);
           }

           // Extract data dynamically using the rules
           Object idObj = attributes.get(rules.getIdKey());
           String oauthId = idObj != null ? idObj.toString() : null;
           String email = (String) attributes.get(rules.getEmailKey());
           String firstName = (String) attributes.get(rules.getFirstNameKey());
           String lastName = rules.getLastNameKey().isEmpty() ? "" : (String) attributes.get(rules.getLastNameKey());

           //Fallback logic: If the provider only gives one "name" field (like GitHub), split it
           if (rules.getLastNameKey().isEmpty() && firstName != null && firstName.contains(" ")) 
           {
                String[] nameParts = firstName.split(" ", 2);
                firstName = nameParts[0];
                lastName = nameParts[1];
           } 
           else if (firstName == null) 
           {
                firstName = null; 
                lastName = null; 
           }

           String finalEmail = email;
           String finalFirstName = firstName;
           String finalLastName = lastName;
           String finalOauthId = oauthId;

           // Handle missing emails
           // Inside OAuth2LoginSuccessHandler
           if (email == null || email.isBlank()) 
           {
                // Generate a temporary JWT containing the oauthId and provider as claims
                String tempRegistrationToken = jwtUtils.generateTempRegistrationToken(provider, finalOauthId, finalFirstName);
               
                // Redirect with only the secure token
                String targetUrl = mappingConfig.getFrontendRedirectUri() + 
                               "/complete-profile?registration_token=" + tempRegistrationToken;
                                   
                getRedirectStrategy().sendRedirect(request, response, targetUrl);
                return;
           }

           User user  = userRepository.findByOauthProviderAndOauthId(provider, finalOauthId)
                .orElseGet(() -> {
                String derivedUsername = finalEmail.split("@")[0] + "_" + UUID.randomUUID().toString().substring(0, 5);

                User newUser = User.builder()
                     .username(derivedUsername)
                     .email(finalEmail)
                     .firstName(finalFirstName)
                     .lastName(finalLastName)
                     .oauthProvider(provider)
                     .oauthId(finalOauthId)
                     .build();
                return userRepository.save(newUser);
                });

           // Generate custom token and redirect dynamically
           String accessToken = jwtUtils.generateAccessToken(user.getEmail());

           //URI in application.yml and .env
           String baseUri = mappingConfig.getFrontendRedirectUri();

// Ensure we don't accidentally create a double-slash like .com//callback
           if (baseUri.endsWith("/")) {
                baseUri = baseUri.substring(0, baseUri.length() - 1);
           }

// Add the /callback path explicitly
           String targetUrl = baseUri + "/callback?token=" + accessToken;

           getRedirectStrategy().sendRedirect(request, response, targetUrl);
      }
}
/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
