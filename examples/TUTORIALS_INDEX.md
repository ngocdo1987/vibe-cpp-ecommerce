# Authorization Tutorials Index

Welcome to the Poco Web Framework Authorization Tutorials! This guide will help you learn authorization from the ground up.

## Learning Path

Follow these tutorials in order for the best learning experience:

### 1. [Tutorial: Basic RBAC Setup](TUTORIAL_BASIC_RBAC.md) ⭐ Start Here

**What you'll learn:**
- Setting up the authorization database schema
- Creating roles and permissions
- Assigning roles to users
- Protecting routes with authorization middleware
- Checking permissions in controllers

**Time:** 30-45 minutes

**Prerequisites:** 
- Poco Web Framework installed
- Database connection configured
- Authentication system set up

**Best for:** Beginners who want to understand the fundamentals of role-based access control.

---

### 2. [Tutorial: Ownership-Based Authorization](TUTORIAL_OWNERSHIP_AUTHORIZATION.md)

**What you'll learn:**
- Tracking resource ownership
- Granting implicit permissions to owners
- Combining ownership with role-based permissions
- Transferring ownership between users
- Handling nested resource ownership

**Time:** 30-45 minutes

**Prerequisites:**
- Completed Basic RBAC Tutorial
- Understanding of RBAC concepts

**Best for:** Developers building applications where users create and manage their own content (blogs, documents, projects).

---

### 3. [Tutorial: Custom Policy Development](TUTORIAL_CUSTOM_POLICIES.md)

**What you'll learn:**
- Creating custom authorization policies
- Implementing time-based, attribute-based, and network-based policies
- Combining multiple policies with AND/OR logic
- Testing policies thoroughly
- Best practices for policy development

**Time:** 45-60 minutes

**Prerequisites:**
- Completed Basic RBAC Tutorial
- Familiarity with C++ lambda functions

**Best for:** Advanced developers who need to implement complex business rules beyond simple permission checks.

---

### 4. [Authorization Scenarios Guide](AUTHORIZATION_SCENARIOS.md)

**What you'll learn:**
- Real-world authorization patterns
- Combining multiple authorization strategies
- Complete integration examples
- Common patterns and troubleshooting

**Time:** 30 minutes (reference)

**Prerequisites:**
- Completed at least the Basic RBAC Tutorial

**Best for:** Developers looking for practical examples and patterns to apply in their applications.

---

## Quick Reference Guides

Once you've completed the tutorials, use these quick reference guides:

- **[Authorization Setup Guide](AUTHORIZATION_SETUP.md)** - Complete setup instructions
- **[Authorization API Documentation](AUTHORIZATION_API.md)** - API reference for all components
- **[Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)** - Advanced patterns and optimization
- **[Authorization Policies Guide](AUTHORIZATION_POLICIES.md)** - Policy patterns and examples
- **[Authorization Policies Quick Reference](AUTHORIZATION_POLICIES_QUICKREF.md)** - Quick policy lookup
- **[Authorization Scenarios Quick Reference](AUTHORIZATION_SCENARIOS_QUICKREF.md)** - Common scenarios at a glance

## Code Examples

Explore working code examples:

- **[authorization_scenarios_example.cpp](authorization_scenarios_example.cpp)** - Complete scenarios
- **[authorization_policies_example.cpp](authorization_policies_example.cpp)** - Policy examples
- **[authorization_middleware_example.cpp](authorization_middleware_example.cpp)** - Middleware usage
- **[authorization_helpers_example.cpp](authorization_helpers_example.cpp)** - Helper utilities

## By Use Case

### I want to...

**...restrict access based on user roles**
→ Start with [Tutorial: Basic RBAC Setup](TUTORIAL_BASIC_RBAC.md)

**...let users edit only their own content**
→ See [Tutorial: Ownership-Based Authorization](TUTORIAL_OWNERSHIP_AUTHORIZATION.md)

**...implement time-based or location-based access**
→ Check out [Tutorial: Custom Policy Development](TUTORIAL_CUSTOM_POLICIES.md)

**...see complete real-world examples**
→ Browse [Authorization Scenarios Guide](AUTHORIZATION_SCENARIOS.md)

**...optimize authorization performance**
→ Read [Authorization Best Practices](AUTHORIZATION_BEST_PRACTICES.md)

**...understand the API**
→ Consult [Authorization API Documentation](AUTHORIZATION_API.md)

## Common Questions

### Do I need to complete all tutorials?

No! Start with the Basic RBAC tutorial, then choose the tutorials that match your needs:
- Building a blog or CMS? → Add Ownership-Based Authorization
- Need complex business rules? → Add Custom Policy Development
- Just need simple role-based access? → Basic RBAC is enough

### Can I skip the Basic RBAC tutorial?

We don't recommend it. The Basic RBAC tutorial covers fundamental concepts that the other tutorials build upon.

### How long will it take to learn?

- **Basic proficiency**: 1-2 hours (Basic RBAC + Scenarios)
- **Intermediate**: 3-4 hours (All tutorials)
- **Advanced**: 5+ hours (All tutorials + Best Practices + experimentation)

### What if I get stuck?

1. Check the **Troubleshooting** section in each tutorial
2. Review the [Authorization Scenarios Guide](AUTHORIZATION_SCENARIOS.md) for similar examples
3. Consult the [Authorization API Documentation](AUTHORIZATION_API.md)
4. Check the audit logs to see why authorization failed
5. Enable verbose errors in development mode

## Next Steps After Tutorials

Once you've completed the tutorials:

1. **Build something**: Apply what you learned in a real project
2. **Read best practices**: Learn optimization and advanced patterns
3. **Explore the code**: Study the framework's authorization implementation
4. **Contribute**: Share your own patterns and examples with the community

## Feedback

Found an issue or have a suggestion? Please let us know!

---

Happy learning! 🚀
