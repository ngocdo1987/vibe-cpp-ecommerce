# AuthenticationMiddleware Usage Guide

## Overview

The `AuthenticationMiddleware` class provides route-level authentication protection for your web application. It intercepts requests to protected routes and verifies that users are authenticated before allowing access to controller actions.

## Features

- **Session-based authentication**: Checks for authenticated user in session
- **Remember-me token support**: Falls back to remember-me token if no session exists
- **Automatic redirects**: Redirects unauthenticated users to login page
- **Account state validation**: Rejects disabled or locked accounts
- **Flexible configuration**: Can be applied to specific routes or route groups

## Requirements Validated

- **6.1**: Authentication check on protected routes
- **6.2**: Authenticated requests proceed with identity attached
- **6.3**: Remember-me fallback authentication
- **6.4**: Unauthenticated requests rejected with redirect
- **6.5**: Disabled/locked accounts rejected

## Basic Usage

### 1. Create Authentication Middleware Function

Create a middleware function that wraps the `AuthenticationMiddleware` class:

```cpp
#include "AuthenticationMiddleware.h"
#include "AuthenticationService.h"
#include "SessionManager.h"

MiddlewareFunction createAuthMiddleware(Application& app) {
    return [&app](PocoWebFramework::Request& request, 
                  PocoWebFramework::Response& response) -> bool {
        // Get services from container
        auto container = app.getServiceContainer();
        auto authService = container->resolve<AuthenticationService>("AuthenticationService");
        auto sessionMgr = container->resolve<PocoWebFramework::SessionManager>("SessionManager");
        
        // Create and execute middleware
        AuthenticationMiddleware middleware(authService, sessionMgr, "/login");
        return middleware.handleRequest(request, response);
    };
}
```

### 2. Apply Middleware to Protected Routes

Apply the middleware to specific routes when registering them:

```cpp
// Create middleware instance
auto authMiddleware = createAuthMiddleware(app);

// Public routes (no middleware)
app.route("GET", "/", "HomeController", "index");
app.route("GET", "/about", "HomeController", "about");

// Protected routes (with middleware)
app.route("GET", "/dashboard", "DashboardController", "index", {authMiddleware});
app.route("GET", "/admin", "AdminController", "index", {authMiddleware});
app.route("GET", "/profile", "ProfileController", "show", {authMiddleware});
```

### 3. Access Authenticated User in Controllers

In your controller actions, retrieve the authenticated user:

```cpp
class DashboardController : public BaseController {
public:
    void index(const std::map<std::string, std::string>& params) {
        // Get authenticated user from request
        auto user = AuthenticationMiddleware::getUser(*_request);
        
        if (user) {
            // User is authenticated
            std::string username = user->getUsername();
            int userId = user->getId();
            
            // Render dashboard with user data
            _response->render("dashboard", {
                {"username", username},
                {"user_id", std::to_string(userId)}
            });
        } else {
            // This shouldn't happen if middleware is working correctly
            _response->redirect("/login");
        }
    }
};
```

## Advanced Usage

### Optional Authentication

For routes where authentication is optional (e.g., showing different content for logged-in users):

```cpp
MiddlewareFunction createOptionalAuthMiddleware(Application& app) {
    return [&app](PocoWebFramework::Request& request, 
                  PocoWebFramework::Response& response) -> bool {
        auto container = app.getServiceContainer();
        auto authService = container->resolve<AuthenticationService>("AuthenticationService");
        auto sessionMgr = container->resolve<PocoWebFramework::SessionManager>("SessionManager");
        
        AuthenticationMiddleware middleware(authService, sessionMgr, "/login");
        middleware.requireAuth(false);  // Don't require authentication
        return middleware.handleRequest(request, response);
    };
}

// Apply to routes
auto optionalAuth = createOptionalAuthMiddleware(app);
app.route("GET", "/home", "HomeController", "index", {optionalAuth});
```

### Custom Login URL

Specify a custom login URL when creating the middleware:

```cpp
AuthenticationMiddleware middleware(authService, sessionMgr, "/auth/login");
```

### Multiple Middleware

Chain multiple middleware functions for a route:

```cpp
auto authMiddleware = createAuthMiddleware(app);
auto adminMiddleware = createAdminCheckMiddleware(app);

// Require both authentication and admin role
app.route("GET", "/admin/users", "AdminController", "users", 
          {authMiddleware, adminMiddleware});
```

## Authentication Flow

1. **Request arrives** at protected route
2. **Middleware checks session** for authenticated user
3. **If no session**, checks for remember-me token
4. **If remember-me valid**, creates new session
5. **If authenticated**, checks account state (active, not locked, not disabled)
6. **If valid**, attaches user identity to request and allows controller to proceed
7. **If not authenticated**, redirects to login page (or returns 401 for API requests)
8. **If account invalid**, returns 403 Forbidden

## Error Responses

### Unauthenticated (401)

**Browser requests**: Redirected to login page with return URL
```
HTTP/1.1 302 Found
Location: /login?return=/dashboard
```

**API requests**: JSON error response
```json
{
    "success": false,
    "error": {
        "code": "authentication_required",
        "message": "Authentication required. Please log in."
    }
}
```

### Account Unavailable (403)

For disabled or locked accounts:
```json
{
    "success": false,
    "error": {
        "code": "account_unavailable",
        "message": "Your account is not available. Please contact support."
    }
}
```

## Complete Example

See `examples/auth_example.cpp` for a complete working example that demonstrates:
- Public routes without authentication
- Protected routes with authentication middleware
- Login/logout flows
- Dashboard access for authenticated users

## Testing

The middleware is thoroughly tested in `tests/AuthenticationMiddlewareTest.cpp`:
- Unauthenticated requests are rejected
- Authenticated requests proceed with identity attached
- Disabled accounts are rejected
- Optional authentication allows unauthenticated requests
- User identity retrieval works correctly

## Configuration

The middleware uses the authentication configuration from `config/auth.yaml`:

```yaml
authentication:
  routes:
    login: "/login"
    post_login_redirect: "/dashboard"
    post_logout_redirect: "/"
```

## Best Practices

1. **Always apply middleware to protected routes**: Don't rely on manual authentication checks in controllers
2. **Use consistent login URLs**: Configure the login URL in one place
3. **Handle both browser and API requests**: The middleware automatically detects JSON requests
4. **Check account state**: The middleware automatically validates account state
5. **Use remember-me for better UX**: The middleware automatically handles remember-me tokens
6. **Test protected routes**: Ensure middleware is applied correctly to all protected routes

## Troubleshooting

### Middleware not executing
- Ensure authentication services are registered in the service container
- Check that middleware is passed to the `route()` method
- Verify the middleware function returns `bool`

### Infinite redirect loops
- Ensure login route itself is not protected
- Check that login URL matches the configured route

### User identity is null in controller
- Verify middleware is applied to the route
- Check that authentication services are properly initialized
- Ensure session manager is working correctly

## See Also

- `AuthenticationService` - Core authentication logic
- `AuthenticationRoutes` - Login/logout route registration
- `LoginController` - Login form and processing
- `SessionManager` - Session management
- `RememberMeTokenRepository` - Remember-me token handling
