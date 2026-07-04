/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import java.util.*;
import org.springframework.data.jpa.repository.JpaRepository;

public interface  UserRepository extends JpaRepository<User, Long> 
{
     Optional<User> findByEmail(String email);
     Optional<User> findByUsername(String username);
     Optional<User> findByOauthProviderAndOauthId(String oauthProvider, String oauthId);
     
     boolean existsByEmail(String email);
     boolean existsByUsername(String username);
}

/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
