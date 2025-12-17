# Authorization Error Response Formatting

## Overview

The authorization system provides a standardized JSON error response format for authorization failures. The error responses are designed to be secure in production (no sensitive information) while providing detailed debugging information in development mode.

## Implementation

The error formatting functionality is implemented in `AuthorizationMiddleware::formatAuthorizationError()` as a static method that can be used throughout the application.

### Method Signature

```cpp
static std::string formatAuthorizationError(
    const std::string& reason,
    const std::vector<std::string>& requiredPermissions = {},
    const std::vector<std::string>& userPermissions = {},
    const std::vector<std::string>& userRoles = {},
    bool isDevelopment = false
);
```

## Error Response Formats

### Production Mode (Default)

In production mode, error responses contain only generic information to prevent information disclosure:

```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action"
    }
}
```

**Security Features:**
- No specific permission names revealed
- No user role information exposed
- No internal system details disclosed
- Generic error message suitable for end users

### Development Mode

In development mode, error responses include detailed debugging information:

```json
{
    "success": false,
    "error": {
        "code": "insufficient_permissions",
        "message": "You do not have permission to perform this action",
        "details": {
            "reason": "User lacks required permission",
            "required_permissions": ["posts.delete", "posts.publish"],
            "user_permissions": ["posts.read", "posts.create"],
            "user_roles": ["editor"]
        }
    }
}
```

**Development Features:**
- Detailed reason for authorization failure
- List of required permissions
- List of user's current permissions
- List of user's roles
- Helps developers debug authorization issues quickly

## Usage Examples

### Basic Usage (Production)

```cpp
// In middleware or controller
std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
    "Access denied"
);
response.sendJson(errorJson);
```

### With Detailed Information (Development)

```cpp
// Get user's permissions and roles
auto userPerms = permRepo->getAllUserPermissions(userId);
auto userRoles = permRepo->getUserRoles(userId);

// Convert to string vectors
std::vector<std::string> permNames;
for (const auto& perm : userPerms) {
    permNames.push_back(perm.getName());
}

std::vector<std::string> roleNames;
for (const auto& role : userRoles) {
    roleNames.push_back(role->getName());
}

// Format error with details
std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
    "User lacks required permission",
    {"posts.delete"},  // required permissions
    permNames,         // user's permissions
    roleNames,         // user's roles
    true               // development mode
);
response.sendJson(errorJson);
```

### Determining Environment Mode

The `isDevelopment` parameter should be determined from the application's environment configuration:

```cpp
// In Application or ErrorHandler
bool isDev = errorHandler->isDevelopment();

std::string errorJson = AuthorizationMiddleware::formatAuthorizationError(
    reason,
    requiredPerms,
    userPerms,
    userRoles,
    isDev
);
```

## Integration with Middleware

The `AuthorizationMiddleware::handleAuthorizationFailure()` method automatically uses the error formatter:

```cpp
void AuthorizationMiddleware::handleAuthorizationFailure(
    PocoWebFramework::Response& response,
    const std::string& reason
) {
    response.setStatus(403);
    
    // Format error response (production mode - no sensitive details)
    std::string errorJson = formatAuthorizationError(reason, {}, {}, {}, false);
    
    response.sendJson(errorJson);
}
```

## Security Considerations

1. **Never expose sensitive information in production**
   - Permission names can reveal system architecture
   - Role names can expose organizational structure
   - Internal reasons may contain implementation details

2. **Development mode should only be enabled in development environments**
   - Set environment to "development" or "dev" only on dev machines
   - Production servers should always use production mode
   - Consider using environment variables to control this

3. **Log detailed information server-side**
   - Even in production, log full details to audit logs
   - Use the AuthorizationAuditor for comprehensive logging
   - Logs are secure and not exposed to clients

## Testing

The error formatting functionality is thoroughly tested in `tests/AuthorizationMiddlewareTest.cpp`:

- `FormatAuthorizationErrorProductionMode`: Verifies no sensitive info in production
- `FormatAuthorizationErrorDevelopmentMode`: Verifies detailed info in development
- `FormatAuthorizationErrorMinimalInfo`: Tests with minimal parameters
- `FormatAuthorizationErrorPartialInfoDevelopment`: Tests partial information

Run tests with:
```bash
cd build
ctest -R AuthorizationMiddleware --output-on-failure
```

## Requirements Satisfied

- **9.2**: Authorization failures include error message indicating insufficient permissions
- **9.4**: Error responses do not reveal specific permission names or roles in production
- **9.5**: Development mode includes detailed permission information for debugging

## Related Components

- `AuthorizationMiddleware`: Main middleware that uses error formatting
- `ErrorHandler`: Provides environment detection (isDevelopment)
- `AuthorizationAuditor`: Logs detailed authorization decisions server-side
- `FrameworkException`: Base exception classes for authorization errors
