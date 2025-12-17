# Authentication Security Guide

## Overview

This guide provides comprehensive security guidance for the Poco Web Framework authentication system. It covers password hashing configuration, rate limiting strategies, CSRF protection implementation, and remember-me token security best practices.

**Requirements Covered:** 2.1, 8.1, 9.1, 7.1

## Table of Contents

1. [Password Hashing Security](#password-hashing-security)
2. [Rate Limiting Strategies](#rate-limiting-strategies)
3. [CSRF Protection Implementation](#csrf-protection-implementation)
4. [Remember-Me Token Security](#remember-me-token-security)
5. [Security Checklist](#security-checklist)
6. [Common Vulnerabilities and Mitigations](#common-vulnerabilities-and-mitigations)
7. [Security Monitoring](#security-monitoring)

---

## Password Hashing Security

**Requirement 2.1:** Password hashing must use slow algorithms resistant to brute force attacks.

### Algorithm Selection

The authentication system supports two secure password hashing algorithms:

#### bcrypt (Recommended for Most Applications)

```yaml
# config/auth.yaml
authentication:
  password:
    algorithm: "bcrypt"
    cost: 12  # Recommended: 12-14
```

**Characteristics:**
- Industry-standard algorithm with proven security track record
- Automatically includes salt in hash output
- Cost factor controls computational complexity
- Resistant to GPU-based attacks

**Cost Factor Guidelines:**

| Cost | Time (approx) | Security Level | Use Case |
|------|---------------|----------------|----------|
| 10   | ~100ms        | Minimum        | Development only |
| 12   | ~250ms        | Good           | Standard applications |
| 13   | ~500ms        | Better         | High-security applications |
| 14   | ~1000ms       | Best           | Maximum security (may impact UX) |

**Recommendation:** Use cost factor 12 for most applications. Increase to 13-14 for high-security environments where login performance is less critical.

#### Argon2 (Recommended for High-Security Applications)

```yaml
# config/auth.yaml
authentication:
  password:
    algorithm: "argon2"
    cost: 14  # Memory cost in KiB
```

**Characteristics:**
- Winner of Password Hashing Competition (2015)
- Memory-hard algorithm resistant to GPU and ASIC attacks
- Configurable memory, time, and parallelism parameters
- Best protection against modern hardware attacks

**Cost Factor Guidelines:**

| Cost | Memory | Security Level | Use Case |
|------|--------|----------------|----------|
| 12   | 4 MiB  | Minimum        | Development only |
| 14   | 16 MiB | Good           | Standard applications |
| 16   | 64 MiB | Better         | High-security applications |
| 18   | 256 MiB| Best           | Maximum security |

**Recommendation:** Use cost factor 14 for most applications. Increase to 16-18 for high-security environments.

### Implementation Example

```cpp
#include "PasswordHasher.h"

// Create hasher with bcrypt
PasswordHasher hasher(PasswordHasher::Algorithm::BCRYPT, 12);

// Hash a password (automatic salt generation)
std::string hash = hasher.hash("userPassword123");
// Result: $2b$12$randomSalt...hashedPassword

// Verify password (constant-time comparison)
bool isValid = hasher.verify("userPassword123", hash);

// Check if hash needs rehashing (algorithm or cost changed)
if (hasher.needsRehash(hash)) {
    std::string newHash = hasher.hash(password);
    userRepo->updatePasswordHash(userId, newHash);
}
```

### Security Best Practices


#### 1. Never Store Plaintext Passwords

```cpp
// ❌ WRONG - Never do this
userRepo->create(user, password);

// ✅ CORRECT - Always hash passwords
std::string hash = hasher.hash(password);
userRepo->create(user, hash);
```

#### 2. Use Unique Salts (Automatic)

The PasswordHasher automatically generates a unique salt for each password:

```cpp
std::string hash1 = hasher.hash("password123");
std::string hash2 = hasher.hash("password123");
// hash1 != hash2 (different salts)
```

**Why this matters:** Prevents rainbow table attacks and makes it impossible to identify users with the same password.

#### 3. Use Constant-Time Comparison

The PasswordHasher uses constant-time comparison to prevent timing attacks:

```cpp
// Internally uses constant-time comparison
bool isValid = hasher.verify(password, hash);
```

**Why this matters:** Prevents attackers from using timing differences to guess passwords character by character.

#### 4. Rehash on Algorithm/Cost Changes

When you upgrade your hashing algorithm or increase the cost factor:

```cpp
// During login, after successful password verification
if (hasher.needsRehash(storedHash)) {
    std::string newHash = hasher.hash(password);
    userRepo->updatePasswordHash(userId, newHash);
}
```

#### 5. Invalidate Sessions on Password Change

```cpp
// When user changes password
userRepo->updatePasswordHash(userId, newHash);
tokenRepo->invalidateUserTokens(userId);  // Invalidate remember-me tokens
authService->invalidateUserSessions(userId);  // Invalidate all sessions
```

### Common Mistakes to Avoid


**❌ Using Fast Hash Algorithms**
```cpp
// NEVER use MD5, SHA1, or SHA256 for passwords
std::string hash = md5(password);  // Vulnerable to brute force
```

**❌ Using Same Salt for All Passwords**
```cpp
// NEVER reuse salts
std::string salt = "my_app_salt";
std::string hash = bcrypt(password + salt);  // Vulnerable to rainbow tables
```

**❌ Not Using Constant-Time Comparison**
```cpp
// NEVER use string comparison for password verification
if (hash == storedHash) {  // Vulnerable to timing attacks
    // ...
}
```

**❌ Setting Cost Factor Too Low**
```yaml
# NEVER use cost factors below 10
authentication:
  password:
    algorithm: "bcrypt"
    cost: 8  # Too weak!
```

---

## Rate Limiting Strategies

**Requirement 9.1:** Rate limiting must track and limit authentication attempts to prevent brute force attacks.

### Configuration

```yaml
# config/auth.yaml
authentication:
  rate_limiting:
    max_attempts: 5              # Failed attempts before rate limiting
    backoff_strategy: "exponential"  # or "linear"
    reset_timeout: 900           # 15 minutes in seconds
```

### Backoff Strategies

#### Exponential Backoff (Recommended)

Delays increase exponentially with each failed attempt:

| Attempt | Delay |
|---------|-------|
| 1-5     | None  |
| 6       | 30s   |
| 7       | 60s   |
| 8       | 120s  |
| 9       | 240s  |
| 10+     | 480s  |

**Advantages:**
- Quickly becomes prohibitive for attackers
- Minimal impact on legitimate users who mistype once or twice
- Effective against automated attacks


**Configuration:**
```yaml
authentication:
  rate_limiting:
    max_attempts: 5
    backoff_strategy: "exponential"
    reset_timeout: 900
```

#### Linear Backoff

Delays increase linearly with each failed attempt:

| Attempt | Delay |
|---------|-------|
| 1-5     | None  |
| 6       | 60s   |
| 7       | 120s  |
| 8       | 180s  |
| 9       | 240s  |
| 10+     | 300s  |

**Advantages:**
- More predictable for users
- Easier to communicate retry times

**Configuration:**
```yaml
authentication:
  rate_limiting:
    max_attempts: 5
    backoff_strategy: "linear"
    reset_timeout: 900
```

### Dual-Tracking: IP and Username

The rate limiter tracks attempts by **both** IP address and username:

```cpp
// Check rate limits before authentication
RateLimitResult result = rateLimiter->checkLimit(
    request.getClientIP(),  // IP-based tracking
    username                // Username-based tracking
);

if (!result.allowed) {
    response.setStatus(429);
    response.json({
        {"error", "Too many login attempts"},
        {"retry_after", result.backoffSeconds}
    });
    return;
}
```

**Why dual-tracking?**
- **IP tracking:** Prevents attacks from a single source
- **Username tracking:** Prevents distributed attacks targeting specific accounts

### Implementation Example

```cpp
#include "RateLimiter.h"

// Configure rate limiter
rateLimiter->setMaxAttempts(5);
rateLimiter->setBackoffStrategy("exponential");
rateLimiter->setResetTimeout(900);  // 15 minutes

// Before login attempt
RateLimitResult result = rateLimiter->checkLimit(ipAddress, username);
if (!result.allowed) {
    // Rate limit exceeded
    throw RateLimitExceededException(result.backoffSeconds);
}

// After failed login
rateLimiter->recordFailure(ipAddress, username);

// After successful login
rateLimiter->resetCounters(ipAddress, username);
```


### Security Best Practices

#### 1. Set Appropriate Thresholds

```yaml
# For standard applications
max_attempts: 5

# For high-security applications (more restrictive)
max_attempts: 3

# For public-facing applications (more lenient)
max_attempts: 10
```

#### 2. Use Exponential Backoff

Exponential backoff is more effective against automated attacks:

```yaml
backoff_strategy: "exponential"  # Recommended
```

#### 3. Set Reasonable Reset Timeouts

```yaml
# Standard: 15 minutes
reset_timeout: 900

# High-security: 30 minutes
reset_timeout: 1800

# Lenient: 5 minutes
reset_timeout: 300
```

#### 4. Monitor Rate Limit Events

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
    if (data.metadata.count("rate_limited")) {
        logger->warning("Rate limit triggered for IP: " + data.ipAddress);
        // Alert security team if threshold exceeded
    }
});
```

#### 5. Implement Account Locking

After excessive failed attempts, temporarily lock the account:

```cpp
// After max_attempts exceeded
if (attemptCount > maxAttempts) {
    Poco::DateTime lockUntil = Poco::DateTime() + Poco::Timespan(0, 0, 30, 0, 0);
    userRepo->setLockedUntil(userId, lockUntil);
    dispatcher->dispatch(AuthEventData(AuthEvent::ACCOUNT_LOCKED, user));
}
```

#### 6. Clean Up Old Records

Run periodic cleanup to prevent database bloat:

```cpp
// In scheduled maintenance task (e.g., daily cron)
rateLimiter->cleanupExpiredRecords();
```

### Advanced Strategies

#### CAPTCHA Integration

Add CAPTCHA after multiple failed attempts:

```cpp
if (attemptCount >= 3) {
    // Require CAPTCHA verification
    if (!verifyCaptcha(request.getParam("captcha_response"))) {
        throw AuthenticationException("CAPTCHA verification failed");
    }
}
```


#### IP Reputation Services

Integrate with IP reputation services to block known malicious IPs:

```cpp
if (isKnownMaliciousIP(ipAddress)) {
    throw AuthenticationException("Access denied");
}
```

#### Geolocation-Based Alerts

Alert users when login attempts come from unusual locations:

```cpp
std::string userCountry = getUserLastKnownCountry(userId);
std::string attemptCountry = getCountryFromIP(ipAddress);

if (userCountry != attemptCountry) {
    sendSecurityAlert(user->getEmail(), "Login from " + attemptCountry);
}
```

---

## CSRF Protection Implementation

**Requirement 8.1:** CSRF protection must be implemented on all state-changing authentication endpoints.

### How CSRF Protection Works

1. **Token Generation:** Server generates unique token per session
2. **Token Storage:** Token stored in session on server side
3. **Token Transmission:** Token sent to client in form (hidden field)
4. **Token Validation:** Server validates token matches session on POST

### Configuration

CSRF protection is automatically enabled for authentication endpoints. No configuration required.

### Implementation Example

#### Server-Side: Generate Token

```cpp
#include "CSRFProtection.h"

// In LoginController::showLoginForm()
std::string csrfToken = csrfProtection->generateToken(session);
_response->setVar("csrf_token", csrfToken);
render("login");
```

#### Client-Side: Include Token in Form

```html
<!-- login.html -->
<form method="POST" action="/login">
    <input type="hidden" name="csrf_token" value="{{csrf_token}}">
    
    <input type="text" name="identifier" placeholder="Username or Email">
    <input type="password" name="password" placeholder="Password">
    <input type="checkbox" name="remember_me" value="1"> Remember Me
    
    <button type="submit">Login</button>
</form>
```

#### Server-Side: Validate Token

```cpp
// In LoginController::processLogin()
std::string csrfToken = _request->getParam("csrf_token");

if (!csrfProtection->validateToken(session, csrfToken)) {
    throw CSRFTokenMismatchException();
}

// Proceed with login...
```


### Security Best Practices

#### 1. Protect All State-Changing Endpoints

```cpp
// ✅ CORRECT - Validate CSRF on all POST/PUT/DELETE
POST /login    -> Validate CSRF
POST /logout   -> Validate CSRF
POST /password-reset -> Validate CSRF

// ✅ CORRECT - No CSRF needed on GET (read-only)
GET /login     -> No CSRF validation
GET /dashboard -> No CSRF validation
```

#### 2. Use Unique Tokens Per Session

```cpp
// ✅ CORRECT - Generate new token for each session
std::string token = csrfProtection->generateToken(session);

// ❌ WRONG - Never reuse tokens across sessions
static std::string globalToken = "fixed_token";  // Vulnerable!
```

#### 3. Store Tokens in Session, Not Cookies

```cpp
// ✅ CORRECT - Store in server-side session
session.set("csrf_token", token);

// ❌ WRONG - Never store in cookie (defeats purpose)
response.setCookie("csrf_token", token);  // Vulnerable!
```

#### 4. Use Constant-Time Comparison

```cpp
// The CSRFProtection class uses constant-time comparison internally
bool isValid = csrfProtection->validateToken(session, token);
```

#### 5. Regenerate Tokens After Login

```cpp
// After successful login
csrfProtection->regenerateToken(session);
```

### AJAX/API Considerations

For AJAX requests, include CSRF token in request headers:

```javascript
// Client-side JavaScript
fetch('/login', {
    method: 'POST',
    headers: {
        'Content-Type': 'application/json',
        'X-CSRF-Token': csrfToken
    },
    body: JSON.stringify({
        identifier: username,
        password: password
    })
});
```

```cpp
// Server-side validation
std::string csrfToken = _request->getHeader("X-CSRF-Token");
if (!csrfProtection->validateToken(session, csrfToken)) {
    throw CSRFTokenMismatchException();
}
```

### Common Mistakes to Avoid

**❌ Not Validating CSRF on State-Changing Endpoints**
```cpp
// WRONG - Missing CSRF validation
void processLogin() {
    // Directly process login without CSRF check
    authService->login(request, session);  // Vulnerable!
}
```


**❌ Using GET Requests for State Changes**
```cpp
// WRONG - State changes should use POST
GET /logout  // Vulnerable to CSRF via image tags
```

**❌ Accepting CSRF Token from Cookie**
```cpp
// WRONG - Token should come from form/header, not cookie
std::string token = request.getCookie("csrf_token");  // Vulnerable!
```

**❌ Not Using Constant-Time Comparison**
```cpp
// WRONG - String comparison vulnerable to timing attacks
if (token == sessionToken) {  // Vulnerable!
    // ...
}
```

---

## Remember-Me Token Security

**Requirement 7.1:** Remember-me tokens must be cryptographically secure and properly protected.

### How Remember-Me Tokens Work

1. **Generation:** Server generates cryptographically secure random token
2. **Hashing:** Token is hashed before storage (like passwords)
3. **Cookie:** Raw token sent to client as long-lived cookie
4. **Verification:** On subsequent requests, token is verified against hash
5. **Rotation:** Token is rotated after each use to prevent theft

### Configuration

```yaml
# config/auth.yaml
authentication:
  cookie:
    remember_me_name: "remember_me"
    remember_me_lifetime: 2592000  # 30 days in seconds
    secure: true                   # Only send over HTTPS
    http_only: true                # Prevent JavaScript access
```

### Implementation Example

#### Generate and Store Token

```cpp
#include "RememberMeTokenRepository.h"

// After successful login with remember_me=true
if (request.getParam("remember_me") == "1") {
    // Generate token (returns raw token for cookie)
    std::string rawToken = tokenRepo->createToken(userId, 2592000);
    
    // Set cookie with security flags
    response.setCookie(
        "remember_me",           // Cookie name
        rawToken,                // Raw token value
        2592000,                 // Lifetime (30 days)
        true,                    // Secure (HTTPS only)
        true                     // HttpOnly (no JavaScript access)
    );
}
```

#### Verify Token

```cpp
// On subsequent requests without session
std::string token = request.getCookie("remember_me");
if (!token.empty()) {
    auto userId = tokenRepo->verifyToken(token);
    if (userId.has_value()) {
        // Token valid - authenticate user
        auto user = userRepo->findById(userId.value());
        session.set("user_id", user->getId());
        
        // Rotate token for security
        std::string newToken = tokenRepo->rotateToken(token);
        response.setCookie("remember_me", newToken, 2592000, true, true);
    }
}
```


### Security Best Practices

#### 1. Always Hash Tokens Before Storage

```cpp
// ✅ CORRECT - Hash token before storage (done automatically)
std::string rawToken = tokenRepo->createToken(userId);
// Internally: stores hash(rawToken), returns rawToken

// ❌ WRONG - Never store raw tokens
db->execute("INSERT INTO tokens (token) VALUES (?)", rawToken);  // Vulnerable!
```

#### 2. Use Cryptographically Secure Random Generation

The RememberMeTokenRepository uses cryptographically secure random generation:

```cpp
// Internally uses Poco::Random with secure seed
std::string generateRandomToken() {
    Poco::Random random;
    random.seed();
    // Generate 32 bytes of random data
    std::vector<unsigned char> bytes(32);
    for (auto& byte : bytes) {
        byte = random.next(256);
    }
    return base64Encode(bytes);
}
```

#### 3. Set Secure and HttpOnly Flags

```cpp
// ✅ CORRECT - Use security flags
response.setCookie("remember_me", token, lifetime, 
    true,   // Secure: only send over HTTPS
    true    // HttpOnly: prevent JavaScript access
);

// ❌ WRONG - Missing security flags
response.setCookie("remember_me", token, lifetime);  // Vulnerable to XSS!
```

#### 4. Rotate Tokens After Each Use

```cpp
// ✅ CORRECT - Rotate token on each use
std::string newToken = tokenRepo->rotateToken(oldToken);
response.setCookie("remember_me", newToken, lifetime, true, true);

// ❌ WRONG - Reusing same token
// If token is stolen, attacker has permanent access
```

**Why rotation matters:** If a token is stolen, it becomes invalid after the legitimate user's next login, limiting the window of vulnerability.

#### 5. Invalidate Tokens on Security Events

```cpp
// On password change
userRepo->updatePasswordHash(userId, newHash);
tokenRepo->invalidateUserTokens(userId);  // Invalidate all tokens

// On logout
tokenRepo->invalidateToken(token);
response.clearCookie("remember_me");

// On account disable/lock
userRepo->updateAccountState(userId, false, false, true);
tokenRepo->invalidateUserTokens(userId);
```

#### 6. Set Appropriate Token Lifetime

```yaml
# Standard: 30 days
remember_me_lifetime: 2592000

# High-security: 7 days
remember_me_lifetime: 604800

# Lenient: 90 days
remember_me_lifetime: 7776000
```


#### 7. Clean Up Expired Tokens

```cpp
// In scheduled maintenance task (e.g., daily cron)
tokenRepo->cleanupExpiredTokens();
```

#### 8. Use HTTPS in Production

```yaml
# Development (HTTP allowed)
authentication:
  cookie:
    secure: false

# Production (HTTPS required)
authentication:
  cookie:
    secure: true
```

### Token Theft Mitigation

#### Scenario: Token Stolen via Network Sniffing

**Mitigation:** Use HTTPS with `secure: true` flag

```yaml
authentication:
  cookie:
    secure: true  # Cookie only sent over HTTPS
```

#### Scenario: Token Stolen via XSS Attack

**Mitigation:** Use `http_only: true` flag to prevent JavaScript access

```yaml
authentication:
  cookie:
    http_only: true  # JavaScript cannot access cookie
```

#### Scenario: Token Stolen and Used by Attacker

**Mitigation:** Token rotation invalidates stolen token after legitimate use

```cpp
// Legitimate user logs in -> token rotated
std::string newToken = tokenRepo->rotateToken(oldToken);
// Attacker's stolen token is now invalid
```

#### Scenario: Token Compromised in Database Breach

**Mitigation:** Tokens are hashed, so raw tokens cannot be recovered

```cpp
// Database contains only hashes
// Even if database is breached, attacker cannot use tokens
```

### Common Mistakes to Avoid

**❌ Storing Raw Tokens in Database**
```cpp
// WRONG - Never store raw tokens
db->execute("INSERT INTO tokens (user_id, token) VALUES (?, ?)", 
    userId, rawToken);  // Vulnerable!
```

**❌ Not Using Secure/HttpOnly Flags**
```cpp
// WRONG - Missing security flags
response.setCookie("remember_me", token, lifetime);  // Vulnerable!
```

**❌ Not Rotating Tokens**
```cpp
// WRONG - Reusing same token forever
// Stolen token remains valid indefinitely
```

**❌ Using Predictable Token Generation**
```cpp
// WRONG - Predictable tokens
std::string token = std::to_string(userId) + "_" + std::to_string(time(0));
```

**❌ Not Invalidating Tokens on Security Events**
```cpp
// WRONG - Tokens remain valid after password change
userRepo->updatePasswordHash(userId, newHash);
// Should also: tokenRepo->invalidateUserTokens(userId);
```


---

## Security Checklist

Use this checklist to verify your authentication system is properly secured:

### Password Security

- [ ] Using bcrypt or Argon2 for password hashing
- [ ] Cost factor set to 12 or higher
- [ ] Unique salt generated for each password (automatic)
- [ ] Constant-time comparison used for verification (automatic)
- [ ] Password hashes never logged or exposed
- [ ] Passwords rehashed when algorithm/cost changes
- [ ] Sessions invalidated on password change
- [ ] Remember-me tokens invalidated on password change

### Rate Limiting

- [ ] Rate limiting enabled on login endpoint
- [ ] Max attempts set to reasonable value (3-10)
- [ ] Backoff strategy configured (exponential recommended)
- [ ] Reset timeout configured (15-30 minutes)
- [ ] Both IP and username tracking enabled
- [ ] Rate limit events logged and monitored
- [ ] Expired records cleaned up periodically

### CSRF Protection

- [ ] CSRF tokens generated for login forms
- [ ] CSRF tokens validated on all POST/PUT/DELETE requests
- [ ] Tokens stored in session, not cookies
- [ ] Tokens unique per session
- [ ] Constant-time comparison used (automatic)
- [ ] Tokens regenerated after login
- [ ] GET requests never used for state changes

### Remember-Me Tokens

- [ ] Tokens generated using cryptographically secure random
- [ ] Tokens hashed before storage (automatic)
- [ ] Secure flag enabled (HTTPS only)
- [ ] HttpOnly flag enabled (no JavaScript access)
- [ ] Token lifetime set appropriately (7-90 days)
- [ ] Tokens rotated after each use
- [ ] Tokens invalidated on logout
- [ ] Tokens invalidated on password change
- [ ] Tokens invalidated on account state change
- [ ] Expired tokens cleaned up periodically

### General Security

- [ ] HTTPS enabled in production
- [ ] Session IDs regenerated on login
- [ ] Session IDs regenerated on logout
- [ ] Account locking implemented for excessive failures
- [ ] Audit logging enabled for security events
- [ ] Error messages don't reveal user existence
- [ ] Database uses prepared statements (SQL injection prevention)
- [ ] Input validation on all user inputs
- [ ] XSS protection enabled (input sanitization)


---

## Common Vulnerabilities and Mitigations

### 1. Brute Force Attacks

**Vulnerability:** Attacker tries many password combinations

**Mitigation:**
- Rate limiting with exponential backoff
- Account locking after excessive failures
- CAPTCHA after multiple failures
- Monitor and alert on suspicious patterns

```cpp
// Implemented automatically by RateLimiter
RateLimitResult result = rateLimiter->checkLimit(ipAddress, username);
if (!result.allowed) {
    throw RateLimitExceededException(result.backoffSeconds);
}
```

### 2. Credential Stuffing

**Vulnerability:** Attacker uses leaked credentials from other sites

**Mitigation:**
- Rate limiting (limits effectiveness)
- Monitor for unusual login patterns
- Implement device fingerprinting
- Alert users of logins from new locations

```cpp
// Monitor login patterns
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    if (isNewDevice(data.user->getId(), data.userAgent)) {
        sendSecurityAlert(data.user->getEmail(), "New device login detected");
    }
});
```

### 3. Session Fixation

**Vulnerability:** Attacker sets victim's session ID to known value

**Mitigation:**
- Regenerate session ID on login
- Regenerate session ID on logout
- Regenerate session ID on privilege escalation

```cpp
// Implemented automatically by AuthenticationService
void login(const LoginRequest& request, Session& session) {
    // ... validate credentials ...
    session.regenerateId();  // Prevent session fixation
    session.set("user_id", user->getId());
}
```

### 4. Session Hijacking

**Vulnerability:** Attacker steals session cookie

**Mitigation:**
- Use HTTPS (secure flag on cookies)
- Use HttpOnly flag (prevent JavaScript access)
- Implement session timeout
- Bind session to IP address (optional)
- Bind session to user agent (optional)

```yaml
# Secure session configuration
authentication:
  cookie:
    secure: true
    http_only: true
```

### 5. CSRF Attacks

**Vulnerability:** Attacker tricks user into submitting malicious request

**Mitigation:**
- CSRF tokens on all state-changing requests
- SameSite cookie attribute
- Verify Origin/Referer headers

```cpp
// Implemented automatically by CSRFProtection
if (!csrfProtection->validateToken(session, csrfToken)) {
    throw CSRFTokenMismatchException();
}
```


### 6. Timing Attacks

**Vulnerability:** Attacker uses response time to guess passwords

**Mitigation:**
- Constant-time password comparison
- Constant-time CSRF token comparison
- Generic error messages (don't reveal if username exists)

```cpp
// Implemented automatically by PasswordHasher
bool verify(const std::string& password, const std::string& hash) {
    // Uses constant-time comparison internally
    return constantTimeCompare(computedHash, hash);
}
```

### 7. Rainbow Table Attacks

**Vulnerability:** Attacker uses precomputed hash tables

**Mitigation:**
- Unique salt for each password (automatic)
- Slow hashing algorithm (bcrypt/Argon2)
- High cost factor

```cpp
// Unique salt generated automatically
std::string hash1 = hasher.hash("password");
std::string hash2 = hasher.hash("password");
// hash1 != hash2 (different salts)
```

### 8. Password Database Breach

**Vulnerability:** Attacker gains access to password database

**Mitigation:**
- Hash passwords with bcrypt/Argon2
- Use high cost factor
- Hash remember-me tokens
- Invalidate all sessions/tokens after breach
- Force password reset for all users

```cpp
// After detecting breach
void handleBreach() {
    // Invalidate all sessions
    sessionManager->invalidateAllSessions();
    
    // Invalidate all remember-me tokens
    db->execute("DELETE FROM remember_me_tokens");
    
    // Force password reset
    db->execute("UPDATE users SET password_reset_required = 1");
    
    // Notify users
    notifyAllUsers("Security breach detected. Please reset your password.");
}
```

### 9. User Enumeration

**Vulnerability:** Attacker determines which usernames exist

**Mitigation:**
- Generic error messages for login failures
- Same response time for valid/invalid usernames
- Rate limiting prevents mass enumeration

```cpp
// ✅ CORRECT - Generic error message
if (!user || !passwordValid) {
    return LoginResult{
        .success = false,
        .errorCode = "invalid_credentials",
        .errorMessage = "Invalid username or password"  // Generic
    };
}

// ❌ WRONG - Reveals username existence
if (!user) {
    return "Username not found";  // Reveals info!
}
if (!passwordValid) {
    return "Invalid password";  // Reveals username exists!
}
```


### 10. Account Takeover via Password Reset

**Vulnerability:** Attacker exploits weak password reset flow

**Mitigation:**
- Use cryptographically secure reset tokens
- Set short expiration (15-60 minutes)
- Invalidate token after use
- Require email verification
- Notify user of password change

```cpp
// Example password reset token generation
std::string generateResetToken(int userId) {
    // Generate secure random token
    std::string token = generateSecureRandom(32);
    
    // Hash and store with expiration
    std::string hash = hasher.hash(token);
    Poco::DateTime expires = Poco::DateTime() + Poco::Timespan(0, 1, 0, 0, 0); // 1 hour
    
    db->execute(
        "INSERT INTO password_reset_tokens (user_id, token_hash, expires_at) VALUES (?, ?, ?)",
        userId, hash, expires
    );
    
    return token;  // Send to user via email
}
```

---

## Security Monitoring

### Events to Monitor

#### 1. Failed Login Attempts

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
    logger->warning("Failed login attempt", {
        {"ip", data.ipAddress},
        {"username", data.metadata["username"]},
        {"reason", data.metadata["reason"]}
    });
    
    // Alert on excessive failures from single IP
    int failureCount = getRecentFailureCount(data.ipAddress);
    if (failureCount > 20) {
        alertSecurityTeam("Possible brute force attack from " + data.ipAddress);
    }
});
```

#### 2. Account Lockouts

```cpp
dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED, [](const AuthEventData& data) {
    logger->warning("Account locked", {
        {"user_id", data.user->getId()},
        {"username", data.user->getUsername()},
        {"ip", data.ipAddress}
    });
    
    // Notify user
    sendEmail(data.user->getEmail(), 
        "Your account has been temporarily locked due to multiple failed login attempts.");
});
```

#### 3. Successful Logins from New Locations

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
    std::string country = getCountryFromIP(data.ipAddress);
    std::string lastCountry = getUserLastCountry(data.user->getId());
    
    if (country != lastCountry) {
        logger->info("Login from new location", {
            {"user_id", data.user->getId()},
            {"country", country},
            {"ip", data.ipAddress}
        });
        
        // Notify user
        sendEmail(data.user->getEmail(),
            "New login detected from " + country);
    }
});
```


#### 4. Rate Limit Triggers

```cpp
dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
    if (data.metadata.count("rate_limited")) {
        logger->warning("Rate limit triggered", {
            {"ip", data.ipAddress},
            {"username", data.metadata["username"]},
            {"backoff_seconds", data.metadata["backoff_seconds"]}
        });
    }
});
```

#### 5. Password Changes

```cpp
dispatcher->registerHandler(AuthEvent::PASSWORD_CHANGED, [](const AuthEventData& data) {
    logger->info("Password changed", {
        {"user_id", data.user->getId()},
        {"ip", data.ipAddress}
    });
    
    // Notify user
    sendEmail(data.user->getEmail(),
        "Your password was recently changed. If this wasn't you, contact support immediately.");
});
```

#### 6. Remember-Me Token Usage

```cpp
dispatcher->registerHandler(AuthEvent::REMEMBER_ME_USED, [](const AuthEventData& data) {
    logger->info("Remember-me authentication", {
        {"user_id", data.user->getId()},
        {"ip", data.ipAddress}
    });
});
```

### Metrics to Track

#### Authentication Metrics

```cpp
// Track authentication success rate
double getAuthSuccessRate() {
    int totalAttempts = getTotalLoginAttempts();
    int successfulAttempts = getSuccessfulLoginAttempts();
    return (double)successfulAttempts / totalAttempts;
}

// Track average login time
double getAverageLoginTime() {
    // Measure time from request to response
    return calculateAverage(loginTimes);
}

// Track failed attempts by IP
std::map<std::string, int> getFailedAttemptsByIP() {
    return db->query("SELECT ip_address, COUNT(*) FROM login_attempts GROUP BY ip_address");
}
```

#### Security Metrics

```cpp
// Track account lockouts
int getAccountLockoutCount(Poco::DateTime since) {
    return db->queryInt(
        "SELECT COUNT(*) FROM auth_audit_log WHERE event_type = 'ACCOUNT_LOCKED' AND created_at > ?",
        since
    );
}

// Track rate limit triggers
int getRateLimitTriggerCount(Poco::DateTime since) {
    return db->queryInt(
        "SELECT COUNT(*) FROM login_attempts WHERE locked_until IS NOT NULL AND last_attempt > ?",
        since
    );
}

// Track unique IPs attempting login
int getUniqueIPCount(Poco::DateTime since) {
    return db->queryInt(
        "SELECT COUNT(DISTINCT ip_address) FROM login_attempts WHERE last_attempt > ?",
        since
    );
}
```


### Alerting Rules

#### Critical Alerts (Immediate Response)

```cpp
// 1. Excessive failed attempts from single IP (possible attack)
if (getFailedAttemptsFromIP(ipAddress, last15Minutes) > 50) {
    alertSecurityTeam("CRITICAL: Possible brute force attack from " + ipAddress);
}

// 2. Multiple account lockouts (possible distributed attack)
if (getAccountLockoutCount(lastHour) > 10) {
    alertSecurityTeam("CRITICAL: Multiple account lockouts detected");
}

// 3. Successful login after many failures (possible breach)
if (getFailedAttemptsForUser(userId, lastHour) > 20 && loginSuccessful) {
    alertSecurityTeam("CRITICAL: Successful login after many failures for user " + userId);
}
```

#### Warning Alerts (Investigation Required)

```cpp
// 1. Unusual login patterns
if (getLoginCountFromCountry(country, lastHour) > averageByFactor(10)) {
    alertSecurityTeam("WARNING: Unusual login volume from " + country);
}

// 2. High rate limit trigger rate
if (getRateLimitTriggerCount(lastHour) > 100) {
    alertSecurityTeam("WARNING: High rate limit trigger rate");
}

// 3. Failed login spike
if (getFailedLoginCount(lastHour) > averageByFactor(5)) {
    alertSecurityTeam("WARNING: Failed login spike detected");
}
```

### Logging Best Practices

#### What to Log

```cpp
// ✅ Log these events
- Login attempts (success and failure)
- Logout events
- Password changes
- Account state changes (lock, disable, enable)
- Rate limit triggers
- CSRF token mismatches
- Remember-me token usage
- Session creation and destruction

// ❌ Never log these
- Plaintext passwords
- Password hashes
- Raw remember-me tokens
- CSRF tokens
- Session IDs
```

#### Log Format

```cpp
// Structured logging with context
logger->info("Login attempt", {
    {"event", "login_attempt"},
    {"user_id", userId},
    {"username", username},
    {"ip", ipAddress},
    {"user_agent", userAgent},
    {"success", success},
    {"error_code", errorCode},
    {"timestamp", Poco::DateTimeFormatter::format(Poco::DateTime(), "%Y-%m-%d %H:%M:%S")}
});
```

#### Log Retention

```sql
-- Keep authentication logs for 90 days
DELETE FROM auth_audit_log WHERE created_at < datetime('now', '-90 days');

-- Keep critical security events longer (1 year)
DELETE FROM auth_audit_log 
WHERE created_at < datetime('now', '-365 days')
AND event_type NOT IN ('ACCOUNT_LOCKED', 'PASSWORD_CHANGED', 'BREACH_DETECTED');
```


---

## Production Deployment Checklist

Before deploying to production, verify:

### Infrastructure

- [ ] HTTPS enabled with valid SSL certificate
- [ ] TLS 1.2 or higher enforced
- [ ] HTTP Strict Transport Security (HSTS) enabled
- [ ] Secure cookie flags enabled (secure, httpOnly)
- [ ] Database connections encrypted
- [ ] Firewall rules configured
- [ ] Load balancer configured for session affinity (if applicable)

### Configuration

- [ ] Password cost factor set to 12 or higher
- [ ] Rate limiting enabled with appropriate thresholds
- [ ] CSRF protection enabled
- [ ] Remember-me tokens use secure/httpOnly flags
- [ ] Session timeout configured appropriately
- [ ] Account lockout duration configured
- [ ] All default passwords changed
- [ ] Debug mode disabled
- [ ] Error messages don't expose sensitive information

### Monitoring

- [ ] Authentication event logging enabled
- [ ] Log aggregation configured
- [ ] Alerting rules configured
- [ ] Security metrics dashboard created
- [ ] Incident response plan documented
- [ ] Security team contact information updated

### Testing

- [ ] Penetration testing completed
- [ ] Security audit completed
- [ ] Load testing completed
- [ ] Failover testing completed
- [ ] Backup and recovery tested

### Documentation

- [ ] Security policies documented
- [ ] Incident response procedures documented
- [ ] User security guidelines published
- [ ] Admin security guidelines published
- [ ] Compliance requirements verified

---

## Additional Resources

### Standards and Guidelines

- **OWASP Authentication Cheat Sheet**: https://cheatsheetseries.owasp.org/cheatsheets/Authentication_Cheat_Sheet.html
- **NIST Digital Identity Guidelines**: https://pages.nist.gov/800-63-3/
- **CWE-287: Improper Authentication**: https://cwe.mitre.org/data/definitions/287.html

### Password Hashing

- **bcrypt**: https://en.wikipedia.org/wiki/Bcrypt
- **Argon2**: https://en.wikipedia.org/wiki/Argon2
- **Password Hashing Competition**: https://password-hashing.net/

### Security Testing

- **OWASP Testing Guide**: https://owasp.org/www-project-web-security-testing-guide/
- **Burp Suite**: https://portswigger.net/burp
- **OWASP ZAP**: https://www.zaproxy.org/

### Framework Documentation

- **Design Document**: `.kiro/specs/authentication/design.md`
- **Requirements**: `.kiro/specs/authentication/requirements.md`
- **API Documentation**: `examples/AUTHENTICATION_API.md`
- **Setup Guide**: `examples/AUTHENTICATION_SETUP.md`

---

## Support

For security issues or questions:

1. Review this security guide
2. Check the API documentation
3. Review the design document
4. Consult OWASP resources
5. Contact your security team

**Never disclose security vulnerabilities publicly. Report them privately to your security team.**

