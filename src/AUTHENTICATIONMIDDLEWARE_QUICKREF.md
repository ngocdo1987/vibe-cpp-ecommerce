# AuthenticationMiddleware Quick Reference

## Create Middleware Function

```cpp
MiddlewareFunction createAuthMiddleware(Application& app) {
    return [&app](PocoWebFramework::Request& request, 
                  PocoWebFramework::Response& response) -> bool {
        auto container = app.getServiceContainer();
        auto authService = container->resolve<AuthenticationService>("AuthenticationService");
        auto sessionMgr = container->resolve<PocoWebFramework::SessionManager>("SessionManager");
        
        AuthenticationMiddleware middleware(authService, sessionMgr, "/login");
        return middleware.handleRequest(request, response);
    };
}
```

## Apply to Routes

```cpp
auto authMiddleware = createAuthMiddleware(app);

// Protected route
app.route("GET", "/dashboard", "DashboardController", "index", {authMiddleware});

// Multiple protected routes
app.route("GET", "/admin", "AdminController", "index", {authMiddleware});
app.route("GET", "/profile", "ProfileController", "show", {authMiddleware});
```

## Get User in Controller

```cpp
auto user = AuthenticationMiddleware::getUser(*_request);
if (user) {
    std::string username = user->getUsername();
    int userId = user->getId();
}
```

## Optional Authentication

```cpp
AuthenticationMiddleware middleware(authService, sessionMgr, "/login");
middleware.requireAuth(false);  // Allow unauthenticated access
```

## Chain Multiple Middleware

```cpp
app.route("GET", "/admin/users", "AdminController", "users", 
          {authMiddleware, adminMiddleware});
```

## Requirements

- **6.1**: Authentication check on protected routes
- **6.2**: Authenticated requests proceed with identity
- **6.3**: Remember-me fallback authentication
- **6.4**: Unauthenticated requests rejected
- **6.5**: Disabled/locked accounts rejected
