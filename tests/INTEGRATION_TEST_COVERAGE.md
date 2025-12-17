# Integration Test Coverage

This document describes the integration tests implemented for the Poco Web Framework.

## Test File: IntegrationTest.cpp

### Overview
The integration tests verify the complete request lifecycle from HTTP request to response, testing the interaction between all framework components including routing, controllers, view rendering, session management, and error handling.

### Test Setup
- Creates a temporary test environment with configuration, views, sessions, and logs directories
- Initializes an Application instance with test configuration
- Registers test routes and controllers
- Starts an HTTP server on port 9999 for testing
- Uses Poco's HTTP client to make actual HTTP requests to the server

### Test Cases

#### 1. CompleteRequestResponseFlow
**Requirements: 1.1, 1.2, 1.3, 1.4, 1.5**

Tests the complete flow from HTTP request to response:
- Makes an HTTP GET request to the index route "/"
- Verifies the request flows through the front controller
- Verifies routing matches the correct controller and action
- Verifies the controller generates the expected HTML response
- Verifies the response is returned to the client

**Expected Behavior:**
- Response contains `<h1>Index Page</h1>`
- Response is valid HTML with `<html>` and `</html>` tags

#### 2. RoutingWithParameterExtraction
**Requirements: 1.2, 1.3, 2.2**

Tests routing with URL parameter extraction:
- Makes requests to "/show/:id" with different ID values
- Verifies the router extracts parameters from the URL
- Verifies parameters are passed to the controller action
- Verifies the controller uses the parameters in the response

**Expected Behavior:**
- Request to "/show/123" returns "Show Page: 123"
- Request to "/show/456" returns "Show Page: 456"
- Different parameters produce different responses

#### 3. ControllerInvocationAndViewRendering
**Requirements: 1.3, 1.4, 3.4, 4.2**

Tests controller invocation and view rendering:
- Makes a request that triggers view rendering
- Verifies the controller invokes the view engine
- Verifies template variables are injected correctly
- Verifies the rendered HTML is returned in the response

**Expected Behavior:**
- Response contains `<title>Test Title</title>`
- Response contains `<h1>Test Title</h1>`
- Response contains `<p>Test Content</p>`
- Template variables are properly substituted

#### 4. SessionPersistenceAcrossRequests
**Requirements: 10.1, 10.4, 10.5**

Tests session management across multiple requests:
- Makes a request that sets a session value
- Makes a subsequent request that reads the session value
- Verifies session data persists between requests

**Note:** This test demonstrates the session mechanism at the component level. Full session testing with cookie extraction and passing would require additional HTTP client configuration.

**Expected Behavior:**
- First request successfully sets session data
- Session data is stored in the configured session storage
- Subsequent requests can access the stored session data

#### 5. Custom404Handler
**Requirements: 1.2, 2.6, 11.1**

Tests custom 404 handler for unmatched routes:
- Makes a request to a non-existent route
- Verifies the router invokes the custom 404 handler
- Verifies the response has 404 status code
- Verifies the custom error page is returned

**Expected Behavior:**
- Response status code is 404
- Response contains "404 Not Found" message
- Custom 404 handler is invoked instead of default behavior

#### 6. ErrorHandlingWithException
**Requirements: 11.1, 11.2**

Tests error handling when exceptions are thrown:
- Makes a request that throws an exception in the controller
- Verifies the exception is caught by the error handler
- Verifies an appropriate error response is returned
- Verifies the response has 500 status code

**Expected Behavior:**
- Response status code is 500
- Exception is caught and handled gracefully
- In development mode, error details are visible
- Application continues running after the error

#### 7. MultipleSequentialRequests
**Requirements: 1.1, 1.2, 1.3, 1.4, 1.5**

Tests handling multiple sequential requests:
- Makes 5 sequential requests to the same route
- Makes 3 sequential requests with different parameters
- Verifies each request is handled correctly
- Verifies no state leakage between requests

**Expected Behavior:**
- All requests return correct responses
- Each request is independent
- No state from one request affects another
- Server handles multiple requests without issues

#### 8. HTTPMethodRouting
**Requirements: 2.4**

Tests HTTP method constraints in routing:
- Makes a GET request to a GET-only route (should succeed)
- Makes a POST request to a GET-only route (should fail)
- Verifies routes respect HTTP method constraints

**Expected Behavior:**
- GET request to GET route returns 200 status
- POST request to GET route returns 404 status
- HTTP method constraints are enforced

#### 9. ViewRenderingProducesHTTPResponse
**Requirements: 1.4, 1.5**

Tests that view rendering produces proper HTTP responses:
- Makes a request that renders a view
- Verifies the response is valid HTML
- Verifies the response contains injected data
- Verifies proper HTTP response structure

**Expected Behavior:**
- Response is valid HTML with proper tags
- Template data is injected correctly
- Response can be parsed as HTML
- Content-Type header is set appropriately

#### 10. RouterDelegatesToMatchedController
**Requirements: 1.2, 1.3**

Tests router delegation to matched controllers:
- Makes requests to different routes
- Verifies each route invokes a different controller action
- Verifies responses are different for different routes
- Verifies correct controller/action mapping

**Expected Behavior:**
- Index route returns "Index Page"
- Show route returns "Show Page: {id}"
- View route returns rendered template
- Each route produces a unique response

## Test Infrastructure

### Test Controller: IntegrationTestController
A test controller that implements various actions for testing:
- `indexAction`: Returns a simple HTML page
- `showAction`: Returns a page with URL parameter
- `renderViewAction`: Renders a view template with data
- `sessionTestAction`: Sets a session value
- `sessionReadAction`: Reads a session value
- `throwErrorAction`: Throws an exception for error testing
- `notFoundAction`: Returns a 404 response

### Test Configuration
- Server runs on 127.0.0.1:9999
- File-based session storage
- Debug mode enabled
- Test views directory with sample templates
- Temporary directories for sessions and logs

### Helper Methods
- `startServer()`: Starts the HTTP server in a separate thread
- `stopServer()`: Stops the server and joins the thread
- `makeRequest()`: Makes an HTTP request and returns the response body
- `makeRequestWithStatus()`: Makes an HTTP request and returns status code and body

## Running the Tests

The integration tests are part of the `framework_tests` executable:

```bash
# Build the tests
cmake --build build --target framework_tests

# Run all tests
./build/tests/framework_tests

# Run only integration tests
./build/tests/framework_tests --gtest_filter=IntegrationTest.*
```

## Notes

1. **Server Startup**: Tests start a real HTTP server, so they take longer than unit tests
2. **Port Conflicts**: Tests use port 9999; ensure it's available
3. **Cleanup**: Tests clean up temporary directories after execution
4. **Thread Safety**: Server runs in a separate thread; proper synchronization is used
5. **Timeouts**: HTTP client has a 5-second timeout to prevent hanging tests

## Future Enhancements

Potential improvements for integration tests:
1. Full session cookie extraction and passing between requests
2. Testing with actual database connections
3. Testing file upload functionality end-to-end
4. Testing CSRF protection with form submissions
5. Testing middleware and request/response filters
6. Performance testing with concurrent requests
7. Testing with different configuration environments
