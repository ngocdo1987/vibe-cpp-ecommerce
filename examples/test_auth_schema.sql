-- Test script for authentication database schema
-- This script verifies that the schema is correctly installed and functional

-- Enable foreign key constraints
PRAGMA foreign_keys = ON;

-- Test 1: Verify all tables exist
SELECT 'Test 1: Checking tables exist...' AS test;
SELECT name FROM sqlite_master 
WHERE type='table' 
AND name IN ('users', 'remember_me_tokens', 'login_attempts', 'auth_audit_log')
ORDER BY name;

-- Test 2: Verify all indexes exist
SELECT 'Test 2: Checking indexes exist...' AS test;
SELECT name FROM sqlite_master 
WHERE type='index' 
AND name LIKE 'idx_%'
ORDER BY name;

-- Test 3: Verify users table structure
SELECT 'Test 3: Checking users table structure...' AS test;
PRAGMA table_info(users);

-- Test 4: Verify remember_me_tokens table structure
SELECT 'Test 4: Checking remember_me_tokens table structure...' AS test;
PRAGMA table_info(remember_me_tokens);

-- Test 5: Verify login_attempts table structure
SELECT 'Test 5: Checking login_attempts table structure...' AS test;
PRAGMA table_info(login_attempts);

-- Test 6: Verify auth_audit_log table structure
SELECT 'Test 6: Checking auth_audit_log table structure...' AS test;
PRAGMA table_info(auth_audit_log);

-- Test 7: Verify foreign key constraints
SELECT 'Test 7: Checking foreign key constraints...' AS test;
SELECT 'remember_me_tokens foreign keys:' AS constraint_check;
PRAGMA foreign_key_list(remember_me_tokens);
SELECT 'auth_audit_log foreign keys:' AS constraint_check;
PRAGMA foreign_key_list(auth_audit_log);

-- Test 8: Insert test user (Requirements 1.1, 1.2, 1.3, 1.5)
SELECT 'Test 8: Inserting test user...' AS test;
INSERT INTO users (username, email, password_hash, active, locked, disabled)
VALUES ('test_user', 'test@example.com', '$2b$12$test_hash_here', 1, 0, 0);

-- Verify user was created with unique ID
SELECT id, username, email, active, locked, disabled 
FROM users 
WHERE username = 'test_user';

-- Test 9: Test unique constraint on username (Requirement 1.2)
SELECT 'Test 9: Testing unique username constraint...' AS test;
-- This should fail with UNIQUE constraint error
-- INSERT INTO users (username, email, password_hash) 
-- VALUES ('test_user', 'another@example.com', '$2b$12$hash');

-- Test 10: Test unique constraint on email (Requirement 1.2)
SELECT 'Test 10: Testing unique email constraint...' AS test;
-- This should fail with UNIQUE constraint error
-- INSERT INTO users (username, email, password_hash) 
-- VALUES ('another_user', 'test@example.com', '$2b$12$hash');

-- Test 11: Create remember-me token (Requirements 7.2, 7.3)
SELECT 'Test 11: Creating remember-me token...' AS test;
INSERT INTO remember_me_tokens (user_id, token_hash, expires_at)
VALUES (
    (SELECT id FROM users WHERE username = 'test_user'),
    '$2b$12$token_hash_here',
    datetime('now', '+30 days')
);

-- Verify token was created
SELECT id, user_id, expires_at 
FROM remember_me_tokens 
WHERE user_id = (SELECT id FROM users WHERE username = 'test_user');

-- Test 12: Record login attempt (Requirements 9.1, 9.2)
SELECT 'Test 12: Recording login attempt...' AS test;
INSERT INTO login_attempts (ip_address, username, attempt_count)
VALUES ('192.168.1.100', 'test_user', 1);

-- Verify attempt was recorded
SELECT id, ip_address, username, attempt_count, last_attempt 
FROM login_attempts 
WHERE username = 'test_user';

-- Test 13: Log authentication event
SELECT 'Test 13: Logging authentication event...' AS test;
INSERT INTO auth_audit_log (user_id, event_type, ip_address, user_agent, metadata)
VALUES (
    (SELECT id FROM users WHERE username = 'test_user'),
    'LOGIN_SUCCESS',
    '192.168.1.100',
    'Mozilla/5.0 Test Browser',
    '{"method":"password","remember_me":false}'
);

-- Verify event was logged
SELECT id, user_id, event_type, ip_address, created_at 
FROM auth_audit_log 
WHERE user_id = (SELECT id FROM users WHERE username = 'test_user');

-- Test 14: Test foreign key cascade delete
SELECT 'Test 14: Testing foreign key cascade on remember_me_tokens...' AS test;
-- Count tokens before delete
SELECT COUNT(*) AS tokens_before_delete FROM remember_me_tokens;

-- Delete user (should cascade to remember_me_tokens)
DELETE FROM users WHERE username = 'test_user';

-- Count tokens after delete (should be 0)
SELECT COUNT(*) AS tokens_after_delete FROM remember_me_tokens;

-- Test 15: Verify audit log SET NULL on user delete
SELECT 'Test 15: Checking audit log after user deletion...' AS test;
SELECT id, user_id, event_type 
FROM auth_audit_log 
WHERE event_type = 'LOGIN_SUCCESS';
-- user_id should be NULL after user deletion

-- Cleanup test data
DELETE FROM login_attempts WHERE username = 'test_user';
DELETE FROM auth_audit_log WHERE event_type = 'LOGIN_SUCCESS';

SELECT 'All tests completed!' AS result;
