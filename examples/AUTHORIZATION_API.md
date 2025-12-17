# Authorization API Documentation

Complete API reference for the Poco Web Framework Authorization System.

## Table of Contents

1. [Permission](#permission)
2. [Role](#role)
3. [PermissionRepository](#permissionrepository)
4. [AuthorizationContext](#authorizationcontext)
5. [AuthorizationDecision](#authorizationdecision)
6. [PolicyEngine](#policyengine)
7. [AuthorizationCache](#authorizationcache)
8. [AuthorizationEngine](#authorizationengine)
9. [AuthorizationAuditor](#authorizationauditor)
10. [AuthorizationMiddleware](#authorizationmiddleware)
11. [AuthorizationConfig](#authorizationconfig)
12. [Exceptions](#exceptions)

---

## Permission

Represents a specific permission in the system.

### Constructor

```cpp
Permission(const std::string& name, const std::string& description = "");
```

**Parameters:**
- `name`: Permission name (e.g., "posts.create")
- `description`: Optional description of the permission

**Example:**
```cpp
Permission createPerm("posts.create", "Create new posts");
Permission readPerm("posts.read");
```

### Methods

#### getName()

```cpp
std::string getName() const;
```

Returns the permission name.

**Example:**
```cpp
Permission perm("posts.create");
std::cout << perm.getName();  // "posts.create"
```

#### getDescription()

```cpp
std::string getDescription() const;
```

Returns the permission description.
