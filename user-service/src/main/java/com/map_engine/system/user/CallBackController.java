/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestParam;
import org.springframework.web.bind.annotation.RestController;

@RestController
public class CallBackController {

    @GetMapping("/callback")
    public String handleMobileCallback(@RequestParam("token") String token) {
        return "<html><body>" +
                "<h3>Authentication Successful!</h3>" +
                "<p>Redirecting you back to GeoFlow...</p>" +
                "" +
                "<a href=\"mapengine://auth/callback?token=" + token + "\" style=\"padding: 10px 20px; background-color: #007bff; color: white; text-decoration: none; border-radius: 5px;\">Open GeoFlow App</a>" +
                "</body></html>";
    }
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
