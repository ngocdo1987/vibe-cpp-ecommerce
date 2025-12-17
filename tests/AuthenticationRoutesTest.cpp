#include <gtest/gtest.h>
#include "../src/Application.h"
#include "../src/AuthenticationRoutes.h"
#include "../src/Router.h"
#include <memory>

/**
 * Test suite for authentication routes registration
 * 
 * Verifies that authentication routes are properly registered with the application
 * and can be matched by the router.
 * 
 * Requirements: 3.1, 5.4
 */
class AuthenticationRoutesTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create application instance
        app = std::make_unique<Application>();
        
        // Initialize with test configuration
        app->initialize("examples/config/app.yaml", "development");
        
        // Register authentication routes and controller
        PocoWebFramework::registerAuthentication(*app);
        
        // Get router for testing
        router = app->getRouter();
    }
    
    void TearDown() override {
        app.reset();
    }
    
    std::unique_ptr<Application> app;
    std::shared_ptr<Router> router;
};

/**
 * Test that GET /login route is registered
 * 
 * Requirements: 3.1, 8.1
 */
TEST_F(AuthenticationRoutesTest, GetLoginRouteIsRegistered) {
    // Match GET /login
    RouteMatch match = router->match("GET", "/login");
    
    // Verify route matched
    EXPECT_TRUE(match.matched);
    EXPECT_EQ("LoginController", match.controller);
    EXPECT_EQ("showLoginForm", match.action);
    EXPECT_TRUE(match.params.empty());
}

/**
 * Test that POST /login route is registered
 * 
 * Requirements: 3.1, 3.5
 */
TEST_F(AuthenticationRoutesTest, PostLoginRouteIsRegistered) {
    // Match POST /login
    RouteMatch match = router->match("POST", "/login");
    
    // Verify route matched
    EXPECT_TRUE(match.matched);
    EXPECT_EQ("LoginController", match.controller);
    EXPECT_EQ("processLogin", match.action);
    EXPECT_TRUE(match.params.empty());
}

/**
 * Test that POST /logout route is registered
 * 
 * Requirements: 5.4
 */
TEST_F(AuthenticationRoutesTest, PostLogoutRouteIsRegistered) {
    // Match POST /logout
    RouteMatch match = router->match("POST", "/logout");
    
    // Verify route matched
    EXPECT_TRUE(match.matched);
    EXPECT_EQ("LoginController", match.controller);
    EXPECT_EQ("processLogout", match.action);
    EXPECT_TRUE(match.params.empty());
}

/**
 * Test that GET /login does not match POST
 * 
 * Verifies that HTTP method constraints are properly enforced
 */
TEST_F(AuthenticationRoutesTest, GetLoginDoesNotMatchPost) {
    // Try to match POST against GET /login route
    RouteMatch match = router->match("POST", "/login");
    
    // Should match the POST /login route, not GET /login
    EXPECT_TRUE(match.matched);
    EXPECT_EQ("LoginController", match.controller);
    EXPECT_EQ("processLogin", match.action);
}

/**
 * Test that POST /login does not match GET
 * 
 * Verifies that HTTP method constraints are properly enforced
 */
TEST_F(AuthenticationRoutesTest, PostLoginDoesNotMatchGet) {
    // Try to match GET against POST /login route
    RouteMatch match = router->match("GET", "/login");
    
    // Should match the GET /login route, not POST /login
    EXPECT_TRUE(match.matched);
    EXPECT_EQ("LoginController", match.controller);
    EXPECT_EQ("showLoginForm", match.action);
}

/**
 * Test that GET /logout does not match (only POST is registered)
 * 
 * Verifies that only POST /logout is registered, not GET
 */
TEST_F(AuthenticationRoutesTest, GetLogoutDoesNotMatch) {
    // Try to match GET /logout
    RouteMatch match = router->match("GET", "/logout");
    
    // Should not match (or match default/404 handler)
    // Since we haven't set a default or 404 handler, matched should be false
    EXPECT_FALSE(match.matched);
}

/**
 * Test that all three authentication routes are distinct
 * 
 * Verifies that each route maps to the correct controller action
 */
TEST_F(AuthenticationRoutesTest, AllRoutesAreDistinct) {
    // Match all three routes
    RouteMatch getLogin = router->match("GET", "/login");
    RouteMatch postLogin = router->match("POST", "/login");
    RouteMatch postLogout = router->match("POST", "/logout");
    
    // Verify all matched
    EXPECT_TRUE(getLogin.matched);
    EXPECT_TRUE(postLogin.matched);
    EXPECT_TRUE(postLogout.matched);
    
    // Verify they map to different actions
    EXPECT_EQ("showLoginForm", getLogin.action);
    EXPECT_EQ("processLogin", postLogin.action);
    EXPECT_EQ("processLogout", postLogout.action);
    
    // Verify all use LoginController
    EXPECT_EQ("LoginController", getLogin.controller);
    EXPECT_EQ("LoginController", postLogin.controller);
    EXPECT_EQ("LoginController", postLogout.controller);
}

/**
 * Test that registerAuthenticationRoutes can be called separately
 * 
 * Verifies that routes can be registered without controller registration
 */
TEST_F(AuthenticationRoutesTest, CanRegisterRoutesOnly) {
    // Create a new application
    Application app2;
    app2.initialize("examples/config/app.yaml", "development");
    
    // Register only routes (not controller)
    PocoWebFramework::registerAuthenticationRoutes(app2);
    
    // Get router
    auto router2 = app2.getRouter();
    
    // Verify routes are registered
    RouteMatch getLogin = router2->match("GET", "/login");
    RouteMatch postLogin = router2->match("POST", "/login");
    RouteMatch postLogout = router2->match("POST", "/logout");
    
    EXPECT_TRUE(getLogin.matched);
    EXPECT_TRUE(postLogin.matched);
    EXPECT_TRUE(postLogout.matched);
}

/**
 * Test that registerLoginController can be called separately
 * 
 * Verifies that controller can be registered without routes
 */
TEST_F(AuthenticationRoutesTest, CanRegisterControllerOnly) {
    // Create a new application
    Application app2;
    app2.initialize("examples/config/app.yaml", "development");
    
    // Register only controller (not routes)
    PocoWebFramework::registerLoginController(app2);
    
    // This test just verifies no exceptions are thrown
    // Actual controller invocation would require a full integration test
    SUCCEED();
}

/**
 * Test that registerAuthentication registers both routes and controller
 * 
 * Verifies that the convenience function works correctly
 */
TEST_F(AuthenticationRoutesTest, RegisterAuthenticationRegistersEverything) {
    // Create a new application
    Application app2;
    app2.initialize("examples/config/app.yaml", "development");
    
    // Register everything
    PocoWebFramework::registerAuthentication(app2);
    
    // Get router
    auto router2 = app2.getRouter();
    
    // Verify routes are registered
    RouteMatch getLogin = router2->match("GET", "/login");
    RouteMatch postLogin = router2->match("POST", "/login");
    RouteMatch postLogout = router2->match("POST", "/logout");
    
    EXPECT_TRUE(getLogin.matched);
    EXPECT_TRUE(postLogin.matched);
    EXPECT_TRUE(postLogout.matched);
    
    EXPECT_EQ("LoginController", getLogin.controller);
    EXPECT_EQ("LoginController", postLogin.controller);
    EXPECT_EQ("LoginController", postLogout.controller);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
