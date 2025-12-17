#include "PolicyEngine.h"
#include <stdexcept>

PolicyEngine::PolicyEngine(std::shared_ptr<PocoWebFramework::Logger> logger)
    : _logger(logger) {
}

void PolicyEngine::registerPolicy(const std::string& name, PolicyEvaluator evaluator) {
    _policies[name] = evaluator;
}

bool PolicyEngine::evaluatePolicy(const std::string& name, const AuthorizationContext& context) {
    // Check if policy exists
    auto it = _policies.find(name);
    if (it == _policies.end()) {
        throw std::runtime_error("Policy not found: " + name);
    }
    
    // Evaluate policy with exception handling
    try {
        return it->second(context);
    } catch (const std::exception& e) {
        // Log the error if logger is available
        if (_logger) {
            _logger->error("Policy evaluation failed for '" + name + "': " + e.what());
        }
        
        // Deny access on exception (fail-safe)
        return false;
    } catch (...) {
        // Log unknown exception if logger is available
        if (_logger) {
            _logger->error("Policy evaluation failed for '" + name + "': Unknown exception");
        }
        
        // Deny access on exception (fail-safe)
        return false;
    }
}

bool PolicyEngine::evaluateAll(const std::vector<std::string>& policyNames, 
                                const AuthorizationContext& context) {
    // Empty list means no policies to check - return true
    if (policyNames.empty()) {
        return true;
    }
    
    // All policies must return true (AND logic)
    for (const auto& policyName : policyNames) {
        if (!evaluatePolicy(policyName, context)) {
            return false;
        }
    }
    
    return true;
}

bool PolicyEngine::evaluateAny(const std::vector<std::string>& policyNames, 
                                const AuthorizationContext& context) {
    // Empty list means no policies to check - return false
    if (policyNames.empty()) {
        return false;
    }
    
    // At least one policy must return true (OR logic)
    for (const auto& policyName : policyNames) {
        try {
            if (evaluatePolicy(policyName, context)) {
                return true;
            }
        } catch (const std::exception&) {
            // Continue to next policy if this one doesn't exist
            continue;
        }
    }
    
    return false;
}

bool PolicyEngine::hasPolicy(const std::string& name) const {
    return _policies.find(name) != _policies.end();
}

void PolicyEngine::removePolicy(const std::string& name) {
    _policies.erase(name);
}
