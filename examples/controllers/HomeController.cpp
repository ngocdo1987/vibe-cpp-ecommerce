#ifndef HOMECONTROLLER_H
#define HOMECONTROLLER_H

#include "../../src/BaseController.h"
#include <memory>

/**
 * HomeController - Example controller demonstrating framework features
 * 
 * Shows how to:
 * - Render views with data
 * - Access request parameters
 * - Use sessions
 * - Return JSON responses
 */
class HomeController : public PocoWebFramework::BaseController {
public:
    using BaseController::BaseController;
    
    /**
     * Index action - displays the home page
     */
    void index(const std::map<std::string, std::string>& params);
    
    /**
     * About action - displays the about page
     */
    void about(const std::map<std::string, std::string>& params);
    
    /**
     * Contact action - displays contact form
     */
    void contact(const std::map<std::string, std::string>& params);
    
    /**
     * Submit contact form
     */
    void submitContact(const std::map<std::string, std::string>& params);
    
    /**
     * API endpoint - returns JSON data
     */
    void apiInfo(const std::map<std::string, std::string>& params);
    
    /**
     * 404 Not Found handler
     */
    void notFound(const std::map<std::string, std::string>& params);
};

#endif // HOMECONTROLLER_H
