# Protected Routes Example

## Overview

This document explains how authentication middleware is applied to protected routes in the Poco Web Framework, as demonstrated in `auth_example.cpp`.

## Implementation

### 1. Middleware Support Added to Framework

The framework now supports route-level middleware through the following enhancements:

#### Router Changes
- Added `middleware` field to `Route` structure
- Added `middleware` parameter to `Router::addRoute()` method
- Added `middleware` field to `RouteMatch` structure
- Middleware is included in route matching results

#### Application Changes
- Added `middleware` parameter to `Application::route()` method
- Middleware functions are passed through to the router

#### FrontController Changes
- Middleware functions are executed before controller invocation
- If middleware returns `false`, request processing stops
- Middleware can modify request/response or reject requests

### 2. Authentication Middleware Function

A helper function creates middleware that wraps `AuthenticationMiddleware`:

```cpp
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

### 3. Protected Routes Configuration

Routes are registered with middleware to protect them:

```cpp
// Create authentication middleware
auto authMiddleware = createAuthMiddleware(app);

// Public routes (no middleware)
app.route("GET", "/", "HomeController", "index");
app.route("GET", "/about", "HomeController", "about");
app.route("GET", "/contact", "HomeController", "contact");

// Protected routes (with middleware)
app.route("GET", "/dashboard", "HomeController", "dashboard", {authMiddleware});
app.route("GET", "/admin", "HomeController", "dashboard", {authMiddleware});
app.route("GET", "/profile", "HomeController", "dashboard", {authMiddleware});
```

## Authentication Flow

1. **User requests protected route** (e.g., `/dashboard`)
2. **FrontController receives request** and matches route
3. **Middleware executes** before controller:
   - Checks session for authenticated user
   - Falls back to remember-me token if no session
   - Validates account state (not disabled/locked)
4. **If authenticated and valid**:
   - User identity attached to request
   - Request proceeds to controller
   - Controller can access user via `AuthenticationMiddleware::getUser()`
5. **If not authenticated**:
   - Browser: Redirected to `/login?return=/dashboard`
   - API: Returns 401 JSON error
6. **If account invalid**:
   - Returns 403 Forbidden

## Requirements Validated

This implementation validates the following requirements:

- **6.1**: Authentication check on protected routes
  - Middleware checks for authenticated session on every protected route request
  
- **6.2**: Authenticated requests proceed with identity
  - User identity is attached to request and available to controllers
  
- **6.3**: Remember-me fallback authentication
  - Middleware checks remember-me token if no session exists
  
- **6.4**: Unauthenticated requests rejected
  - Returns 401 and redirects to login page
  
- **6.5**: Disabled/locked accounts rejected
  - Returns 403 for invalid account states

## Testing the Implementation

### 1. Start the server
```bash
./build/examples/auth_example
```

### 2. Try accessing protected route without authentication
```bash
curl -i http://localhost:8080/dashboard
# Should redirect to /login
```

### 3. Login first
```bash
curl -i -X POST http://localhost:8080/login \
  -H "Content-Type: application/x-www-form-urlencoded" \
  -d "identifier=testuser&password=password123"
# Should return session cookie
```

### 4. Access protected route with session
```bash
curl -i http://localhost:8080/dashboard \
  -H "Cookie: PHPSESSID=<session_id>"
# Should return dashboard content
```

## Benefits

1. **Declarative protection**: Routes are protected at registration time
2. **Reusable middleware**: Same middleware function can protect multiple routes
3. **Flexible**: Can chain multiple middleware functions
4. **Testable**: Middleware logic is isolated and testable
5. **Maintainable**: Clear separation between routing and authentication

## Example Routes

The `auth_example.cpp` demonstrates:

### Public Routes
- `GET /` - Home page
- `GET /about` - About page
- `GET /contact` - Contact form
- `POST /contact/submit` - Submit contact
- `GET /api/info` - API information
- `GET /login` - Login form
- `POST /login` - Process login
- `POST /logout` - Logout

### Protected Routes (require authentication)
- `GET /dashboard` - User dashboard
- `GET /admin` - Admin panel
- `GET /profile` - User profile

## See Also

- `src/AUTHENTICATIONMIDDLEWARE_USAGE.md` - Detailed usage guide
- `src/AUTHENTICATIONMIDDLEWARE_QUICKREF.md` - Quick reference
- `src/AuthenticationMiddleware.h` - Middleware class documentation
- `tests/AuthenticationMiddlewareTest.cpp` - Middleware tests
