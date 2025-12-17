# Implementation Plan

- [x] 1. Set up authorization database schema




  - Create roles table with id, name, description
  - Create permissions table with id, name, description
  - Create role_permissions junction table
  - Create user_roles junction table
  - Create user_permissions table for direct permissions
  - Create resource_ownership table for ownership tracking
  - Create authorization_audit_log table for audit trail
  - Add appropriate indexes for performance
  - _Requirements: 1.1, 1.2, 2.1, 3.1, 10.1_

- [x] 2. Implement permission model





  - _Requirements: 1.2, 4.1_

- [x] 2.1 Create Permission class


  - Implement constructor with name and description
  - Add getName and getDescription methods
  - Implement matches method for wildcard permission matching
  - Add parse method to extract resource and action from permission string
  - Implement isWildcard method
  - Add equality operator
  - _Requirements: 1.2, 4.1_

- [x] 2.2 Write unit tests for permission parsing


  - Test parsing "posts.create" into resource and action
  - Test wildcard matching ("posts.*" matches "posts.create")
  - _Requirements: 1.2_

- [ ] 3. Implement role model
  - _Requirements: 1.1, 1.2_

- [x] 3.1 Create Role class





  - Implement constructor with id, name, description
  - Add permission management methods (add, remove, has, get)
  - Store permissions in vector
  - _Requirements: 1.1, 1.2_

- [ ] 3.2 Write property test for unique role names
  - **Property 1: Unique role name enforcement**
  - **Validates: Requirements 1.1**

- [ ] 4. Implement permission repository
  - _Requirements: 1.1, 1.2, 1.3, 1.4, 1.5, 1.6, 2.1, 2.2, 2.3, 3.1, 3.5_

- [x] 4.1 Create PermissionRepository class - role management





  - Implement createRole method
  - Implement findRoleById, findRoleByName, getAllRoles methods
  - Implement deleteRole method
  - _Requirements: 1.1, 1.5_

- [x] 4.2 Create PermissionRepository class - permission management





  - Implement addPermissionToRole method
  - Implement removePermissionFromRole method
  - Implement getRolePermissions method
  - _Requirements: 1.2, 1.6_

- [x] 4.3 Create PermissionRepository class - user-role assignments




  - Implement assignRoleToUser method
  - Implement removeRoleFromUser method
  - Implement getUserRoles method
  - _Requirements: 1.3, 1.4_

- [x] 4.4 Create PermissionRepository class - direct permissions





  - Implement grantPermissionToUser method
  - Implement revokePermissionFromUser method
  - Implement getUserDirectPermissions method
  - _Requirements: 2.1, 2.2, 2.3_

- [x] 4.5 Create PermissionRepository class - combined permissions





  - Implement getAllUserPermissions method that combines role and direct permissions
  - _Requirements: 2.2, 2.4_

- [x] 4.6 Create PermissionRepository class - ownership




  - Implement setResourceOwner method
  - Implement getResourceOwner method
  - _Requirements: 3.1, 3.5_

- [ ] 4.7 Write property test for permission-role association
  - **Property 2: Permission-role association**
  - **Validates: Requirements 1.2**

- [ ] 4.8 Write property test for role assignment grants permissions
  - **Property 3: Role assignment grants permissions**
  - **Validates: Requirements 1.3**

- [ ] 4.9 Write property test for multiple roles union
  - **Property 4: Multiple roles grant union of permissions**
  - **Validates: Requirements 1.4**

- [ ] 4.10 Write property test for role deletion
  - **Property 5: Role deletion preserves users**
  - **Validates: Requirements 1.5**

- [ ] 4.11 Write property test for permission removal
  - **Property 6: Permission removal from role revokes user access**
  - **Validates: Requirements 1.6**

- [ ] 4.12 Write property test for direct permission storage
  - **Property 7: Direct permission storage**
  - **Validates: Requirements 2.1**

- [ ] 4.13 Write property test for combined permission checking
  - **Property 8: Combined permission checking**
  - **Validates: Requirements 2.2**

- [ ] 4.14 Write property test for direct permission revocation
  - **Property 9: Direct permission revocation isolation**
  - **Validates: Requirements 2.3**

- [ ] 4.15 Write property test for duplicate permission handling
  - **Property 10: Duplicate permission handling**
  - **Validates: Requirements 2.4**

- [ ] 4.16 Write property test for resource ownership recording
  - **Property 11: Resource ownership recording**
  - **Validates: Requirements 3.1**

- [ ] 5. Implement authorization context and decision
  - _Requirements: 4.1, 4.3, 4.4_

- [x] 5.1 Create AuthorizationContext structure





  - Define struct with user, permission, resource info, request context, timestamp
  - _Requirements: 4.1_

- [x] 5.2 Create AuthorizationDecision structure





  - Define struct with granted flag, reason, matched permissions, policy name
  - Add static factory methods (allow, deny)
  - _Requirements: 4.3, 4.4_

- [x] 5.3 Write unit tests for decision structures





  - Test allow and deny factory methods
  - _Requirements: 4.3, 4.4_

- [ ] 6. Implement policy engine
  - _Requirements: 5.1, 5.2, 5.3, 5.4, 5.5, 5.6, 12.1, 12.2, 12.3, 12.4_

- [x] 6.1 Create PolicyEngine class





  - Implement registerPolicy method
  - Implement evaluatePolicy method that invokes policy function
  - Implement evaluateAll method for AND logic
  - Implement evaluateAny method for OR logic
  - Add hasPolicy and removePolicy methods
  - Add exception handling for policy evaluation
  - _Requirements: 5.1, 5.2, 5.5, 5.6, 12.1, 12.2, 12.4_

- [ ] 6.2 Write property test for policy registration
  - **Property 21: Policy registration and storage**
  - **Validates: Requirements 5.1, 12.1**

- [ ] 6.3 Write property test for policy invocation
  - **Property 22: Policy invocation with context**
  - **Validates: Requirements 5.2, 12.2**

- [ ] 6.4 Write property test for policy true grants access
  - **Property 23: Policy true grants access**
  - **Validates: Requirements 5.3**

- [ ] 6.5 Write property test for policy false denies access
  - **Property 24: Policy false denies access**
  - **Validates: Requirements 5.4**

- [ ] 6.6 Write property test for multiple policies AND logic
  - **Property 25: Multiple policies require all true**
  - **Validates: Requirements 5.5**

- [ ] 6.7 Write property test for policy exception handling
  - **Property 26: Policy exception denies access**
  - **Validates: Requirements 5.6**

- [ ] 6.8 Write property test for policy context availability
  - **Property 51: Policy context availability**
  - **Validates: Requirements 12.3**

- [ ] 6.9 Write property test for policy composition
  - **Property 52: Policy composition support**
  - **Validates: Requirements 12.4**

- [ ] 7. Implement authorization cache
  - _Requirements: 8.1, 8.2, 8.3, 8.4, 8.6, 12.5_

- [x] 7.1 Create CacheKey and CacheEntry structures





  - Define CacheKey with userId, permission, resourceType, resourceId
  - Define CacheEntry with decision and expiration
  - Implement toString and comparison operators for CacheKey
  - _Requirements: 8.1_

- [x] 7.2 Create AuthorizationCache class





  - Implement put and get methods
  - Add invalidation methods (invalidateUser, invalidatePermission, invalidateResource, invalidateAll)
  - Implement removeExpired method for cleanup
  - Add statistics methods (size, hitRate)
  - Support configurable TTL and max size
  - Add thread-safe operations with mutex
  - _Requirements: 8.1, 8.2, 8.3, 8.4, 8.6_

- [ ] 7.3 Write property test for decision caching
  - **Property 37: Decision caching**
  - **Validates: Requirements 8.1**

- [ ] 7.4 Write property test for cached decision reuse
  - **Property 38: Cached decision reuse**
  - **Validates: Requirements 8.2**

- [ ] 7.5 Write property test for user cache invalidation
  - **Property 39: User permission change invalidates cache**
  - **Validates: Requirements 8.3**

- [ ] 7.6 Write property test for role cache invalidation
  - **Property 40: Role permission change invalidates user caches**
  - **Validates: Requirements 8.4**

- [ ] 7.7 Write property test for caching disabled
  - **Property 41: Caching disabled forces evaluation**
  - **Validates: Requirements 8.6**

- [ ] 7.8 Write property test for policy update cache invalidation
  - **Property 53: Policy update invalidates cache**
  - **Validates: Requirements 12.5**

- [x] 7.9 Write unit test for cache TTL expiration





  - Test that expired entries are removed
  - _Requirements: 8.5_

- [ ] 8. Implement authorization auditor
  - _Requirements: 10.1, 10.2, 10.3, 10.4, 10.5, 10.6_

- [x] 8.1 Create AuditEntry structure





  - Define struct with all audit fields (id, userId, username, permission, resource, granted, reason, IP, user agent, timestamp)
  - _Requirements: 10.1, 10.3_

- [x] 8.2 Create AuthorizationAuditor class




  - Implement log method that writes audit entries to database
  - Implement query methods (findByUser, findByPermission, findDenials)
  - Add configuration methods (setEnabled, setLogGranted)
  - Implement deleteOlderThan method for cleanup
  - Support conditional logging based on configuration
  - _Requirements: 10.1, 10.2, 10.3, 10.4, 10.5, 10.6_

- [ ] 8.3 Write property test for authorization decision logging
  - **Property 44: Authorization decision logging**
  - **Validates: Requirements 10.1, 10.2**

- [ ] 8.4 Write property test for audit log completeness
  - **Property 45: Audit log completeness**
  - **Validates: Requirements 10.3**

- [ ] 8.5 Write property test for audit logging all decisions
  - **Property 46: Audit logging all decisions**
  - **Validates: Requirements 10.4**

- [ ] 8.6 Write property test for audit logging denials only
  - **Property 47: Audit logging denials only**
  - **Validates: Requirements 10.5**

- [ ] 8.7 Write property test for audit log filtering
  - **Property 48: Audit log filtering**
  - **Validates: Requirements 10.6**

- [ ] 9. Implement authorization engine
  - _Requirements: 3.2, 3.3, 3.4, 3.5, 4.1, 4.2, 4.3, 4.4, 4.5_

- [x] 9.1 Create AuthorizationEngine class - core authorization





  - Implement authorize method as main entry point
  - Implement checkDirectPermissions private method
  - Implement checkRolePermissions private method
  - Implement checkOwnership private method
  - Implement checkPolicies private method
  - Coordinate cache, repository, policy engine, and auditor
  - _Requirements: 4.1, 4.2, 4.3, 4.4, 4.5_

- [x] 9.2 Create AuthorizationEngine class - convenience methods





  - Implement can method for simple permission checks
  - Implement can method with resource for ownership checks
  - Implement canAny method for OR logic
  - Implement canAll method for AND logic
  - Implement owns method for ownership verification
  - Implement satisfiesPolicy method for policy checks
  - _Requirements: 3.2, 3.3, 3.4, 4.1_

- [ ] 9.3 Write property test for ownership verification
  - **Property 12: Ownership verification**
  - **Validates: Requirements 3.2**

- [ ] 9.4 Write property test for owner implicit permissions
  - **Property 13: Owner implicit permissions**
  - **Validates: Requirements 3.3**

- [ ] 9.5 Write property test for non-owner denial
  - **Property 14: Non-owner permission denial**
  - **Validates: Requirements 3.4**

- [ ] 9.6 Write property test for ownership transfer
  - **Property 15: Ownership transfer updates permissions**
  - **Validates: Requirements 3.5**

- [ ] 9.7 Write property test for authorization check parameters
  - **Property 16: Authorization check accepts required parameters**
  - **Validates: Requirements 4.1**

- [ ] 9.8 Write property test for multi-source evaluation
  - **Property 17: Multi-source permission evaluation**
  - **Validates: Requirements 4.2**

- [ ] 9.9 Write property test for denial with reason
  - **Property 18: Denial with reason on failure**
  - **Validates: Requirements 4.3**

- [ ] 9.10 Write property test for approval on success
  - **Property 19: Approval on any success**
  - **Validates: Requirements 4.4**

- [ ] 9.11 Write property test for resource-specific checks
  - **Property 20: Resource-specific checks**
  - **Validates: Requirements 4.5**

- [ ] 10. Implement authorization middleware
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.1, 7.2, 7.3, 7.4, 7.5_

- [x] 10.1 Create RoutePermissions structure




  - Define struct with required permissions, requireAll flag, ownership settings, policies
  - _Requirements: 6.4, 6.5, 7.1_

- [x] 10.2 Create AuthorizationMiddleware class





  - Implement handleRequest method that checks permissions before controller
  - Implement setPermissions method to configure route requirements
  - Add checkPermissions private method for permission evaluation
  - Implement handleAuthorizationFailure method for 403 responses
  - Support AND and OR logic for multiple permissions
  - Support ownership-based checks with route parameter extraction
  - Provide getEngine method for manual checks
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.2, 7.3, 7.4_

- [ ] 10.3 Write property test for middleware checks before controller
  - **Property 27: Middleware checks before controller**
  - **Validates: Requirements 6.1**

- [ ] 10.4 Write property test for unauthorized rejection
  - **Property 28: Unauthorized request rejection**
  - **Validates: Requirements 6.2, 9.1**

- [ ] 10.5 Write property test for authorized request proceeds
  - **Property 29: Authorized request proceeds**
  - **Validates: Requirements 6.3**

- [ ] 10.6 Write property test for multiple permissions AND logic
  - **Property 30: Multiple permissions AND logic**
  - **Validates: Requirements 6.4**

- [ ] 10.7 Write property test for multiple permissions OR logic
  - **Property 31: Multiple permissions OR logic**
  - **Validates: Requirements 6.5**

- [ ] 10.8 Write property test for route permission storage
  - **Property 32: Route permission storage**
  - **Validates: Requirements 7.1**

- [ ] 10.9 Write property test for automatic permission checking
  - **Property 33: Automatic permission checking**
  - **Validates: Requirements 7.2**

- [ ] 10.10 Write property test for ownership route extraction
  - **Property 34: Ownership route parameter extraction**
  - **Validates: Requirements 7.3**

- [ ] 10.11 Write property test for unprotected route access
  - **Property 35: Unprotected route access**
  - **Validates: Requirements 7.4**

- [ ] 10.12 Write property test for permission update effect
  - **Property 36: Permission update immediate effect**
  - **Validates: Requirements 7.5**

- [x] 10.13 Write unit test for middleware ordering





  - Test that authorization executes after authentication
  - _Requirements: 6.6_

- [ ] 11. Implement error handling and responses
  - _Requirements: 9.1, 9.2, 9.3, 9.4, 9.5_

- [x] 11.1 Create authorization exception classes





  - Define AuthorizationException base class
  - Create InsufficientPermissionsException
  - Create ResourceNotFoundException
  - Create PolicyEvaluationException
  - _Requirements: 9.1, 9.2_

- [x] 11.2 Implement error response formatting





  - Add method to format authorization errors as JSON
  - Ensure no sensitive information in production errors
  - Include detailed information in development mode
  - _Requirements: 9.2, 9.4, 9.5_

- [ ] 11.3 Write property test for authorization failure error message
  - **Property 42: Authorization failure error message**
  - **Validates: Requirements 9.2**

- [ ] 11.4 Write property test for no sensitive information
  - **Property 43: No sensitive information in errors**
  - **Validates: Requirements 9.4**

- [x] 11.5 Write unit test for authentication vs authorization errors





  - Test that missing authentication returns 401, not 403
  - _Requirements: 9.3_

- [x] 11.6 Write unit test for development mode verbose errors





  - Test that development mode includes permission details
  - _Requirements: 9.5_

- [ ] 12. Implement authorization configuration
  - _Requirements: 11.1, 11.2, 11.3, 11.4, 11.5, 11.6_

- [x] 12.1 Create AuthorizationConfig structure





  - Define struct with cache settings, audit settings, permission settings, error settings
  - Implement static load method that reads from ConfigLoader
  - Implement validate method
  - Provide secure default values
  - _Requirements: 11.1, 11.2, 11.3, 11.4, 11.5, 11.6_

- [ ] 12.2 Write property test for configuration completeness
  - **Property 49: Configuration completeness**
  - **Validates: Requirements 11.2, 11.3, 11.4, 11.5**

- [ ] 12.3 Write property test for configuration defaults
  - **Property 50: Configuration defaults**
  - **Validates: Requirements 11.6**

- [x] 12.4 Write unit test for configuration loading





  - Test that configuration is loaded from file on initialization
  - _Requirements: 11.1_

- [ ] 13. Create example policies and usage
  - _Requirements: 5.1, 12.1, 12.2, 12.3_

- [x] 13.1 Create example custom policies





  - Implement business_hours policy
  - Implement own_department policy
  - Implement ip_whitelist policy
  - Demonstrate policy registration and usage
  - _Requirements: 5.1, 12.1, 12.2, 12.3_

- [x] 13.2 Create example authorization scenarios





  - Demonstrate RBAC with roles and permissions
  - Demonstrate direct permission assignment
  - Demonstrate ownership-based authorization
  - Demonstrate policy-based authorization
  - Show manual authorization checks in controllers
  - _Requirements: All_

- [x] 14. Integrate authorization with framework




  - _Requirements: All_

- [x] 14.1 Register authorization services in service container


  - Register PermissionRepository as singleton
  - Register PolicyEngine as singleton with example policies
  - Register AuthorizationCache as singleton
  - Register AuthorizationAuditor as singleton
  - Register AuthorizationEngine as singleton
  - Load AuthorizationConfig and pass to services
  - _Requirements: All_

- [x] 14.2 Configure authorization middleware with routes


  - Apply AuthorizationMiddleware to protected routes
  - Configure route permissions (AND/OR logic, ownership)
  - Demonstrate middleware chaining with authentication
  - _Requirements: 6.1, 6.2, 6.3, 7.1, 7.2_

- [x] 14.3 Create authorization helper utilities


  - Add helper methods for common authorization patterns
  - Create fluent API for permission checks
  - Add route permission builder
  - _Requirements: All_

- [x] 15. Write integration tests for authorization system





  - _Requirements: All_

- [x] 15.1 Write integration test for RBAC flow


  - Test role creation, permission assignment, user assignment, authorization check
  - _Requirements: 1.1, 1.2, 1.3, 1.4_

- [x] 15.2 Write integration test for direct permissions

  - Test direct permission grant, combined with role permissions, revocation
  - _Requirements: 2.1, 2.2, 2.3, 2.4_

- [x] 15.3 Write integration test for ownership-based authorization

  - Test resource creation with owner, ownership verification, ownership transfer
  - _Requirements: 3.1, 3.2, 3.3, 3.4, 3.5_

- [x] 15.4 Write integration test for policy-based authorization

  - Test custom policy registration, evaluation, composition
  - _Requirements: 5.1, 5.2, 5.3, 5.4, 5.5, 12.1, 12.2, 12.3, 12.4_

- [x] 15.5 Write integration test for authorization middleware

  - Test route protection, permission checking, error responses
  - _Requirements: 6.1, 6.2, 6.3, 6.4, 6.5, 7.1, 7.2, 7.3_

- [x] 15.6 Write integration test for caching

  - Test cache hit/miss, invalidation on permission changes
  - _Requirements: 8.1, 8.2, 8.3, 8.4, 8.6_

- [x] 15.7 Write integration test for audit logging

  - Test audit log creation, querying, filtering
  - _Requirements: 10.1, 10.2, 10.3, 10.4, 10.5, 10.6_

- [-] 16. Create authorization documentation


  - _Requirements: All_

- [x] 16.1 Write authorization setup guide


  - Document database schema setup
  - Explain configuration options
  - Provide example service registration code
  - Show how to protect routes with middleware
  - Demonstrate manual authorization checks
  - _Requirements: All_

- [x] 16.2 Write authorization API documentation





  - Document all public classes and methods
  - Provide usage examples for each component
  - Document policy creation and registration
  - Explain caching behavior and invalidation
  - _Requirements: All_

- [x] 16.3 Write authorization best practices guide





  - Document RBAC design patterns
  - Explain when to use direct permissions vs roles
  - Provide guidance on ownership-based authorization
  - Describe policy design patterns
  - Explain caching strategies
  - Document audit logging best practices
  - _Requirements: All_

- [x] 16.4 Create authorization examples and tutorials






  - Create tutorial for basic RBAC setup
  - Create tutorial for ownership-based authorization
  - Create tutorial for custom policy development
  - Provide real-world authorization scenarios
  - _Requirements: All_

- [ ] 17. Performance testing and optimization
  - _Requirements: 8.1, 8.2_

- [x] 17.1 Write performance tests for authorization checks





  - Measure authorization check latency with and without caching
  - Test cache hit rate under various workloads
  - Measure policy evaluation overhead
  - Test concurrent authorization checks
  - _Requirements: 8.1, 8.2_

- [x] 17.2 Optimize authorization performance





  - Optimize database queries with proper indexes
  - Implement batch permission loading
  - Optimize cache key generation
  - Consider async audit logging
  - _Requirements: 8.1, 8.2_

- [ ] 18. Final checkpoint - Ensure all tests pass
  - Ensure all tests pass, ask the user if questions arise.
