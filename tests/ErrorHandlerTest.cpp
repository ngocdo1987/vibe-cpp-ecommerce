#include <gtest/gtest.h>
#include "ErrorHandler.h"
#include "Logger.h"
#include "Response.h"
#include "ViewEngine.h"
#include "FrameworkException.h"
#include <Poco/Net/HTTPServerResponse.h>
#include <memory>
#include <sstream>
#include <filesystem>

using namespace PocoWebFramework;

// Mock HTTPServerResponse for testing
class MockHTTPServerResponse : public Poco::Net::HTTPServerResponse {
public:
    MockHTTPServerResponse() : _status(200), _sent(false) {}
    
    void sendContinue() override {}
    
    std::ostream& send() override {
        _sent = true;
        return _body;
    }
    
    void sendFile(const std::string&, const std::string&) override {}
    
    void sendBuffer(const void*, std::size_t) override {}
    
    void redirect(const std::string&, HTTPStatus) override {}
    
    void requireAuthentication(const std::string&) override {}
    
    bool sent() const override {
        return _sent;
    }
    
    void setStatus(HTTPStatus status) {
        _status = static_cast<int>(status);
    }
    
    void setStatusAndReason(HTTPStatus status, const std::string&) {
        _status = static_cast<int>(status);
    }
    
    HTTPStatus getStatus() const {
        return static_cast<HTTPStatus>(_status);
    }
    
    std::string getBody() const {
        return _body.str();
    }
    
private:
    int _status;
    bool _sent;
    std::ostringstream _body;
};

// Test fixture for ErrorHandler tests
class ErrorHandlerTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test directory for logs
        testDir = "test_error_logs_" + std::to_string(std::time(nullptr));
        std::filesystem::create_directories(testDir);
        logPath = testDir + "/error.log";
        
        // Create logger
        logger = std::make_shared<Logger>(logPath, LogLevel::DEBUG);
    }
    
    void TearDown() override {
        // Clean up test files
        if (std::filesystem::exists(testDir)) {
            std::filesystem::remove_all(testDir);
        }
    }
    
    std::string testDir;
    std::string logPath;
    std::shared_ptr<Logger> logger;
    
    // Helper to read log file contents
    std::string readLogFile() {
        std::ifstream file(logPath);
        if (!file.is_open()) {
            return "";
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
};

// Unit test: Basic exception handling
TEST_F(ErrorHandlerTest, BasicExceptionHandling) {
    ErrorHandler handler("production", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("Test error message");
    handler.handleException(error, response);
    
    // Check that status is set to 500
    EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_INTERNAL_SERVER_ERROR);
    
    // Check that response body contains error information
    std::string body = mockResponse.getBody();
    EXPECT_FALSE(body.empty());
    EXPECT_NE(body.find("500"), std::string::npos);
}

// Unit test: FrameworkException with custom status code
TEST_F(ErrorHandlerTest, FrameworkExceptionStatusCode) {
    ErrorHandler handler("production", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    NotFoundException error("Resource not found");
    handler.handleException(error, response);
    
    // Check that status is set to 404
    EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_NOT_FOUND);
    
    std::string body = mockResponse.getBody();
    EXPECT_NE(body.find("404"), std::string::npos);
}

// Unit test: Development mode shows detailed errors
TEST_F(ErrorHandlerTest, DevelopmentModeShowsDetails) {
    ErrorHandler handler("development", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("Detailed error message");
    handler.handleException(error, response);
    
    std::string body = mockResponse.getBody();
    
    // In development mode, the actual error message should be visible
    EXPECT_NE(body.find("Detailed error message"), std::string::npos);
    EXPECT_NE(body.find("Development Mode"), std::string::npos);
}

// Unit test: Production mode shows generic errors
TEST_F(ErrorHandlerTest, ProductionModeShowsGenericErrors) {
    ErrorHandler handler("production", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("Sensitive internal error details");
    handler.handleException(error, response);
    
    std::string body = mockResponse.getBody();
    
    // In production mode, sensitive details should NOT be visible
    EXPECT_EQ(body.find("Sensitive internal error details"), std::string::npos);
    
    // Should show generic message instead
    EXPECT_NE(body.find("internal server error"), std::string::npos);
}

// Unit test: Error logging
TEST_F(ErrorHandlerTest, ErrorsAreLogged) {
    ErrorHandler handler("production", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("Error to be logged");
    handler.handleException(error, response);
    
    // Give a moment for file I/O
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    // Check that error was logged
    std::string logContent = readLogFile();
    EXPECT_NE(logContent.find("Error to be logged"), std::string::npos);
    EXPECT_NE(logContent.find("[ERROR]"), std::string::npos);
}

// Unit test: Different status codes get different log levels
TEST_F(ErrorHandlerTest, StatusCodeLogLevels) {
    ErrorHandler handler("production", logger);
    
    // 404 should be logged as WARNING
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        NotFoundException error("Not found");
        handler.handleException(error, response);
    }
    
    // 500 should be logged as ERROR
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        std::runtime_error error("Server error");
        handler.handleException(error, response);
    }
    
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    std::string logContent = readLogFile();
    EXPECT_NE(logContent.find("[WARNING]"), std::string::npos);
    EXPECT_NE(logContent.find("[ERROR]"), std::string::npos);
}

// Unit test: Custom error page support
TEST_F(ErrorHandlerTest, CustomErrorPage) {
    // Create a test views directory
    std::string viewsDir = testDir + "/views";
    std::filesystem::create_directories(viewsDir);
    
    // Create a custom 404 error template
    std::string errorTemplate = viewsDir + "/error404.html";
    std::ofstream templateFile(errorTemplate);
    templateFile << "<html><body><h1>Custom 404 Page</h1><p>{{ message }}</p></body></html>";
    templateFile.close();
    
    // Create ViewEngine and ErrorHandler
    auto viewEngine = std::make_shared<ViewEngine>(viewsDir);
    ErrorHandler handler("production", logger);
    handler.setViewEngine(viewEngine);
    handler.setCustomErrorPage(404, "error404");
    
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    NotFoundException error("Page not found");
    handler.handleException(error, response);
    
    std::string body = mockResponse.getBody();
    EXPECT_NE(body.find("Custom 404 Page"), std::string::npos);
}

// Unit test: Environment detection
TEST_F(ErrorHandlerTest, EnvironmentDetection) {
    ErrorHandler devHandler("development", logger);
    ErrorHandler prodHandler("production", logger);
    ErrorHandler devHandler2("dev", logger);
    
    EXPECT_TRUE(devHandler.isDevelopment());
    EXPECT_FALSE(prodHandler.isDevelopment());
    EXPECT_TRUE(devHandler2.isDevelopment());
    
    EXPECT_EQ(devHandler.getEnvironment(), "development");
    EXPECT_EQ(prodHandler.getEnvironment(), "production");
}

// Unit test: HTML escaping in error messages
TEST_F(ErrorHandlerTest, HtmlEscaping) {
    ErrorHandler handler("development", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("<script>alert('xss')</script>");
    handler.handleException(error, response);
    
    std::string body = mockResponse.getBody();
    
    // Script tags should be escaped
    EXPECT_EQ(body.find("<script>"), std::string::npos);
    EXPECT_NE(body.find("&lt;script&gt;"), std::string::npos);
}

// Unit test: Multiple exception types
TEST_F(ErrorHandlerTest, MultipleExceptionTypes) {
    ErrorHandler handler("production", logger);
    
    // Test NotFoundException (404)
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        NotFoundException error("Not found");
        handler.handleException(error, response);
        EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_NOT_FOUND);
    }
    
    // Test UnauthorizedException (401)
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        UnauthorizedException error("Unauthorized");
        handler.handleException(error, response);
        EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_UNAUTHORIZED);
    }
    
    // Test ForbiddenException (403)
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        ForbiddenException error("Forbidden");
        handler.handleException(error, response);
        EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_FORBIDDEN);
    }
    
    // Test ValidationException (422)
    {
        MockHTTPServerResponse mockResponse;
        Response response(mockResponse);
        ValidationException error("Validation failed");
        handler.handleException(error, response);
        EXPECT_EQ(mockResponse.getStatus(), Poco::Net::HTTPResponse::HTTP_UNPROCESSABLE_ENTITY);
    }
}

// Unit test: Custom error page fallback on render failure
TEST_F(ErrorHandlerTest, CustomErrorPageFallback) {
    // Create ViewEngine with non-existent views directory
    auto viewEngine = std::make_shared<ViewEngine>("/nonexistent/path");
    ErrorHandler handler("production", logger);
    handler.setViewEngine(viewEngine);
    handler.setCustomErrorPage(404, "nonexistent_template");
    
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    NotFoundException error("Not found");
    handler.handleException(error, response);
    
    // Should fall back to default error page
    std::string body = mockResponse.getBody();
    EXPECT_FALSE(body.empty());
    EXPECT_NE(body.find("404"), std::string::npos);
}

// Unit test: Error response contains proper HTML structure
TEST_F(ErrorHandlerTest, ProperHtmlStructure) {
    ErrorHandler handler("production", logger);
    MockHTTPServerResponse mockResponse;
    Response response(mockResponse);
    
    std::runtime_error error("Test error");
    handler.handleException(error, response);
    
    std::string body = mockResponse.getBody();
    
    // Check for basic HTML structure
    EXPECT_NE(body.find("<!DOCTYPE html>"), std::string::npos);
    EXPECT_NE(body.find("<html"), std::string::npos);
    EXPECT_NE(body.find("</html>"), std::string::npos);
    EXPECT_NE(body.find("<head>"), std::string::npos);
    EXPECT_NE(body.find("<body>"), std::string::npos);
}
