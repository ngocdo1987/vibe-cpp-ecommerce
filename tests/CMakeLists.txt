# Test executable sources
set(TEST_SOURCES
    # Core tests
    RouterTest.cpp
    FrontControllerTest.cpp
    
    # Ecommerce tests
    SlugServiceTest.cpp
    ProductTest.cpp
    CategoryTest.cpp
    
    # Configuration tests
    ConfigLoaderTest.cpp
    
    # Service Container tests
    ServiceContainerTest.cpp
    
    # View tests
    ViewEngineTest.cpp
    
    # Model tests
    QueryBuilderTest.cpp
    BaseModelTest.cpp
    
    # Security tests
    XSSFilterTest.cpp
    CSRFProtectionTest.cpp
    PasswordHasherTest.cpp
    
    # Authentication tests
    AuthConfigTest.cpp
    UserIdentityTest.cpp
    UserRepositoryTest.cpp
    CredentialValidatorTest.cpp
    RememberMeTokenRepositoryTest.cpp
    AuthEventDispatcherTest.cpp
    AuthenticationServiceTest.cpp
    AuthenticationMiddlewareTest.cpp
    AuthErrorFormatterTest.cpp
    AuthenticationServiceRegistrationTest.cpp
    AuthenticationRoutesTest.cpp
    
    # Authorization tests
    AuthorizationConfigTest.cpp
    PermissionTest.cpp
    PermissionRepositoryTest.cpp
    AuthorizationDecisionTest.cpp
    PolicyEngineTest.cpp
    AuthorizationCacheTest.cpp
    AuthorizationAuditorTest.cpp
    AuthorizationMiddlewareTest.cpp
    AuthorizationPoliciesExampleTest.cpp
    AuthorizationPerformanceTest.cpp
    
    # Error Handling tests
    FrameworkExceptionTest.cpp
    ErrorHandlerTest.cpp
    
    # Logging tests
    LoggerTest.cpp
    
    # Helper tests
    HelperRegistryTest.cpp
    
    # Integration tests
    IntegrationTest.cpp
    AuthorizationIntegrationTest.cpp
)

# Create test executable
add_executable(framework_tests ${TEST_SOURCES})

# Link dependencies
target_link_libraries(framework_tests
    PRIVATE
        poco_web_framework
        GTest::GTest
        GTest::Main
        rapidcheck
)

# Add tests to CTest
include(GoogleTest)
gtest_discover_tests(framework_tests)
