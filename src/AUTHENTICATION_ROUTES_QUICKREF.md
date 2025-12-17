# Authentication Routes - Quick Reference

## Quick Start

```cpp
#include "Application.h"
#include "AuthenticationRoutes.h"

int main() {
    Application app;
    app.initialize("config/app.yaml", "development");
    
    // Register authentication (routes + controller)
    PocoWebFramework::registerAuthentication(app);
    
    app.start();
    return 0;
}
```

## Registered Routes

| Method | Path | Controller | Action | Description |
|--------|------|------------|--------|-------------|
| GET | /login | LoginController | showLoginForm | Display login form with CSRF token |
| POST | /login | LoginController | processLogin | Process login credentials |
| POST | /logout | LoginController | processLogout | Log out current user |

## Functions

### `registerAuthentication(app)`
Registers both routes and controller (recommended).

### `registerAuthenticationRoutes(app)`
Registers only the three authentication routes.

### `registerLoginController(app)`
Registers only the LoginController factory and actions.

## Requirements

✓ Task 16.2: Register authentication routes
- GET /login → LoginController::showLoginForm
- POST /login → LoginController::processLogin  
- POST /logout → LoginController::processLogout
- Requirements: 3.1, 5.4

## See Also

- [Full Documentation](AUTHENTICATION_ROUTES.md)
- [LoginController Usage](LOGINCONTROLLER_USAGE.md)
- [Example Application](../examples/auth_example.cpp)
