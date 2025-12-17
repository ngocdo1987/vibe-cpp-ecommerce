#include <gtest/gtest.h>
#include <rapidcheck/gtest.h>
#include "XSSFilter.h"

using namespace PocoWebFramework;

// Test fixture for XSSFilter tests
class XSSFilterTest : public ::testing::Test {
protected:
    XSSFilter filter;
};

// Unit test: Basic HTML escaping
TEST_F(XSSFilterTest, BasicHtmlEscaping) {
    std::string input = "<script>alert('XSS')</script>";
    std::string expected = "&lt;script&gt;alert(&#39;XSS&#39;)&lt;/script&gt;";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape less than
TEST_F(XSSFilterTest, EscapeLessThan) {
    std::string input = "a < b";
    std::string expected = "a &lt; b";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape greater than
TEST_F(XSSFilterTest, EscapeGreaterThan) {
    std::string input = "a > b";
    std::string expected = "a &gt; b";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape ampersand
TEST_F(XSSFilterTest, EscapeAmpersand) {
    std::string input = "Tom & Jerry";
    std::string expected = "Tom &amp; Jerry";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape double quote
TEST_F(XSSFilterTest, EscapeDoubleQuote) {
    std::string input = "He said \"Hello\"";
    std::string expected = "He said &quot;Hello&quot;";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape single quote
TEST_F(XSSFilterTest, EscapeSingleQuote) {
    std::string input = "It's a test";
    std::string expected = "It&#39;s a test";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Escape all special characters
TEST_F(XSSFilterTest, EscapeAllSpecialCharacters) {
    std::string input = "<>&\"'";
    std::string expected = "&lt;&gt;&amp;&quot;&#39;";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: No escaping needed
TEST_F(XSSFilterTest, NoEscapingNeeded) {
    std::string input = "Hello World 123";
    std::string expected = "Hello World 123";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Empty string
TEST_F(XSSFilterTest, EmptyString) {
    std::string input = "";
    std::string expected = "";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}

// Unit test: Complex XSS attempt
TEST_F(XSSFilterTest, ComplexXSSAttempt) {
    std::string input = "<img src='x' onerror='alert(\"XSS\")'/>";
    std::string expected = "&lt;img src=&#39;x&#39; onerror=&#39;alert(&quot;XSS&quot;)&#39;/&gt;";
    
    std::string result = filter.sanitize(input);
    EXPECT_EQ(result, expected);
}
