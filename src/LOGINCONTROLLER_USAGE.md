# LoginController Usage Guide

## Overview

The `LoginController` class handles user authentication flows including login form display, login processing, and logout. It integrates with `AuthenticationService` for credential validation, session management, and remember-me tokens.

## Requirements

The LoginController satisfies the following requirements:
- **3.1**: User login with credentials
- **3.5**: Success response or redirect on authentication
- **5.4**: Logout with redirect to post-logout URL
- **8.1**: CSRF token generation on form render

## Dependencies

The LoginController requires the following services to be registered in the service container:

1. **AuthenticationService**: Handles login/logout operations
2. **CSRFProtection**: Generates and validates CSRF tokens
3. **SessionManager**: Manages user sessions
4. **ConfigLoader** (optional): Provides configuration values

## Configuration

The LoginController uses the following configuration keys (with defaults):

```yaml
auth:
  cookie:
    remember_me_name: "remember_me"        # Cookie name for remember-me token
    remember_me_lifetime: 2592000          # Cookie lifetime in seconds (30 days)
    secure: true                           # Use secure flag (HTTPS only)
    http_only: true                        # Use httpOnly flag
  routes:
    post_login_redirect: "/dashboard"      # Redirect URL after successful login
    post_logout_redirect: "/"              # Redirect URL after logout
```

## Routes

Register the following routes in your application:

```cpp
// In your application bootstrap
router->addRoute("GET", "/login", "LoginController", "showLoginForm");
router->addRoute("POST", "/login", "LoginController", "processLogin");
router->addRoute("POST", "/logout", "LoginController", "processLogout");
```

## Service Registration

Register required services in your service container:

```cpp
// Register AuthenticationService
container.registerService<AuthenticationService>("AuthenticationService", [&]() {
    return std::make_shared<AuthenticationService>(
        container.resolve<CredentialValidator>("CredentialValidator"),
        container.resolve<SessionManager>("SessionManager"),
        container.resolve<RateLimiter>("RateLimiter"),
        container.resolve<RememberMeTokenRepository>("RememberMeTokenRepository"),
        container.resolve<CSRFProtection>("CSRFProtection"),
        container.resolve<AuthEventDispatcher>("AuthEventDispatcher")
    );
});

// Register CSRFProtection
container.registerService<CSRFProtection>("CSRFProtection", [&]() {
    return std::make_shared<CSRFProtection>(
        container.resolve<SessionManager>("SessionManager")
    );
});
```

## Usage Examples

### 1. Display Login Form

**GET /login**

The `showLoginForm` method renders the login page with a CSRF token:

```cpp
void LoginController::showLoginForm(const std::map<std::string, std::string>& params) {
    // Generates CSRF token and renders login view
}
```

The view receives:
- `title`: Page title
- `csrf_token`: CSRF token for form submission
- `error`: Error message (if any from previous attempt)

### 2. Process Login

**POST /login**

The `processLogin` method handles login requests:

**Form Parameters:**
- `identifier`: Username or email (required)
- `password`: User password (required)
- `remember_me`: "1", "true", or "on" to enable remember-me (optional)
- `csrf_token`: CSRF token from login form (required)

**Success Response:**

For HTML requests (form submission):
```
HTTP/1.1 302 Found
Location: /dashboard
Set-Cookie: remember_me=<token>; Max-Age=2592000; Path=/; HttpOnly; Secure
```

For JSON requests (AJAX):
```json
{
    "success": true,
    "redirect": "/dashboard"
}
```

**Error Response:**

For HTML requests:
```
HTTP/1.1 302 Found
Location: /login
```
(Error message stored in session and displayed on login page)

For JSON requests:
```json
{
    "success": false,
    "error": {
        "code": "invalid_credentials",
        "message": "Invalid username or password"
    }
}
```

**Error Codes:**
- `invalid_credentials`: Invalid username or password
- `account_locked`: Account is temporarily locked
- `account_disabled`: Account is disabled
- `rate_limit_exceeded`: Too many login attempts
- `csrf_token_mismatch`: Invalid CSRF token
- `internal_error`: Server error

**HTTP Status Codes:**
- `200`: Success (JSON response)
- `302`: Redirect (HTML response)
- `401`: Invalid credentials
- `403`: Account locked/disabled or CSRF mismatch
- `429`: Rate limit exceeded
- `500`: Internal error

### 3. Process Logout

**POST /logout**

The `processLogout` method handles logout requests:

```cpp
void LoginController::processLogout(const std::map<std::string, std::string>& params) {
    // Destroys session, clears cookies, and redirects
}
```

**Response:**
```
HTTP/1.1 302 Found
Location: /
Set-Cookie: remember_me=; Max-Age=0; Path=/
```

## Login View Template

Create a login view template at `examples/views/login.html`:

```html
{% extends "layout" %}

{% block content %}
<div style="max-width: 400px; margin: 2rem auto;">
    <h1>{{ title }}</h1>

    {% if error %}
    <div class="alert alert-error">
        {{ error }}
    </div>
    {% endif %}

    <form method="POST" action="/login">
        <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
        
        <div class="form-group">
            <label for="identifier">Username or Email</label>
            <input type="text" id="identifier" name="identifier" required>
        </div>
        
        <div class="form-group">
            <label for="password">Password</label>
            <input type="password" id="password" name="password" required>
        </div>
        
        <div class="form-group">
            <input type="checkbox" id="remember_me" name="remember_me" value="1">
            <label for="remember_me">Remember me</label>
        </div>
        
        <button type="submit">Login</button>
    </form>
</div>
{% endblock %}
```

## AJAX Login Example

For single-page applications, use AJAX to submit login requests:

```javascript
async function login(identifier, password, rememberMe) {
    const response = await fetch('/login', {
        method: 'POST',
        headers: {
            'Content-Type': 'application/x-www-form-urlencoded',
            'Accept': 'application/json'
        },
        body: new URLSearchParams({
            identifier: identifier,
            password: password,
            remember_me: rememberMe ? '1' : '0',
            csrf_token: document.querySelector('[name="csrf_token"]').value
        })
    });
    
    const result = await response.json();
    
    if (result.success) {
        // Redirect to dashboard
        window.location.href = result.redirect;
    } else {
        // Display error message
        alert(result.error.message);
    }
}
```

## Security Features

The LoginController implements several security features:

1. **CSRF Protection**: All login forms include a CSRF token that is validated on submission
2. **Remember-Me Tokens**: Secure random tokens are hashed before storage
3. **Rate Limiting**: Integrated with AuthenticationService rate limiting
4. **Secure Cookies**: Remember-me cookies use HttpOnly and Secure flags
5. **Generic Error Messages**: Login failures don't reveal whether username or password was incorrect
6. **Session Regeneration**: Session ID is regenerated on logout to prevent fixation

## Error Handling

The LoginController handles errors gracefully:

- Service container errors (missing services)
- Authentication errors (invalid credentials, locked accounts)
- Rate limiting errors
- CSRF validation errors
- Internal server errors

All errors are logged to stderr and appropriate responses are sent to the client.

## Testing

Example test for LoginController:

```cpp
TEST(LoginControllerTest, ShowLoginFormGeneratesCSRFToken) {
    // Setup
    auto request = std::make_shared<Request>(pocoRequest);
    auto response = std::make_shared<Response>(pocoResponse);
    auto container = std::make_shared<ServiceContainer>();
    
    // Register required services
    container->registerService<CSRFProtection>("CSRFProtection", ...);
    container->registerService<SessionManager>("SessionManager", ...);
    
    // Create controller
    LoginController controller(request, response, container);
    
    // Execute
    std::map<std::string, std::string> params;
    controller.showLoginForm(params);
    
    // Verify CSRF token was generated
    // (Check response contains csrf_token in rendered HTML)
}
```

## See Also

- [AuthenticationService Usage](AUTHENTICATIONSERVICE_USAGE.md)
- [CSRFProtection Usage](CSRFPROTECTION_USAGE.md)
- [AuthenticationMiddleware Usage](AUTHENTICATIONMIDDLEWARE_USAGE.md)
- [Session Management](SESSION_USAGE.md)
