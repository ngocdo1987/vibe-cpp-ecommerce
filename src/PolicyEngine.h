#ifndef POLICYENGINE_H
#define POLICYENGINE_H

#include "AuthorizationContext.h"
#include "Logger.h"
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

/**
 * PolicyEvaluator function type
 * 
 * A policy evaluator is a function that takes an AuthorizationContext
 * and returns a boolean indicating whether the policy allows access.
 * 
 * @param context The authorization context containing user, permission, and resource info
 * @return true if the policy allows access, false otherwise
 */
using PolicyEvaluator = std::function<bool(const AuthorizationContext&)>;

/**
 * PolicyEngine class
 * 
 * Manages custom authorization policies and evaluates them against authorization contexts.
 * Policies are named functions that can implement business-specific authorization logic
 * beyond simple permission checking.
 * 
 * The PolicyEngine supports:
 * - Policy registration with unique names
 * - Individual policy evaluation
 * - Multiple policy evaluation with AND logic (all must pass)
 * - Multiple policy evaluation with OR logic (any must pass)
 * - Exception handling during policy evaluation
 * 
 * Example usage:
 * 
 *   PolicyEngine engine;
 *   
 *   // Register a business hours policy
 *   engine.registerPolicy("business_hours", [](const AuthorizationContext& ctx) {
 *       auto now = Poco::DateTime();
 *       int hour = now.hour();
 *       return hour >= 9 && hour < 17;  // 9 AM to 5 PM
 *   });
 *   
 *   // Evaluate the policy
 *   bool allowed = engine.evaluatePolicy("business_hours", context);
 * 
 * Requirements: 5.1, 5.2, 5.5, 5.6, 12.1, 12.2, 12.4
 */
class PolicyEngine {
public:
    /**
     * Constructor
     * 
     * @param logger Optional logger for policy evaluation errors (default: nullptr)
     */
    explicit PolicyEngine(std::shared_ptr<PocoWebFramework::Logger> logger = nullptr);
    
    /**
     * Register a policy with a unique name.
     * 
     * If a policy with the same name already exists, it will be replaced.
     * 
     * @param name Unique name for the policy
     * @param evaluator Function that evaluates the policy
     * 
     * Requirements: 5.1, 12.1
     */
    void registerPolicy(const std::string& name, PolicyEvaluator evaluator);
    
    /**
     * Evaluate a specific policy by name.
     * 
     * If the policy throws an exception, it will be caught, logged, and
     * the method will return false (deny access).
     * 
     * @param name Name of the policy to evaluate
     * @param context Authorization context to pass to the policy
     * @return true if the policy allows access, false if it denies or throws an exception
     * @throws std::runtime_error if the policy does not exist
     * 
     * Requirements: 5.2, 5.6, 12.2
     */
    bool evaluatePolicy(const std::string& name, const AuthorizationContext& context);
    
    /**
     * Evaluate multiple policies with AND logic.
     * 
     * All policies must return true for this method to return true.
     * If any policy returns false or throws an exception, this method returns false.
     * 
     * @param policyNames Names of policies to evaluate
     * @param context Authorization context to pass to each policy
     * @return true if all policies allow access, false otherwise
     * 
     * Requirements: 5.5, 12.4
     */
    bool evaluateAll(const std::vector<std::string>& policyNames, 
                     const AuthorizationContext& context);
    
    /**
     * Evaluate multiple policies with OR logic.
     * 
     * At least one policy must return true for this method to return true.
     * If all policies return false or throw exceptions, this method returns false.
     * 
     * @param policyNames Names of policies to evaluate
     * @param context Authorization context to pass to each policy
     * @return true if any policy allows access, false if all deny
     * 
     * Requirements: 12.4
     */
    bool evaluateAny(const std::vector<std::string>& policyNames, 
                     const AuthorizationContext& context);
    
    /**
     * Check if a policy with the given name exists.
     * 
     * @param name Name of the policy to check
     * @return true if the policy exists, false otherwise
     */
    bool hasPolicy(const std::string& name) const;
    
    /**
     * Remove a policy by name.
     * 
     * If the policy does not exist, this method does nothing.
     * 
     * @param name Name of the policy to remove
     */
    void removePolicy(const std::string& name);
    
private:
    /**
     * Map of policy names to their evaluator functions.
     */
    std::map<std::string, PolicyEvaluator> _policies;
    
    /**
     * Logger for policy evaluation errors.
     */
    std::shared_ptr<PocoWebFramework::Logger> _logger;
};

#endif // POLICYENGINE_H
