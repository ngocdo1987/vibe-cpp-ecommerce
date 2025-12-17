#include <gtest/gtest.h>
#include "Router.h"

/**
 * Test suite for Route and RouteMatch structures.
 * Validates that the structures are properly defined and can be instantiated.
 * 
 * These tests verify Requirements 2.1 and 2.2:
 * - Route struct with method, pattern (regex), controller, action, and parameter names
 * - RouteMatch struct with matched flag, controller, action, and extracted parameters
 */

TEST(RouteStructTest, RouteStructCreation) {
    // Test that Route struct can be created and fields are accessible
    Route route;
    route.method = "GET";
    route.pattern = std::regex("/users");
    route.controller = "UserController";
    route.action = "index";
    route.paramNames = {};
    
    EXPECT_EQ(route.method, "GET");
    EXPECT_EQ(route.controller, "UserController");
    EXPECT_EQ(route.action, "index");
    EXPECT_TRUE(route.paramNames.empty());
}

TEST(RouteStructTest, RouteStructWithParameters) {
    // Test Route struct with parameter names
    Route route;
    route.method = "GET";
    route.pattern = std::regex("/users/(\\d+)");
    route.controller = "UserController";
    route.action = "show";
    route.paramNames = {"id"};
    
    EXPECT_EQ(route.method, "GET");
    EXPECT_EQ(route.controller, "UserController");
    EXPECT_EQ(route.action, "show");
    EXPECT_EQ(route.paramNames.size(), 1);
    EXPECT_EQ(route.paramNames[0], "id");
}

TEST(RouteStructTest, RouteStructMultipleParameters) {
    // Test Route struct with multiple parameter names
    Route route;
    route.method = "GET";
    route.pattern = std::regex("/posts/(\\d+)/comments/(\\d+)");
    route.controller = "CommentController";
    route.action = "show";
    route.paramNames = {"post_id", "comment_id"};
    
    EXPECT_EQ(route.paramNames.size(), 2);
    EXPECT_EQ(route.paramNames[0], "post_id");
    EXPECT_EQ(route.paramNames[1], "comment_id");
}

TEST(RouteStructTest, RegexPatternMatching) {
    // Test that regex pattern in Route struct works correctly
    Route route;
    route.pattern = std::regex("^/users/(\\d+)$");
    
    std::string url1 = "/users/123";
    std::string url2 = "/users/abc";
    std::string url3 = "/users/123/extra";
    
    EXPECT_TRUE(std::regex_match(url1, route.pattern));
    EXPECT_FALSE(std::regex_match(url2, route.pattern));
    EXPECT_FALSE(std::regex_match(url3, route.pattern));
}

TEST(RouteMatchTest, RouteMatchStructCreation) {
    // Test that RouteMatch struct can be created and fields are accessible
    RouteMatch match;
    match.matched = true;
    match.controller = "HomeController";
    match.action = "index";
    match.params = {};
    
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "HomeController");
    EXPECT_EQ(match.action, "index");
    EXPECT_TRUE(match.params.empty());
}

TEST(RouteMatchTest, RouteMatchWithParameters) {
    // Test RouteMatch struct with extracted parameters
    RouteMatch match;
    match.matched = true;
    match.controller = "UserController";
    match.action = "show";
    match.params["id"] = "123";
    match.params["format"] = "json";
    
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "UserController");
    EXPECT_EQ(match.action, "show");
    EXPECT_EQ(match.params.size(), 2);
    EXPECT_EQ(match.params["id"], "123");
    EXPECT_EQ(match.params["format"], "json");
}

TEST(RouteMatchTest, RouteMatchNotMatched) {
    // Test RouteMatch struct when no route is matched
    RouteMatch match;
    match.matched = false;
    match.controller = "";
    match.action = "";
    match.params = {};
    
    EXPECT_FALSE(match.matched);
    EXPECT_EQ(match.controller, "");
    EXPECT_EQ(match.action, "");
    EXPECT_TRUE(match.params.empty());
}

TEST(RouteMatchTest, RouteMatchParameterAccess) {
    // Test accessing parameters from RouteMatch
    RouteMatch match;
    match.matched = true;
    match.controller = "PostController";
    match.action = "show";
    match.params["id"] = "456";
    
    // Verify parameter can be accessed
    EXPECT_EQ(match.params.count("id"), 1);
    EXPECT_EQ(match.params["id"], "456");
    
    // Verify non-existent parameter
    EXPECT_EQ(match.params.count("nonexistent"), 0);
}

/**
 * Test suite for Router class.
 * Validates route registration, pattern compilation, and route matching.
 * 
 * These tests verify Requirements 2.1, 2.2, 2.5, and 2.6:
 * - addRoute method that compiles URL patterns to regex
 * - Support for parameter placeholders (e.g., :id, :name)
 * - setDefaultRoute and set404Handler methods
 */

TEST(RouterTest, AddStaticRoute) {
    // Test adding a simple static route
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    
    // Match the exact route
    RouteMatch match = router.match("GET", "/users");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "UserController");
    EXPECT_EQ(match.action, "index");
    EXPECT_TRUE(match.params.empty());
}

TEST(RouterTest, AddParameterizedRoute) {
    // Test adding a route with a parameter placeholder
    Router router;
    router.addRoute("GET", "/users/:id", "UserController", "show");
    
    // Match and extract parameter
    RouteMatch match = router.match("GET", "/users/123");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "UserController");
    EXPECT_EQ(match.action, "show");
    EXPECT_EQ(match.params.size(), 1);
    EXPECT_EQ(match.params["id"], "123");
}

TEST(RouterTest, AddRouteWithMultipleParameters) {
    // Test adding a route with multiple parameter placeholders
    Router router;
    router.addRoute("GET", "/posts/:post_id/comments/:comment_id", 
                   "CommentController", "show");
    
    // Match and extract multiple parameters
    RouteMatch match = router.match("GET", "/posts/42/comments/99");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "CommentController");
    EXPECT_EQ(match.action, "show");
    EXPECT_EQ(match.params.size(), 2);
    EXPECT_EQ(match.params["post_id"], "42");
    EXPECT_EQ(match.params["comment_id"], "99");
}

TEST(RouterTest, HTTPMethodConstraint) {
    // Test that routes respect HTTP method constraints
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.addRoute("POST", "/users", "UserController", "store");
    
    // GET request should match GET route
    RouteMatch getMatch = router.match("GET", "/users");
    EXPECT_TRUE(getMatch.matched);
    EXPECT_EQ(getMatch.action, "index");
    
    // POST request should match POST route
    RouteMatch postMatch = router.match("POST", "/users");
    EXPECT_TRUE(postMatch.matched);
    EXPECT_EQ(postMatch.action, "store");
    
    // PUT request should not match either
    RouteMatch putMatch = router.match("PUT", "/users");
    EXPECT_FALSE(putMatch.matched);
}

TEST(RouterTest, SetDefaultRoute) {
    // Test setting a default route
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.setDefaultRoute("HomeController", "index");
    
    // Unmatched route should use default
    RouteMatch match = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "HomeController");
    EXPECT_EQ(match.action, "index");
}

TEST(RouterTest, Set404Handler) {
    // Test setting a custom 404 handler
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.set404Handler("ErrorController", "notFound");
    
    // Unmatched route should use 404 handler
    RouteMatch match = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "ErrorController");
    EXPECT_EQ(match.action, "notFound");
}

TEST(RouterTest, 404HandlerTakesPrecedenceOverDefault) {
    // Test that 404 handler takes precedence over default route
    Router router;
    router.setDefaultRoute("HomeController", "index");
    router.set404Handler("ErrorController", "notFound");
    
    // Unmatched route should use 404 handler, not default
    RouteMatch match = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "ErrorController");
    EXPECT_EQ(match.action, "notFound");
}

TEST(RouterTest, FirstMatchingRouteWins) {
    // Test that the first matching route is selected
    Router router;
    router.addRoute("GET", "/users/:id", "UserController", "show");
    router.addRoute("GET", "/users/:name", "UserController", "showByName");
    
    // Should match the first route
    RouteMatch match = router.match("GET", "/users/123");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.action, "show");
    EXPECT_EQ(match.params["id"], "123");
}

TEST(RouterTest, NoMatchWithoutDefaultOr404) {
    // Test that unmatched routes return matched=false when no default/404 set
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    
    RouteMatch match = router.match("GET", "/nonexistent");
    EXPECT_FALSE(match.matched);
}

TEST(RouterTest, ParameterWithUnderscores) {
    // Test parameter names with underscores
    Router router;
    router.addRoute("GET", "/posts/:post_id", "PostController", "show");
    
    RouteMatch match = router.match("GET", "/posts/456");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.params["post_id"], "456");
}

TEST(RouterTest, ParameterWithNumbers) {
    // Test parameter names with numbers
    Router router;
    router.addRoute("GET", "/items/:item1", "ItemController", "show");
    
    RouteMatch match = router.match("GET", "/items/abc");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.params["item1"], "abc");
}

TEST(RouterTest, StaticRouteDoesNotMatchPartial) {
    // Test that static routes don't match partial paths
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    
    // Should not match with extra path segments
    RouteMatch match = router.match("GET", "/users/123");
    EXPECT_FALSE(match.matched);
}

TEST(RouterTest, ParameterDoesNotMatchSlash) {
    // Test that parameters don't match across path separators
    Router router;
    router.addRoute("GET", "/users/:id", "UserController", "show");
    
    // Should not match with extra path segments
    RouteMatch match = router.match("GET", "/users/123/edit");
    EXPECT_FALSE(match.matched);
}

TEST(RouterTest, SpecialCharactersInStaticPath) {
    // Test that special regex characters in paths are escaped
    Router router;
    router.addRoute("GET", "/api/v1.0/users", "UserController", "index");
    
    RouteMatch match = router.match("GET", "/api/v1.0/users");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "UserController");
}

TEST(RouterTest, EmptyParameterValue) {
    // Test that empty parameter values don't match
    Router router;
    router.addRoute("GET", "/users/:id", "UserController", "show");
    
    // Empty parameter should not match
    RouteMatch match = router.match("GET", "/users/");
    EXPECT_FALSE(match.matched);
}

TEST(RouterTest, MultipleRoutesWithDifferentMethods) {
    // Test multiple routes with different HTTP methods
    Router router;
    router.addRoute("GET", "/users/:id", "UserController", "show");
    router.addRoute("PUT", "/users/:id", "UserController", "update");
    router.addRoute("DELETE", "/users/:id", "UserController", "destroy");
    
    // Test GET
    RouteMatch getMatch = router.match("GET", "/users/123");
    EXPECT_TRUE(getMatch.matched);
    EXPECT_EQ(getMatch.action, "show");
    
    // Test PUT
    RouteMatch putMatch = router.match("PUT", "/users/123");
    EXPECT_TRUE(putMatch.matched);
    EXPECT_EQ(putMatch.action, "update");
    
    // Test DELETE
    RouteMatch deleteMatch = router.match("DELETE", "/users/123");
    EXPECT_TRUE(deleteMatch.matched);
    EXPECT_EQ(deleteMatch.action, "destroy");
}

/**
 * Unit tests for default route and 404 handler functionality.
 * 
 * These tests verify Requirements 2.5 and 2.6:
 * - Default route invocation when no routes match
 * - Custom 404 handler invocation for unmatched routes
 */

TEST(RouterDefaultAndNotFoundTest, DefaultRouteInvokedWhenNoMatch) {
    // Test that default route is invoked when no routes match
    // Requirements: 2.5
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.addRoute("POST", "/users", "UserController", "store");
    router.setDefaultRoute("DefaultController", "defaultAction");
    
    // Test with unmatched path
    RouteMatch match1 = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "DefaultController");
    EXPECT_EQ(match1.action, "defaultAction");
    EXPECT_TRUE(match1.params.empty());
    
    // Test with unmatched HTTP method
    RouteMatch match2 = router.match("DELETE", "/users");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "DefaultController");
    EXPECT_EQ(match2.action, "defaultAction");
    EXPECT_TRUE(match2.params.empty());
}

TEST(RouterDefaultAndNotFoundTest, DefaultRouteWithMultipleUnmatchedPaths) {
    // Test that default route handles various unmatched paths
    // Requirements: 2.5
    Router router;
    router.addRoute("GET", "/api/users", "UserController", "index");
    router.setDefaultRoute("HomeController", "home");
    
    // Test various unmatched paths
    std::vector<std::string> unmatchedPaths = {
        "/",
        "/about",
        "/contact",
        "/api/posts",
        "/users/123/profile"
    };
    
    for (const auto& path : unmatchedPaths) {
        RouteMatch match = router.match("GET", path);
        EXPECT_TRUE(match.matched) << "Failed for path: " << path;
        EXPECT_EQ(match.controller, "HomeController") << "Failed for path: " << path;
        EXPECT_EQ(match.action, "home") << "Failed for path: " << path;
    }
}

TEST(RouterDefaultAndNotFoundTest, DefaultRouteDoesNotOverrideMatchedRoutes) {
    // Test that default route doesn't interfere with matched routes
    // Requirements: 2.5
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.addRoute("GET", "/posts/:id", "PostController", "show");
    router.setDefaultRoute("DefaultController", "defaultAction");
    
    // Matched routes should still work
    RouteMatch match1 = router.match("GET", "/users");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "UserController");
    EXPECT_EQ(match1.action, "index");
    
    RouteMatch match2 = router.match("GET", "/posts/42");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "PostController");
    EXPECT_EQ(match2.action, "show");
    EXPECT_EQ(match2.params["id"], "42");
    
    // Unmatched route should use default
    RouteMatch match3 = router.match("GET", "/other");
    EXPECT_TRUE(match3.matched);
    EXPECT_EQ(match3.controller, "DefaultController");
    EXPECT_EQ(match3.action, "defaultAction");
}

TEST(RouterDefaultAndNotFoundTest, Custom404HandlerInvokedWhenNoMatch) {
    // Test that custom 404 handler is invoked when no routes match
    // Requirements: 2.6
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.addRoute("POST", "/users", "UserController", "store");
    router.set404Handler("ErrorController", "notFound");
    
    // Test with unmatched path
    RouteMatch match1 = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "ErrorController");
    EXPECT_EQ(match1.action, "notFound");
    EXPECT_TRUE(match1.params.empty());
    
    // Test with unmatched HTTP method
    RouteMatch match2 = router.match("PUT", "/users");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "ErrorController");
    EXPECT_EQ(match2.action, "notFound");
    EXPECT_TRUE(match2.params.empty());
}

TEST(RouterDefaultAndNotFoundTest, Custom404HandlerWithMultipleUnmatchedPaths) {
    // Test that 404 handler handles various unmatched paths
    // Requirements: 2.6
    Router router;
    router.addRoute("GET", "/api/users", "UserController", "index");
    router.set404Handler("ErrorController", "handleNotFound");
    
    // Test various unmatched paths
    std::vector<std::string> unmatchedPaths = {
        "/",
        "/invalid",
        "/api/invalid",
        "/users/abc/xyz",
        "/missing/resource"
    };
    
    for (const auto& path : unmatchedPaths) {
        RouteMatch match = router.match("GET", path);
        EXPECT_TRUE(match.matched) << "Failed for path: " << path;
        EXPECT_EQ(match.controller, "ErrorController") << "Failed for path: " << path;
        EXPECT_EQ(match.action, "handleNotFound") << "Failed for path: " << path;
    }
}

TEST(RouterDefaultAndNotFoundTest, Custom404HandlerDoesNotOverrideMatchedRoutes) {
    // Test that 404 handler doesn't interfere with matched routes
    // Requirements: 2.6
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.addRoute("GET", "/posts/:id", "PostController", "show");
    router.set404Handler("ErrorController", "notFound");
    
    // Matched routes should still work
    RouteMatch match1 = router.match("GET", "/users");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "UserController");
    EXPECT_EQ(match1.action, "index");
    
    RouteMatch match2 = router.match("GET", "/posts/42");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "PostController");
    EXPECT_EQ(match2.action, "show");
    EXPECT_EQ(match2.params["id"], "42");
    
    // Unmatched route should use 404 handler
    RouteMatch match3 = router.match("GET", "/other");
    EXPECT_TRUE(match3.matched);
    EXPECT_EQ(match3.controller, "ErrorController");
    EXPECT_EQ(match3.action, "notFound");
}

TEST(RouterDefaultAndNotFoundTest, 404HandlerPrecedenceOverDefault) {
    // Test that 404 handler takes precedence over default route
    // Requirements: 2.5, 2.6
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.setDefaultRoute("DefaultController", "defaultAction");
    router.set404Handler("ErrorController", "notFound");
    
    // Unmatched route should use 404 handler, not default
    RouteMatch match = router.match("GET", "/nonexistent");
    EXPECT_TRUE(match.matched);
    EXPECT_EQ(match.controller, "ErrorController");
    EXPECT_EQ(match.action, "notFound");
    EXPECT_NE(match.controller, "DefaultController");
}

TEST(RouterDefaultAndNotFoundTest, DefaultRouteWithNoRegisteredRoutes) {
    // Test default route when no routes are registered
    // Requirements: 2.5
    Router router;
    router.setDefaultRoute("DefaultController", "defaultAction");
    
    // Any request should use default route
    RouteMatch match1 = router.match("GET", "/");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "DefaultController");
    EXPECT_EQ(match1.action, "defaultAction");
    
    RouteMatch match2 = router.match("POST", "/anything");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "DefaultController");
    EXPECT_EQ(match2.action, "defaultAction");
}

TEST(RouterDefaultAndNotFoundTest, Custom404HandlerWithNoRegisteredRoutes) {
    // Test 404 handler when no routes are registered
    // Requirements: 2.6
    Router router;
    router.set404Handler("ErrorController", "notFound");
    
    // Any request should use 404 handler
    RouteMatch match1 = router.match("GET", "/");
    EXPECT_TRUE(match1.matched);
    EXPECT_EQ(match1.controller, "ErrorController");
    EXPECT_EQ(match1.action, "notFound");
    
    RouteMatch match2 = router.match("POST", "/anything");
    EXPECT_TRUE(match2.matched);
    EXPECT_EQ(match2.controller, "ErrorController");
    EXPECT_EQ(match2.action, "notFound");
}

TEST(RouterDefaultAndNotFoundTest, DefaultRouteWithDifferentHTTPMethods) {
    // Test that default route works for all HTTP methods
    // Requirements: 2.5
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.setDefaultRoute("DefaultController", "defaultAction");
    
    std::vector<std::string> methods = {"GET", "POST", "PUT", "DELETE", "PATCH", "OPTIONS"};
    
    for (const auto& method : methods) {
        RouteMatch match = router.match(method, "/unmatched");
        EXPECT_TRUE(match.matched) << "Failed for method: " << method;
        EXPECT_EQ(match.controller, "DefaultController") << "Failed for method: " << method;
        EXPECT_EQ(match.action, "defaultAction") << "Failed for method: " << method;
    }
}

TEST(RouterDefaultAndNotFoundTest, Custom404HandlerWithDifferentHTTPMethods) {
    // Test that 404 handler works for all HTTP methods
    // Requirements: 2.6
    Router router;
    router.addRoute("GET", "/users", "UserController", "index");
    router.set404Handler("ErrorController", "notFound");
    
    std::vector<std::string> methods = {"GET", "POST", "PUT", "DELETE", "PATCH", "OPTIONS"};
    
    for (const auto& method : methods) {
        RouteMatch match = router.match(method, "/unmatched");
        EXPECT_TRUE(match.matched) << "Failed for method: " << method;
        EXPECT_EQ(match.controller, "ErrorController") << "Failed for method: " << method;
        EXPECT_EQ(match.action, "notFound") << "Failed for method: " << method;
    }
}
