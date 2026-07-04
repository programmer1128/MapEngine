/*
 * Copyright (c) 2026 Aritra Banerjee. All Rights Reserved.
 Written by Aritra Banerjee
 * Not allowed to be copied
 */

package com.map_engine.system.user;

import java.time.OffsetDateTime;

import org.hibernate.annotations.CreationTimestamp;
import org.hibernate.annotations.UpdateTimestamp;

import jakarta.persistence.Column;
import jakarta.persistence.Entity;
import jakarta.persistence.GeneratedValue;
import jakarta.persistence.GenerationType;
import jakarta.persistence.Id;
import jakarta.persistence.Table;
import lombok.AllArgsConstructor;
import lombok.Builder;
import lombok.Getter;
import lombok.NoArgsConstructor;
import lombok.Setter;

@Entity
@Table(name = "users")
@Getter
@Setter
@NoArgsConstructor
@AllArgsConstructor
@Builder
public class User 
{
     @Id
     @GeneratedValue(strategy=GenerationType.IDENTITY)
     private Long Id;

     @Column(nullable=false,unique=true,length=50)
     private String username;


     @Column(length = 255)
     private String password;

     @Column(nullable = false, unique = true, length = 255)
     private String email;

     @Column(name = "oauth_provider", length = 255)
     private String oauthProvider;

     @Column(name = "oauth_id", length = 255)
     private String oauthId;

     @Column(name = "first_name", length = 255)
     private String firstName;

     @Column(name = "last_name", length = 255)
     private String lastName;

     @Column(name="role",length=50)
     private String role;

     @Column(name="is_enabled")
     private Boolean isEnabled;

     @CreationTimestamp
     @Column(name = "created_at", nullable = false, updatable = false, columnDefinition = "timestamptz default now()")
     private OffsetDateTime createdAt;

     @UpdateTimestamp
     @Column(name = "updated_at", nullable = false, columnDefinition = "timestamptz default now()")
     private OffsetDateTime updatedAt;
}


/*
 * End of file
 * Written by Aritra Banerjee
 * Not allowed to be copied
 */
