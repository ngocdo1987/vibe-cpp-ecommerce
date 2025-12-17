# Implementation Plan

- [x] 1. Set up authentication database schema





  - Create users table with id, username, email, password_hash, and status fields
  - Create remember_me_tokens table with user_id, token_hash, and expiration
  - Create login_attempts table for rate limiting with ip_address, username, and attempt_count
  - Create auth_audit_log table for event logging (optional)
  - Add appropriate indexes for performance
  - _Requirements: 1.1, 1.2, 1.3, 7.2, 7.3, 9.1, 9.2_

- [ ] 2. Implement password hashing and security
  - _Requirements: 1.3, 1.4, 2.1, 2.2, 2.3, 2.4, 2.5_

- [x] 2.1 Create PasswordHasher class





  - Implement hash method using bcrypt or Argon2 with automatic salt generation
  - Implement verify method with constant-time comparison
  - Add needsRehash method to check if hash needs updating
  - Support configurable algorithm (BCRYPT or ARGON2) and cost factor
  - _Requirements: 1.3, 1.4, 2.1, 2.2, 2.3, 2.4, 2.5_

- [ ] 2.2 Write property test for unique salt generation
  - **Property 4: Unique salt generation**
  - **Validates: Requirements 1.4, 2.2**

- [ ] 2.3 Write property test for password hashing
  - **Property 3: Password hashing on storage**
  - **Validates: Requirements 1.3**

- [ ] 2.4 Write property test for hash format
  - **Property 6: Hash format includes salt and algorithm**
  - **Validates: Requirements 2.4**

- [ ] 2.5 Write property test for password update
  - **Property 7: Password update generates new hash**
  - **Validates: Requirements 2.5**

- [x] 2.6 Write unit test for bcrypt algorithm usage





  - Test that bcrypt algorithm is used when configured
  - _Requirements: 2.1_

- [ ] 3. Implement user identity and repository
  - _Requirements: 1.1, 1.2, 1.5, 3.2_

- [x] 3.1 Create UserIdentity class





  - Implement constructor with id, username, email
  - Add status flag getters and setters (active, locked, disabled)
  - Add lockedUntil timestamp management
  - Implement serialize and deserialize methods for session storage
  - _Requirements: 1.1, 1.2, 1.5_

- [x] 3.2 Create UserRepository class




  - Implement findById, findByUsername, findByEmail, findByIdentifier methods
  - Implement create method that stores user with password hash
  - Implement updatePasswordHash method
  - Implement updateAccountState and setLockedUntil methods
  - Add getPasswordHash method for credential validation
  - _Requirements: 1.1, 1.2, 1.3, 3.2_

- [ ] 3.3 Write property test for unique user ID assignment
  - **Property 1: Unique user ID assignment**
  - **Validates: Requirements 1.1**

- [ ] 3.4 Write property test for unique login identifier
  - **Property 2: Unique login identifier enforcement**
  - **Validates: Requirements 1.2**

- [ ] 3.5 Write property test for account state initialization
  - **Property 5: Account state initialization**
  - **Validates: Requirements 1.5**

- [ ] 3.6 Write property test for user lookup
  - **Property 8: User lookup by identifier**
  - **Validates: Requirements 3.2**

- [ ] 4. Implement credential validation
  - _Requirements: 3.2, 3.3, 10.1, 10.2_

- [x] 4.1 Create ValidationResult structure





  - Define struct with success flag, identity, errorCode, and errorMessage
  - _Requirements: 3.3_

- [x] 4.2 Create CredentialValidator class





  - Implement validate method that finds user and verifies password
  - Add checkAccountState method to verify account is not locked/disabled
  - Integrate with UserRepository and PasswordHasher
  - Return appropriate error codes for different failure scenarios
  - _Requirements: 3.2, 3.3, 10.1, 10.2_

- [ ] 4.3 Write property test for password verification
  - **Property 9: Password verification on login**
  - **Validates: Requirements 3.3**

- [ ] 4.4 Write property test for disabled account rejection
  - **Property 24: Disabled/locked accounts rejected**
  - **Validates: Requirements 10.1, 10.2**

- [x] 4.5 Write unit test for account state checking





  - Test that locked and disabled accounts are properly rejected
  - _Requirements: 10.1, 10.2_

- [ ] 5. Implement CSRF protection
  - _Requirements: 8.1, 8.2, 8.3, 8.4, 8.5_

- [x] 5.1 Enhance CSRFProtection class for authentication




  - Ensure generateToken creates unique tokens per session
  - Ensure validateToken performs constant-time comparison
  - Store tokens in session with appropriate key
  - _Requirements: 8.1, 8.2, 8.3, 8.5_

- [ ] 5.2 Write property test for CSRF token generation
  - **Property 31: CSRF token generation on form render**
  - **Validates: Requirements 8.1, 8.2**

- [ ] 5.3 Write property test for CSRF token validation
  - **Property 32: CSRF token validation**
  - **Validates: Requirements 8.3, 8.5**

- [x] 5.4 Write unit test for invalid CSRF token rejection




  - Test that invalid or missing tokens result in 403
  - _Requirements: 8.4_

- [ ] 6. Implement rate limiting



  - _Requirements: 9.1, 9.2, 9.3, 9.4, 9.5, 9.6_

- [x] 6.1 Create RateLimitResult structure





  - Define struct with allowed flag, attemptsRemaining, backoffSeconds, errorMessage
  - _Requirements: 9.4_

- [x] 6.2 Create RateLimiter class





  - Implement checkLimit method that queries attempt counters
  - Implement recordFailure method that increments counters for IP and username
  - Implement resetCounters method that clears counters on success
  - Add calculateBackoff method for exponential backoff calculation
  - Implement cleanupExpiredRecords method for maintenance
  - Support configurable max attempts, backoff strategy, and reset timeout
  - _Requirements: 9.1, 9.2, 9.3, 9.4, 9.5_

- [ ] 6.3 Write property test for IP counter increment
  - **Property 33: IP-based rate limiting counter**
  - **Validates: Requirements 9.1**

- [ ] 6.4 Write property test for username counter increment
  - **Property 34: Username-based rate limiting counter**
  - **Validates: Requirements 9.2**

- [ ] 6.5 Write property test for backoff application
  - **Property 35: Rate limit backoff application**
  - **Validates: Requirements 9.3**

- [ ] 6.6 Write property test for rate limit rejection
  - **Property 36: Rate limit rejection**
  - **Validates: Requirements 9.4**

- [ ] 6.7 Write property test for counter reset
  - **Property 37: Rate limit counter reset on success**
  - **Validates: Requirements 9.5**

- [ ] 7. Implement remember-me token system
  - _Requirements: 7.1, 7.2, 7.3, 7.4, 7.5, 7.6_

- [x] 7.1 Create RememberMeToken structure




  - Define struct with id, userId, tokenHash, expiresAt, createdAt
  - _Requirements: 7.3_

- [x] 7.2 Create RememberMeTokenRepository class





  - Implement createToken method that generates secure random token and stores hash
  - Implement verifyToken method that checks token against stored hash
  - Implement rotateToken method that invalidates old token and creates new one
  - Implement invalidateUserTokens and invalidateToken methods
  - Add cleanupExpiredTokens method for maintenance
  - Use PasswordHasher for token hashing
  - _Requirements: 7.1, 7.2, 7.3, 7.4, 7.5, 7.6_

- [ ] 7.3 Write property test for token generation
  - **Property 25: Remember-me token generation**
  - **Validates: Requirements 7.1**

- [ ] 7.4 Write property test for token hashing
  - **Property 26: Remember-me token hashing**
  - **Validates: Requirements 7.2**

- [ ] 7.5 Write property test for token association
  - **Property 27: Remember-me token association**
  - **Validates: Requirements 7.3**

- [ ] 7.6 Write property test for token cookie transmission
  - **Property 28: Remember-me cookie transmission**
  - **Validates: Requirements 7.4**

- [ ] 7.7 Write property test for token verification round-trip
  - **Property 29: Remember-me token verification round-trip**
  - **Validates: Requirements 7.5**

- [ ] 7.8 Write property test for token rotation
  - **Property 30: Remember-me token rotation**
  - **Validates: Requirements 7.6**

- [ ] 8. Implement authentication event system
  - _Requirements: 11.1, 11.2, 11.3, 11.4, 11.5, 11.6_

- [x] 8.1 Create AuthEvent enumeration and AuthEventData structure





  - Define AuthEvent enum with LOGIN_SUCCESS, LOGIN_FAILURE, LOGOUT, ACCOUNT_LOCKED, etc.
  - Define AuthEventData struct with event, user, ipAddress, userAgent, metadata, timestamp
  - _Requirements: 11.1, 11.2, 11.3, 11.4_

- [x] 8.2 Create AuthEventDispatcher class




  - Implement registerHandler method to register event handlers
  - Implement dispatch method that invokes all handlers for an event
  - Add exception handling to isolate handler failures
  - Log handler exceptions without stopping other handlers
  - _Requirements: 11.5, 11.6_

- [ ] 8.3 Write property test for login success event
  - **Property 39: Login success event triggered**
  - **Validates: Requirements 11.1**

- [ ] 8.4 Write property test for login failure event
  - **Property 40: Login failure event triggered**
  - **Validates: Requirements 11.2**

- [ ] 8.5 Write property test for logout event
  - **Property 41: Logout event triggered**
  - **Validates: Requirements 11.3**

- [ ] 8.6 Write property test for account locked event
  - **Property 42: Account locked event triggered**
  - **Validates: Requirements 11.4**

- [ ] 8.7 Write property test for all handlers invoked
  - **Property 43: All event handlers invoked**
  - **Validates: Requirements 11.5**

- [ ] 8.8 Write property test for handler exception isolation
  - **Property 44: Event handler exception isolation**
  - **Validates: Requirements 11.6**

- [ ] 9. Implement authentication service
  - _Requirements: 3.1, 3.4, 3.5, 3.6, 4.1, 4.2, 4.3, 5.1, 5.2, 5.3, 5.5, 6.3_

- [x] 9.1 Create LoginRequest and LoginResult structures




  - Define LoginRequest with identifier, password, rememberMe, csrfToken, ipAddress
  - Define LoginResult with success, identity, rememberMeToken, errorCode, errorMessage
  - _Requirements: 3.1, 3.5_

- [x] 9.2 Create AuthenticationService class





  - Implement login method that orchestrates the login flow
  - Integrate CSRF validation, rate limiting, credential validation
  - Create authenticated session on success
  - Generate remember-me token if requested
  - Trigger appropriate authentication events
  - Implement logout method that clears session and invalidates tokens
  - Implement authenticateBySession method for session-based auth
  - Implement authenticateByRememberMeToken method for token-based auth
  - Add invalidateUserSessions method for account state changes
  - _Requirements: 3.1, 3.4, 3.5, 3.6, 4.1, 4.2, 4.3, 5.1, 5.2, 5.3, 5.5, 6.3_

- [ ] 9.3 Write property test for session creation on login
  - **Property 10: Session creation on successful login**
  - **Validates: Requirements 3.4, 4.1**

- [ ] 9.4 Write property test for success response
  - **Property 11: Success response on authentication**
  - **Validates: Requirements 3.5**

- [ ] 9.5 Write property test for generic error messages
  - **Property 12: Generic error messages for login failures**
  - **Validates: Requirements 3.6, 12.1, 12.2**

- [ ] 9.6 Write property test for user identity retrieval
  - **Property 13: User identity retrieval from session**
  - **Validates: Requirements 4.2, 4.3**

- [ ] 9.7 Write property test for expired session
  - **Property 14: Expired session clears authentication**
  - **Validates: Requirements 4.4**

- [ ] 9.8 Write property test for session invalidation
  - **Property 15: Account state change invalidates sessions**
  - **Validates: Requirements 4.5, 10.3**

- [ ] 9.9 Write property test for logout removes auth data
  - **Property 16: Logout removes authentication data**
  - **Validates: Requirements 5.1**

- [ ] 9.10 Write property test for logout destroys session
  - **Property 17: Logout destroys session**
  - **Validates: Requirements 5.2**

- [ ] 9.11 Write property test for session ID regeneration
  - **Property 18: Session ID regeneration on logout**
  - **Validates: Requirements 5.3**

- [ ] 9.12 Write property test for token invalidation on logout
  - **Property 19: Remember-me token invalidation on logout**
  - **Validates: Requirements 5.5**

- [ ] 9.13 Write property test for remember-me fallback
  - **Property 22: Remember-me fallback authentication**
  - **Validates: Requirements 6.3**

- [x] 9.14 Write unit test for logout redirect




  - Test that logout redirects to configured post-logout URL
  - _Requirements: 5.4_

- [ ] 10. Implement authentication middleware
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5_

- [x] 10.1 Create AuthenticationMiddleware class




  - Implement handleRequest method that checks authentication before controller
  - Check session for authenticated user identity
  - Fall back to remember-me token if no session
  - Attach user identity to request if authenticated
  - Reject unauthenticated requests with 401 and redirect to login
  - Reject disabled/locked accounts with 403
  - Add requireAuth configuration flag
  - Provide static getUser method to retrieve identity from request
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5_

- [ ] 10.2 Write property test for authentication check
  - **Property 20: Authentication check on protected routes**
  - **Validates: Requirements 6.1**

- [ ] 10.3 Write property test for authenticated request proceeds
  - **Property 21: Authenticated requests proceed with identity**
  - **Validates: Requirements 6.2**

- [ ] 10.4 Write property test for unauthenticated rejection
  - **Property 23: Unauthenticated requests rejected**
  - **Validates: Requirements 6.4**

- [ ] 11. Implement login controller
  - _Requirements: 3.1, 3.5, 5.4, 8.1_

- [x] 11.1 Create LoginController class




  - Extend BaseController
  - Implement showLoginForm method that renders login page with CSRF token
  - Implement processLogin method that handles POST /login
  - Parse login credentials from request
  - Call AuthenticationService.login
  - Set remember-me cookie if token provided
  - Redirect to post-login URL on success or return JSON
  - Return error response on failure
  - Implement processLogout method that handles POST /logout
  - Call AuthenticationService.logout
  - Clear remember-me cookie
  - Redirect to post-logout URL
  - _Requirements: 3.1, 3.5, 5.4, 8.1_

- [x] 11.2 Write integration test for login flow





  - Test complete flow from form render to successful login
  - _Requirements: 3.1, 3.4, 3.5_

- [x] 11.3 Write integration test for logout flow





  - Test complete logout flow with session destruction
  - _Requirements: 5.1, 5.2, 5.3, 5.4_

- [ ] 12. Implement authentication configuration
  - _Requirements: 13.1, 13.2, 13.3, 13.4, 13.5, 13.6, 13.7_

- [x] 12.1 Create AuthConfig structure




  - Define struct with all authentication configuration fields
  - Add static load method that reads from ConfigLoader
  - Implement validate method to check configuration correctness
  - Provide secure default values for all settings
  - _Requirements: 13.1, 13.2, 13.3, 13.4, 13.5, 13.6, 13.7_

- [ ] 12.2 Write property test for configuration completeness
  - **Property 48: Configuration completeness**
  - **Validates: Requirements 13.2, 13.3, 13.4, 13.5, 13.6**

- [ ] 12.3 Write property test for configuration defaults
  - **Property 49: Configuration defaults for missing values**
  - **Validates: Requirements 13.7**

- [x] 12.4 Write unit test for configuration loading





  - Test that configuration is loaded from file on initialization
  - _Requirements: 13.1_

- [ ] 13. Implement error handling and messaging
  - _Requirements: 12.1, 12.2, 12.3, 12.4, 12.5_

- [x] 13.1 Create authentication exception classes




  - Define AuthenticationException base class
  - Create InvalidCredentialsException
  - Create AccountLockedException with lockedUntil field
  - Create AccountDisabledException
  - Create RateLimitExceededException with retryAfter field
  - Create CSRFTokenMismatchException
  - _Requirements: 12.1, 12.3, 12.4_

- [x] 13.2 Implement error response formatting




  - Add method to format authentication errors as JSON
  - Ensure generic messages for credential failures
  - Include specific details for locked accounts and rate limiting
  - _Requirements: 12.1, 12.3, 12.4_

- [ ] 13.3 Write property test for specific error messages
  - **Property 45: Specific error for locked/disabled accounts**
  - **Validates: Requirements 12.3**

- [ ] 13.4 Write property test for rate limit error
  - **Property 46: Rate limit error with retry time**
  - **Validates: Requirements 12.4**

- [ ] 13.5 Write property test for error logging
  - **Property 47: Detailed error logging without client exposure**
  - **Validates: Requirements 12.5**

- [ ] 14. Implement account state management
  - _Requirements: 10.1, 10.2, 10.3, 10.4, 10.5_

- [x] 14.1 Add account state management methods to UserRepository




  - Ensure updateAccountState method properly sets flags
  - Ensure setLockedUntil method sets lock expiration
  - _Requirements: 10.1, 10.2_

- [x] 14.2 Integrate account state checks in authentication flow





  - Ensure CredentialValidator checks account state
  - Ensure AuthenticationService invalidates sessions on state change
  - _Requirements: 10.1, 10.2, 10.3_

- [ ] 14.3 Write property test for re-enabled account
  - **Property 38: Re-enabled account allows login**
  - **Validates: Requirements 10.5**

- [x] 14.4 Write unit test for soft-lock expiration





  - Test that accounts automatically unlock after timeout
  - _Requirements: 10.4_

- [ ] 15. Create example authentication views
  - _Requirements: 3.1, 8.1_

- [x] 15.1 Create login form template





  - Create HTML form with username/email and password fields
  - Add remember-me checkbox
  - Include CSRF token hidden field
  - Add error message display area
  - Style with basic CSS
  - _Requirements: 3.1, 8.1_

- [x] 15.2 Create authentication layout template





  - Create layout for authentication pages
  - Include common header and footer
  - Add styling for authentication forms
  - _Requirements: 3.1_

- [ ] 16. Integrate authentication with framework
  - _Requirements: All_

- [x] 16.1 Register authentication services in service container





  - Register PasswordHasher as singleton
  - Register UserRepository as singleton
  - Register CredentialValidator as singleton
  - Register RateLimiter as singleton
  - Register RememberMeTokenRepository as singleton
  - Register AuthEventDispatcher as singleton
  - Register AuthenticationService as singleton
  - Load AuthConfig and pass to services
  - _Requirements: All_

- [x] 16.2 Register authentication routes





  - Add GET /login route to LoginController.showLoginForm
  - Add POST /login route to LoginController.processLogin
  - Add POST /logout route to LoginController.processLogout
  - _Requirements: 3.1, 5.4_

- [x] 16.3 Add authentication middleware to protected routes





  - Apply AuthenticationMiddleware to dashboard and admin routes
  - Configure login redirect URL
  - _Requirements: 6.1, 6.2, 6.4_

- [x] 16.4 Register default authentication event handlers





  - Add handler for LOGIN_SUCCESS to log successful logins
  - Add handler for LOGIN_FAILURE to log failed attempts
  - Add handler for ACCOUNT_LOCKED to log account locks
  - _Requirements: 11.1, 11.2, 11.4_

- [x] 17. Write integration tests for complete authentication system





  - _Requirements: All_

- [x] 17.1 Write integration test for complete login flow


  - Test user registration, login, session creation, and protected route access
  - _Requirements: 1.1, 3.1, 3.4, 4.1, 6.1, 6.2_

- [x] 17.2 Write integration test for remember-me flow


  - Test login with remember-me, logout, and re-authentication via token
  - _Requirements: 7.1, 7.2, 7.5, 7.6_

- [x] 17.3 Write integration test for rate limiting


  - Test multiple failed login attempts and rate limit enforcement
  - _Requirements: 9.1, 9.2, 9.3, 9.4, 9.5_

- [x] 17.4 Write integration test for account locking


  - Test account lock after failed attempts and unlock after timeout
  - _Requirements: 10.1, 10.2, 10.4, 10.5_

- [x] 17.5 Write integration test for CSRF protection


  - Test that requests without valid CSRF tokens are rejected
  - _Requirements: 8.1, 8.2, 8.3, 8.4_

- [-] 18. Create authentication documentation



  - _Requirements: All_

- [x] 18.1 Write authentication setup guide


  - Document database schema setup
  - Explain configuration options
  - Provide example service registration code
  - Show how to protect routes with middleware
  - _Requirements: All_

- [x] 18.2 Write authentication API documentation





  - Document all public classes and methods
  - Provide usage examples for each component
  - Document event hooks and how to register handlers
  - Explain security best practices
  - _Requirements: All_

- [x] 18.3 Write authentication security guide





  - Document password hashing configuration
  - Explain rate limiting strategies
  - Describe CSRF protection implementation
  - Provide guidance on remember-me token security
  - _Requirements: 2.1, 8.1, 9.1, 7.1_

- [ ] 19. Final checkpoint - Ensure all tests pass
  - Ensure all tests pass, ask the user if questions arise.
