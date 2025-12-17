#include "src/XSSFilter.h"
#include <iostream>
#include <cassert>

using namespace PocoWebFramework;

void testBasicEscaping() {
    XSSFilter filter;
    
    // Test 1: Less than
    assert(filter.sanitize("<") == "&lt;");
    std::cout << "✓ Test 1 passed: Less than escaped" << std::endl;
    
    // Test 2: Greater than
    assert(filter.sanitize(">") == "&gt;");
    std::cout << "✓ Test 2 passed: Greater than escaped" << std::endl;
    
    // Test 3: Ampersand
    assert(filter.sanitize("&") == "&amp;");
    std::cout << "✓ Test 3 passed: Ampersand escaped" << std::endl;
    
    // Test 4: Double quote
    assert(filter.sanitize("\"") == "&quot;");
    std::cout << "✓ Test 4 passed: Double quote escaped" << std::endl;
    
    // Test 5: Single quote
    assert(filter.sanitize("'") == "&#39;");
    std::cout << "✓ Test 5 passed: Single quote escaped" << std::endl;
    
    // Test 6: All special characters
    assert(filter.sanitize("<>&\"'") == "&lt;&gt;&amp;&quot;&#39;");
    std::cout << "✓ Test 6 passed: All special characters escaped" << std::endl;
    
    // Test 7: Script tag
    assert(filter.sanitize("<script>alert('XSS')</script>") == 
           "&lt;script&gt;alert(&#39;XSS&#39;)&lt;/script&gt;");
    std::cout << "✓ Test 7 passed: Script tag escaped" << std::endl;
    
    // Test 8: Normal text (no escaping needed)
    assert(filter.sanitize("Hello World") == "Hello World");
    std::cout << "✓ Test 8 passed: Normal text unchanged" << std::endl;
    
    // Test 9: Empty string
    assert(filter.sanitize("") == "");
    std::cout << "✓ Test 9 passed: Empty string handled" << std::endl;
    
    // Test 10: Mixed content
    assert(filter.sanitize("Tom & Jerry said \"Hello\" to <everyone>") == 
           "Tom &amp; Jerry said &quot;Hello&quot; to &lt;everyone&gt;");
    std::cout << "✓ Test 10 passed: Mixed content escaped" << std::endl;
}

int main() {
    std::cout << "Testing XSSFilter implementation..." << std::endl;
    std::cout << "=====================================" << std::endl;
    
    try {
        testBasicEscaping();
        std::cout << "=====================================" << std::endl;
        std::cout << "All tests passed! ✓" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed with exception: " << e.what() << std::endl;
        return 1;
    }
}
