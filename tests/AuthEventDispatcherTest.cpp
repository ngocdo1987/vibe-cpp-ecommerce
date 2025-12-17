#include <gtest/gtest.h>
#include "AuthEventDispatcher.h"
#include "Logger.h"
#include "UserIdentity.h"
#include <memory>
#include <vector>
#include <stdexcept>
#include <fstream>

using namespace PocoWebFramework;

// Test fixture for AuthEventDispatcher tests
class AuthEventDispatcherTest : public ::testing::Test {
protected:
    std::shared_ptr<Logger> logger;
    std::shared_ptr<AuthEventDispatcher> dispatcher;
    std::string logPath;
    
    void SetUp() override {
        // Create temporary log file for testing
        logPath = "test_auth_event_dispatcher.log";
        logger = std::make_shared<Logger>(logPath, LogLevel::DEBUG);
        dispatcher = std::make_shared<AuthEventDispatcher>(logger);
    }
    
    void TearDown() override {
        // Clean up log file
        std::remove(logPath.c_str());
    }
    
    // Helper to read log file contents
    std::string readLogFile() {
        std::ifstream file(logPath);
        std::string content((std::istreambuf_iterator<char>(file)),
                           std::istreambuf_iterator<char>());
        return content;
    }
};

// Unit test: RegisterHandler adds handler successfully
TEST_F(AuthEventDispatcherTest, RegisterHandlerAddsHandlerSuccessfully) {
    bool handlerCalled = false;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        handlerCalled = true;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    EXPECT_TRUE(handlerCalled);
}

// Unit test: Multiple handlers for same event
TEST_F(AuthEventDispatcherTest, MultipleHandlersForSameEvent) {
    int callCount = 0;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callCount++;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callCount++;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callCount++;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    EXPECT_EQ(callCount, 3);
}

// Unit test: Handlers for different events are independent
TEST_F(AuthEventDispatcherTest, HandlersForDifferentEventsAreIndependent) {
    bool loginSuccessCalled = false;
    bool loginFailureCalled = false;
    bool logoutCalled = false;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        loginSuccessCalled = true;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [&](const AuthEventData& data) {
        loginFailureCalled = true;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGOUT, [&](const AuthEventData& data) {
        logoutCalled = true;
    });
    
    // Dispatch LOGIN_SUCCESS
    AuthEventData eventData1(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData1);
    
    EXPECT_TRUE(loginSuccessCalled);
    EXPECT_FALSE(loginFailureCalled);
    EXPECT_FALSE(logoutCalled);
    
    // Reset and dispatch LOGIN_FAILURE
    loginSuccessCalled = false;
    AuthEventData eventData2(AuthEvent::LOGIN_FAILURE);
    dispatcher->dispatch(eventData2);
    
    EXPECT_FALSE(loginSuccessCalled);
    EXPECT_TRUE(loginFailureCalled);
    EXPECT_FALSE(logoutCalled);
}

// Unit test: Dispatch with no registered handlers does not crash
TEST_F(AuthEventDispatcherTest, DispatchWithNoRegisteredHandlersDoesNotCrash) {
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    
    // Should not throw or crash
    EXPECT_NO_THROW(dispatcher->dispatch(eventData));
}

// Unit test: Handler receives correct event data
TEST_F(AuthEventDispatcherTest, HandlerReceivesCorrectEventData) {
    auto user = std::make_shared<UserIdentity>(1, "testuser", "test@example.com");
    AuthEventData receivedData;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        receivedData = data;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
    eventData.ipAddress = "192.168.1.1";
    eventData.userAgent = "Mozilla/5.0";
    eventData.metadata["session_id"] = "abc123";
    
    dispatcher->dispatch(eventData);
    
    EXPECT_EQ(receivedData.event, AuthEvent::LOGIN_SUCCESS);
    EXPECT_EQ(receivedData.user->getId(), 1);
    EXPECT_EQ(receivedData.user->getUsername(), "testuser");
    EXPECT_EQ(receivedData.ipAddress, "192.168.1.1");
    EXPECT_EQ(receivedData.userAgent, "Mozilla/5.0");
    EXPECT_EQ(receivedData.metadata["session_id"], "abc123");
}

// Unit test: Handler exception is caught and logged
TEST_F(AuthEventDispatcherTest, HandlerExceptionIsCaughtAndLogged) {
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
        throw std::runtime_error("Test exception");
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    
    // Should not throw
    EXPECT_NO_THROW(dispatcher->dispatch(eventData));
    
    // Check that exception was logged
    std::string logContent = readLogFile();
    EXPECT_TRUE(logContent.find("Exception in authentication event handler") != std::string::npos);
    EXPECT_TRUE(logContent.find("LOGIN_SUCCESS") != std::string::npos);
    EXPECT_TRUE(logContent.find("Test exception") != std::string::npos);
}

// Unit test: Handler exception does not stop other handlers
TEST_F(AuthEventDispatcherTest, HandlerExceptionDoesNotStopOtherHandlers) {
    int handler1Called = 0;
    int handler2Called = 0;
    int handler3Called = 0;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        handler1Called++;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        handler2Called++;
        throw std::runtime_error("Handler 2 exception");
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        handler3Called++;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    // All handlers should have been called
    EXPECT_EQ(handler1Called, 1);
    EXPECT_EQ(handler2Called, 1);
    EXPECT_EQ(handler3Called, 1);
}

// Unit test: Multiple handler exceptions are all logged
TEST_F(AuthEventDispatcherTest, MultipleHandlerExceptionsAreAllLogged) {
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
        throw std::runtime_error("Exception 1");
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
        throw std::runtime_error("Exception 2");
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [](const AuthEventData& data) {
        throw std::runtime_error("Exception 3");
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
    dispatcher->dispatch(eventData);
    
    std::string logContent = readLogFile();
    EXPECT_TRUE(logContent.find("Exception 1") != std::string::npos);
    EXPECT_TRUE(logContent.find("Exception 2") != std::string::npos);
    EXPECT_TRUE(logContent.find("Exception 3") != std::string::npos);
}

// Unit test: Non-standard exception is caught and logged
TEST_F(AuthEventDispatcherTest, NonStandardExceptionIsCaughtAndLogged) {
    dispatcher->registerHandler(AuthEvent::LOGOUT, [](const AuthEventData& data) {
        throw 42;  // Non-standard exception
    });
    
    AuthEventData eventData(AuthEvent::LOGOUT);
    
    // Should not throw
    EXPECT_NO_THROW(dispatcher->dispatch(eventData));
    
    // Check that exception was logged
    std::string logContent = readLogFile();
    EXPECT_TRUE(logContent.find("Unknown exception in authentication event handler") != std::string::npos);
    EXPECT_TRUE(logContent.find("LOGOUT") != std::string::npos);
}

// Unit test: All event types can be dispatched
TEST_F(AuthEventDispatcherTest, AllEventTypesCanBeDispatched) {
    std::vector<AuthEvent> dispatchedEvents;
    
    auto handler = [&](const AuthEventData& data) {
        dispatchedEvents.push_back(data.event);
    };
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, handler);
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, handler);
    dispatcher->registerHandler(AuthEvent::LOGOUT, handler);
    dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED, handler);
    dispatcher->registerHandler(AuthEvent::PASSWORD_CHANGED, handler);
    dispatcher->registerHandler(AuthEvent::REMEMBER_ME_USED, handler);
    
    dispatcher->dispatch(AuthEventData(AuthEvent::LOGIN_SUCCESS));
    dispatcher->dispatch(AuthEventData(AuthEvent::LOGIN_FAILURE));
    dispatcher->dispatch(AuthEventData(AuthEvent::LOGOUT));
    dispatcher->dispatch(AuthEventData(AuthEvent::ACCOUNT_LOCKED));
    dispatcher->dispatch(AuthEventData(AuthEvent::PASSWORD_CHANGED));
    dispatcher->dispatch(AuthEventData(AuthEvent::REMEMBER_ME_USED));
    
    EXPECT_EQ(dispatchedEvents.size(), 6);
    EXPECT_EQ(dispatchedEvents[0], AuthEvent::LOGIN_SUCCESS);
    EXPECT_EQ(dispatchedEvents[1], AuthEvent::LOGIN_FAILURE);
    EXPECT_EQ(dispatchedEvents[2], AuthEvent::LOGOUT);
    EXPECT_EQ(dispatchedEvents[3], AuthEvent::ACCOUNT_LOCKED);
    EXPECT_EQ(dispatchedEvents[4], AuthEvent::PASSWORD_CHANGED);
    EXPECT_EQ(dispatchedEvents[5], AuthEvent::REMEMBER_ME_USED);
}

// Unit test: Handler can access user identity
TEST_F(AuthEventDispatcherTest, HandlerCanAccessUserIdentity) {
    auto user = std::make_shared<UserIdentity>(42, "john_doe", "john@example.com");
    std::string capturedUsername;
    int capturedUserId = 0;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        if (data.user) {
            capturedUsername = data.user->getUsername();
            capturedUserId = data.user->getId();
        }
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS, user);
    dispatcher->dispatch(eventData);
    
    EXPECT_EQ(capturedUsername, "john_doe");
    EXPECT_EQ(capturedUserId, 42);
}

// Unit test: Handler can access metadata
TEST_F(AuthEventDispatcherTest, HandlerCanAccessMetadata) {
    std::map<std::string, std::string> capturedMetadata;
    
    dispatcher->registerHandler(AuthEvent::ACCOUNT_LOCKED, [&](const AuthEventData& data) {
        capturedMetadata = data.metadata;
    });
    
    AuthEventData eventData(AuthEvent::ACCOUNT_LOCKED);
    eventData.metadata["reason"] = "too_many_attempts";
    eventData.metadata["locked_until"] = "2024-12-17T10:30:00Z";
    eventData.metadata["attempt_count"] = "5";
    
    dispatcher->dispatch(eventData);
    
    EXPECT_EQ(capturedMetadata["reason"], "too_many_attempts");
    EXPECT_EQ(capturedMetadata["locked_until"], "2024-12-17T10:30:00Z");
    EXPECT_EQ(capturedMetadata["attempt_count"], "5");
}

// Unit test: Handler with null user identity
TEST_F(AuthEventDispatcherTest, HandlerWithNullUserIdentity) {
    bool handlerCalled = false;
    std::shared_ptr<UserIdentity> capturedUser;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_FAILURE, [&](const AuthEventData& data) {
        handlerCalled = true;
        capturedUser = data.user;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_FAILURE);
    eventData.user = nullptr;
    eventData.metadata["username"] = "unknown_user";
    
    dispatcher->dispatch(eventData);
    
    EXPECT_TRUE(handlerCalled);
    EXPECT_EQ(capturedUser, nullptr);
}

// Unit test: Handlers are called in registration order
TEST_F(AuthEventDispatcherTest, HandlersAreCalledInRegistrationOrder) {
    std::vector<int> callOrder;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callOrder.push_back(1);
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callOrder.push_back(2);
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callOrder.push_back(3);
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    ASSERT_EQ(callOrder.size(), 3);
    EXPECT_EQ(callOrder[0], 1);
    EXPECT_EQ(callOrder[1], 2);
    EXPECT_EQ(callOrder[2], 3);
}

// Unit test: Exception in first handler does not prevent second handler
TEST_F(AuthEventDispatcherTest, ExceptionInFirstHandlerDoesNotPreventSecondHandler) {
    bool secondHandlerCalled = false;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
        throw std::runtime_error("First handler exception");
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        secondHandlerCalled = true;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    EXPECT_TRUE(secondHandlerCalled);
}

// Unit test: Exception in middle handler does not prevent last handler
TEST_F(AuthEventDispatcherTest, ExceptionInMiddleHandlerDoesNotPreventLastHandler) {
    bool firstHandlerCalled = false;
    bool lastHandlerCalled = false;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        firstHandlerCalled = true;
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [](const AuthEventData& data) {
        throw std::runtime_error("Middle handler exception");
    });
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        lastHandlerCalled = true;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    dispatcher->dispatch(eventData);
    
    EXPECT_TRUE(firstHandlerCalled);
    EXPECT_TRUE(lastHandlerCalled);
}

// Unit test: Dispatcher can be reused for multiple dispatches
TEST_F(AuthEventDispatcherTest, DispatcherCanBeReusedForMultipleDispatches) {
    int callCount = 0;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        callCount++;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    
    dispatcher->dispatch(eventData);
    EXPECT_EQ(callCount, 1);
    
    dispatcher->dispatch(eventData);
    EXPECT_EQ(callCount, 2);
    
    dispatcher->dispatch(eventData);
    EXPECT_EQ(callCount, 3);
}

// Unit test: Constructor with null logger throws
TEST_F(AuthEventDispatcherTest, ConstructorWithNullLoggerThrows) {
    EXPECT_THROW(
        AuthEventDispatcher(nullptr),
        std::invalid_argument
    );
}

// Unit test: Event data timestamp is preserved
TEST_F(AuthEventDispatcherTest, EventDataTimestampIsPreserved) {
    Poco::DateTime capturedTimestamp;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        capturedTimestamp = data.timestamp;
    });
    
    AuthEventData eventData(AuthEvent::LOGIN_SUCCESS);
    Poco::DateTime originalTimestamp = eventData.timestamp;
    
    dispatcher->dispatch(eventData);
    
    // Timestamps should match (within reasonable precision)
    EXPECT_EQ(capturedTimestamp.year(), originalTimestamp.year());
    EXPECT_EQ(capturedTimestamp.month(), originalTimestamp.month());
    EXPECT_EQ(capturedTimestamp.day(), originalTimestamp.day());
    EXPECT_EQ(capturedTimestamp.hour(), originalTimestamp.hour());
    EXPECT_EQ(capturedTimestamp.minute(), originalTimestamp.minute());
}

// Unit test: Handler can modify local state
TEST_F(AuthEventDispatcherTest, HandlerCanModifyLocalState) {
    std::vector<std::string> loginLog;
    
    dispatcher->registerHandler(AuthEvent::LOGIN_SUCCESS, [&](const AuthEventData& data) {
        if (data.user) {
            loginLog.push_back(data.user->getUsername() + " from " + data.ipAddress);
        }
    });
    
    auto user1 = std::make_shared<UserIdentity>(1, "alice", "alice@example.com");
    AuthEventData event1(AuthEvent::LOGIN_SUCCESS, user1);
    event1.ipAddress = "192.168.1.1";
    
    auto user2 = std::make_shared<UserIdentity>(2, "bob", "bob@example.com");
    AuthEventData event2(AuthEvent::LOGIN_SUCCESS, user2);
    event2.ipAddress = "192.168.1.2";
    
    dispatcher->dispatch(event1);
    dispatcher->dispatch(event2);
    
    ASSERT_EQ(loginLog.size(), 2);
    EXPECT_EQ(loginLog[0], "alice from 192.168.1.1");
    EXPECT_EQ(loginLog[1], "bob from 192.168.1.2");
}
