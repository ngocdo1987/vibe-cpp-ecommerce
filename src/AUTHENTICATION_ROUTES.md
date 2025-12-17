# Authentication Routes

This document describes how to register authentication routes in your application.

## Overview

The authentication system provides three routes for user authentication:
- `GET /login` - Display the login form
- `POST /login` - Process login credentials
- `POST /logout` - Log out the current user

These routes are handled by the `LoginController` class.

## Quick Start

To register authentication routes in your application, include the `AuthenticationRoutes.h` header and call the registration function:

```cpp
#include "Application.h"
#include "AuthenticationRoutes.h"

int main() {
    Application app;
    app.initialize("config/app.yaml", "development");
    
    // Register authentication routes and controller
    PocoWebFramework::registerAuthentication(app);
    
    // Register your other routes...
    
    app.start();
    return 0;
}
```

## Detailed Usage

### Option 1: Register Everything (Recommended)

Use the `registerAuthentication()` function to register both the controller and routes:

```cpp
#include "AuthenticationRoutes.h"

PocoWebFramework::registerAuthentication(app);
```

This is equivalent to calling both `registerLoginController()` and `registerAuthenticationRoutes()`.

### Option 2: Register Separately

If you need more control, you can register the controller and routes separately:

```cpp
#include "AuthenticationRoutes.h"

// Register the LoginController factory and actions
PocoWebFramework::registerLoginController(app);

// Register the authentication routes
PocoWebFramework::registerAuthenticationRoutes(app);
```

### Option 3: Manual Registration

For complete control, you can manually register routes and controller:

```cpp
#include "LoginController.h"

// Register LoginController factory
app.registerController("LoginController",
    [](std::shared_ptr<void> req, std::shared_ptr<void> res,
       std::shared_ptr<ServiceContainer> container) -> std::shared_ptr<void> {
        auto request = std::static_pointer_cast<Request>(req);
        auto response = std::static_pointer_cast<Response>(res);
        return std::make_shared<PocoWebFramework::LoginController>(request, response, container);
    });

// Register actions
app.registerAction("LoginController", "showLoginForm",
    [](void* controller, const std::map<std::string, std::string>& params) {
        static_cast<PocoWebFramework::LoginController*>(controller)->showLoginForm(params);
    });

app.registerAction("LoginController", "processLogin",
    [](void* controller, const std::map<std::string, std::string>& params) {
        static_cast<PocoWebFramework::LoginController*>(controller)->processLogin(params);
    });

app.registerAction("LoginController", "processLogout",
    [](void* controller, const std::map<std::string, std::string>& params) {
        static_cast<PocoWebFramework::LoginController*>(controller)->processLogout(params);
    });

// Register routes
app.route("GET", "/login", "LoginController", "showLoginForm");
app.route("POST", "/login", "LoginController", "processLogin");
app.route("POST", "/logout", "LoginController", "processLogout");
```

## Registered Routes

### GET /login

Displays the login form with a CSRF token.

**Controller:** `LoginController`  
**Action:** `showLoginForm`  
**Requirements:** 3.1, 8.1

**Response:**
- Renders the `login` view with CSRF token
- Status: 200 OK

### POST /login

Processes login credentials and creates an authenticated session.

**Controller:** `LoginController`  
**Action:** `processLogin`  
**Requirements:** 3.1, 3.5

**Request Parameters:**
- `identifier` (required): Username or email
- `password` (required): User password
- `remember_me` (optional): "1", "true", or "on" to enable remember-me
- `csrf_token` (required): CSRF token from login form

**Success Response (Redirect):**
- Status: 302 Found
- Location: Configured post-login URL (default: `/dashboard`)
- Sets session cookie
- Sets remember-me cookie (if requested)

**Success Response (JSON):**
- Status: 200 OK
- Body: `{"success": true, "redirect": "/dashboard"}`

**Error Response (Redirect):**
- Status: 302 Found
- Location: `/login`
- Error message stored in session

**Error Response (JSON):**
- Status: 401 Unauthorized (invalid credentials)
- Status: 403 Forbidden (account locked/disabled or CSRF mismatch)
- Status: 429 Too Many Requests (rate limited)
- Body: `{"success": false, "error": {"code": "...", "message": "..."}}`

### POST /logout

Logs out the current user and destroys the session.

**Controller:** `LoginController`  
**Action:** `processLogout`  
**Requirements:** 5.4

**Response:**
- Status: 302 Found
- Location: Configured post-logout URL (default: `/`)
- Clears session cookie
- Clears remember-me cookie

## Configuration

Authentication routes use configuration from the `authentication` section of your config file:

```yaml
authentication:
  routes:
    login: "/login"
    logout: "/logout"
    post_login_redirect: "/dashboard"
    post_logout_redirect: "/"
  
  cookie:
    remember_me_name: "remember_me"
    remember_me_lifetime: 2592000  # 30 days
    secure: true
    http_only: true
```

## Custom Route Paths

If you want to use different paths for authentication routes, you can manually register them:

```cpp
// Use custom paths
app.route("GET", "/auth/signin", "LoginController", "showLoginForm");
app.route("POST", "/auth/signin", "LoginController", "processLogin");
app.route("POST", "/auth/signout", "LoginController", "processLogout");
```

Make sure to update your configuration to match:

```yaml
authentication:
  routes:
    login: "/auth/signin"
    logout: "/auth/signout"
    post_login_redirect: "/dashboard"
    post_logout_redirect: "/"
```

## Example Application

See `examples/main.cpp` for a complete example of registering authentication routes in an application.

## Requirements

This implementation satisfies task 16.2 from the authentication specification:
- Add GET /login route to LoginController.showLoginForm ✓
- Add POST /login route to LoginController.processLogin ✓
- Add POST /logout route to LoginController.processLogout ✓
- Requirements: 3.1, 5.4 ✓

## See Also

- [LoginController Usage](LOGINCONTROLLER_USAGE.md)
- [Authentication Service Registration](AUTHENTICATION_SERVICE_REGISTRATION.md)
- [Authentication Setup Guide](../examples/AUTHENTICATION_SETUP.md)
