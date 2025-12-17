#ifndef AUTHORIZATIONDECISION_H
#define AUTHORIZATIONDECISION_H

#include <string>
#include <vector>

/**
 * AuthorizationDecision structure
 * 
 * Represents the result of an authorization check.
 * Contains information about whether access was granted or denied,
 * the reason for the decision, which permissions matched, and
 * which policy (if any) made the decision.
 * 
 * This structure is returned by the AuthorizationEngine and can be
 * used to provide detailed feedback about authorization decisions.
 */
struct AuthorizationDecision {
    /**
     * Whether access was granted.
     * true = access allowed, false = access denied
     */
    bool granted;
    
    /**
     * Human-readable reason for the decision.
     * Examples: "Authorized", "Insufficient permissions", "User is resource owner"
     */
    std::string reason;
    
    /**
     * List of permissions that matched and contributed to the decision.
     * For granted decisions, these are the permissions that allowed access.
     * For denied decisions, this may be empty or contain required permissions.
     */
    std::vector<std::string> matchedPermissions;
    
    /**
     * Name of the policy that made the decision (if applicable).
     * Empty string if the decision was made through standard permission checking.
     */
    std::string policyName;
    
    /**
     * Factory method to create an "allow" decision.
     * 
     * @param reason Optional reason for allowing access (default: "Authorized")
     * @return AuthorizationDecision with granted=true
     */
    static AuthorizationDecision allow(const std::string& reason = "Authorized") {
        AuthorizationDecision decision;
        decision.granted = true;
        decision.reason = reason;
        return decision;
    }
    
    /**
     * Factory method to create a "deny" decision.
     * 
     * @param reason Optional reason for denying access (default: "Insufficient permissions")
     * @return AuthorizationDecision with granted=false
     */
    static AuthorizationDecision deny(const std::string& reason = "Insufficient permissions") {
        AuthorizationDecision decision;
        decision.granted = false;
        decision.reason = reason;
        return decision;
    }
};

#endif // AUTHORIZATIONDECISION_H
