#include "src/Product.h"
#include <iostream>
#include <Poco/Decimal.h>

int main() {
    std::cout << "Testing Product validation edge cases..." << std::endl;
    
    try {
        // Test 1: Zero price rejection
        std::cout << "Test 1: Zero price rejection" << std::endl;
        Product product1("Test Product", Poco::Decimal(0));
        std::cout << "ERROR: Zero price should have been rejected!" << std::endl;
        return 1;
    } catch (const std::invalid_argument& e) {
        std::cout << "✓ Zero price correctly rejected: " << e.what() << std::endl;
    }
    
    try {
        // Test 2: Negative price rejection
        std::cout << "Test 2: Negative price rejection" << std::endl;
        Product product2("Test Product", Poco::Decimal(-10.50));
        std::cout << "ERROR: Negative price should have been rejected!" << std::endl;
        return 1;
    } catch (const std::invalid_argument& e) {
        std::cout << "✓ Negative price correctly rejected: " << e.what() << std::endl;
    }
    
    try {
        // Test 3: Empty name rejection
        std::cout << "Test 3: Empty name rejection" << std::endl;
        Product product3("", Poco::Decimal(10.00));
        std::cout << "ERROR: Empty name should have been rejected!" << std::endl;
        return 1;
    } catch (const std::invalid_argument& e) {
        std::cout << "✓ Empty name correctly rejected: " << e.what() << std::endl;
    }
    
    // Test 4: Negative stock quantity rejection
    std::cout << "Test 4: Negative stock quantity rejection" << std::endl;
    Product product4("Valid Product", Poco::Decimal(10.00));
    try {
        product4.setStockQuantity(-1);
        std::cout << "ERROR: Negative stock quantity should have been rejected!" << std::endl;
        return 1;
    } catch (const std::invalid_argument& e) {
        std::cout << "✓ Negative stock quantity correctly rejected: " << e.what() << std::endl;
    }
    
    // Test 5: Validation method with missing fields
    std::cout << "Test 5: Validation method with missing fields" << std::endl;
    Product product5; // Default constructor - missing required fields
    auto errors = product5.validate();
    if (errors.empty()) {
        std::cout << "ERROR: Validation should have found errors!" << std::endl;
        return 1;
    }
    std::cout << "✓ Validation correctly found " << errors.size() << " errors:" << std::endl;
    for (const auto& error : errors) {
        std::cout << "  - " << error << std::endl;
    }
    
    std::cout << "All validation edge case tests passed!" << std::endl;
    return 0;
}