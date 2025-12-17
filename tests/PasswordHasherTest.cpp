#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "PasswordHasher.h"

using namespace PocoWebFramework;

// Test fixture for PasswordHasher tests
class PasswordHasherTest : public ::testing::Test {
protected:
    PasswordHasher hasher;
};

// Unit test: Hash creates non-empty hash
TEST_F(PasswordHasherTest, HashCreatesNonEmptyHash) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    EXPECT_FALSE(hash.empty());
}

// Unit test: Hash does not equal plaintext password
TEST_F(PasswordHasherTest, HashDoesNotEqualPlaintextPassword) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    EXPECT_NE(hash, password);
}

// Unit test: Verify succeeds with correct password
TEST_F(PasswordHasherTest, VerifySucceedsWithCorrectPassword) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    bool isValid = hasher.verify(password, hash);
    
    EXPECT_TRUE(isValid);
}

// Unit test: Verify fails with incorrect password
TEST_F(PasswordHasherTest, VerifyFailsWithIncorrectPassword) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    bool isValid = hasher.verify("wrongpassword", hash);
    
    EXPECT_FALSE(isValid);
}

// Unit test: Hash format includes algorithm identifier
TEST_F(PasswordHasherTest, HashFormatIncludesAlgorithmIdentifier) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    // Hash should start with $bcrypt$ or $argon2$
    EXPECT_TRUE(hash.find("$bcrypt$") == 0 || hash.find("$argon2$") == 0);
}

// Unit test: Hash format includes cost factor
TEST_F(PasswordHasherTest, HashFormatIncludesCostFactor) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    // Hash should contain cost factor (default 12)
    EXPECT_NE(hash.find("$12$"), std::string::npos);
}

// Unit test: Same password produces different hashes (unique salt)
TEST_F(PasswordHasherTest, SamePasswordProducesDifferentHashes) {
    std::string password = "testpassword123";
    std::string hash1 = hasher.hash(password);
    std::string hash2 = hasher.hash(password);
    
    EXPECT_NE(hash1, hash2);
}

// Unit test: Both hashes verify correctly despite being different
TEST_F(PasswordHasherTest, BothHashesVerifyCorrectly) {
    std::string password = "testpassword123";
    std::string hash1 = hasher.hash(password);
    std::string hash2 = hasher.hash(password);
    
    EXPECT_TRUE(hasher.verify(password, hash1));
    EXPECT_TRUE(hasher.verify(password, hash2));
}

// Unit test: NeedsRehash returns false for current algorithm and cost
TEST_F(PasswordHasherTest, NeedsRehashReturnsFalseForCurrentSettings) {
    std::string password = "testpassword123";
    std::string hash = hasher.hash(password);
    
    bool needsRehash = hasher.needsRehash(hash);
    
    EXPECT_FALSE(needsRehash);
}

// Unit test: NeedsRehash returns true for different cost factor
TEST_F(PasswordHasherTest, NeedsRehashReturnsTrueForDifferentCost) {
    PasswordHasher hasher10(PasswordHasher::Algorithm::BCRYPT, 10);
    std::string password = "testpassword123";
    std::string hash = hasher10.hash(password);
    
    // Check with hasher that has cost 12
    bool needsRehash = hasher.needsRehash(hash);
    
    EXPECT_TRUE(needsRehash);
}

// Unit test: NeedsRehash returns true for invalid hash format
TEST_F(PasswordHasherTest, NeedsRehashReturnsTrueForInvalidHash) {
    bool needsRehash = hasher.needsRehash("invalid_hash_format");
    
    EXPECT_TRUE(needsRehash);
}

// Unit test: Verify returns false for invalid hash format
TEST_F(PasswordHasherTest, VerifyReturnsFalseForInvalidHash) {
    bool isValid = hasher.verify("password", "invalid_hash_format");
    
    EXPECT_FALSE(isValid);
}

// Unit test: Empty password can be hashed
TEST_F(PasswordHasherTest, EmptyPasswordCanBeHashed) {
    std::string password = "";
    std::string hash = hasher.hash(password);
    
    EXPECT_FALSE(hash.empty());
    EXPECT_TRUE(hasher.verify(password, hash));
}

// Unit test: Long password can be hashed
TEST_F(PasswordHasherTest, LongPasswordCanBeHashed) {
    std::string password(1000, 'a');  // 1000 character password
    std::string hash = hasher.hash(password);
    
    EXPECT_FALSE(hash.empty());
    EXPECT_TRUE(hasher.verify(password, hash));
}

// Unit test: Special characters in password
TEST_F(PasswordHasherTest, SpecialCharactersInPassword) {
    std::string password = "p@ssw0rd!#$%^&*()_+-=[]{}|;':\",./<>?";
    std::string hash = hasher.hash(password);
    
    EXPECT_TRUE(hasher.verify(password, hash));
    EXPECT_FALSE(hasher.verify("different", hash));
}

// Unit test: Unicode characters in password
TEST_F(PasswordHasherTest, UnicodeCharactersInPassword) {
    std::string password = "пароль密码🔒";
    std::string hash = hasher.hash(password);
    
    EXPECT_TRUE(hasher.verify(password, hash));
}

// Unit test: Argon2 algorithm can be used
TEST_F(PasswordHasherTest, Argon2AlgorithmCanBeUsed) {
    PasswordHasher argon2Hasher(PasswordHasher::Algorithm::ARGON2, 12);
    std::string password = "testpassword123";
    std::string hash = argon2Hasher.hash(password);
    
    EXPECT_TRUE(hash.find("$argon2$") == 0);
    EXPECT_TRUE(argon2Hasher.verify(password, hash));
}

// Unit test: Different algorithms produce different hashes
TEST_F(PasswordHasherTest, DifferentAlgorithmsProduceDifferentHashes) {
    PasswordHasher bcryptHasher(PasswordHasher::Algorithm::BCRYPT, 12);
    PasswordHasher argon2Hasher(PasswordHasher::Algorithm::ARGON2, 12);
    
    std::string password = "testpassword123";
    std::string bcryptHash = bcryptHasher.hash(password);
    std::string argon2Hash = argon2Hasher.hash(password);
    
    EXPECT_NE(bcryptHash, argon2Hash);
}

// Unit test: Cross-algorithm verification fails
TEST_F(PasswordHasherTest, CrossAlgorithmVerificationFails) {
    PasswordHasher bcryptHasher(PasswordHasher::Algorithm::BCRYPT, 12);
    PasswordHasher argon2Hasher(PasswordHasher::Algorithm::ARGON2, 12);
    
    std::string password = "testpassword123";
    std::string bcryptHash = bcryptHasher.hash(password);
    
    // Argon2 hasher should not verify bcrypt hash
    EXPECT_FALSE(argon2Hasher.verify(password, bcryptHash));
}

// Unit test: Bcrypt algorithm is used when configured
// Requirements: 2.1
TEST_F(PasswordHasherTest, BcryptAlgorithmUsedWhenConfigured) {
    PasswordHasher bcryptHasher(PasswordHasher::Algorithm::BCRYPT, 12);
    std::string password = "testpassword123";
    std::string hash = bcryptHasher.hash(password);
    
    // Hash should start with $bcrypt$ when bcrypt algorithm is configured
    EXPECT_EQ(hash.substr(0, 8), "$bcrypt$");
    
    // Verify the password works with the bcrypt hash
    EXPECT_TRUE(bcryptHasher.verify(password, hash));
    
    // Verify the hash contains the correct cost factor
    EXPECT_NE(hash.find("$12$"), std::string::npos);
}
