#ifndef BASECONTROLLER_H
#define BASECONTROLLER_H

#include "Request.h"
#include "Response.h"
#include "ServiceContainer.h"
#include "SessionManager.h"
#include "InputHandler.h"
#include "ViewEngine.h"
#include <string>
#include <memory>
#include <map>

namespace Poco {
    namespace JSON {
        class Object;
    }
}

namespace PocoWebFramework {

/**
 * BaseController - Base class for all application controllers
 * 
 * Provides access to request data, session management, view rendering,
 * JSON responses, and redirects. All application controllers should
 * extend this class.
 * 
 * Requirements: 3.1, 3.2, 3.3, 3.4
 */
class BaseController {
public:
    /**
     * Constructor
     * @param request Shared pointer to Request wrapper
     * @param response Shared pointer to Response wrapper
     * @param container Shared pointer to ServiceContainer for dependency resolution
     */
    BaseController(std::shared_ptr<Request> request,
                  std::shared_ptr<Response> response,
                  std::shared_ptr<ServiceContainer> container);
    
    /**
     * Virtual destructor for proper cleanup of derived classes
     */
    virtual ~BaseController() = default;
    
    /**
     * Get input value from either GET or POST data
     * Checks POST data first, then falls back to GET data
     * 
     * @param key Input parameter name
     * @param defaultValue Default value if key not found
     * @return Input value or default value
     */
    std::string input(const std::string& key, const std::string& defaultValue = "");
    
    /**
     * Get value from GET parameters (query string)
     * 
     * @param key Parameter name
     * @param defaultValue Default value if key not found
     * @return GET parameter value or default value
     */
    std::string get(const std::string& key, const std::string& defaultValue = "");
    
    /**
     * Get value from POST data
     * 
     * @param key Parameter name
     * @param defaultValue Default value if key not found
     * @return POST parameter value or default value
     */
    std::string post(const std::string& key, const std::string& defaultValue = "");
    
    /**
     * Access the session manager
     * 
     * @return Reference to SessionManager instance
     * @throws std::runtime_error if SessionManager service is not registered
     */
    SessionManager& session();
    
    /**
     * Render a view template with data
     * Resolves ViewEngine from service container and renders the template
     * 
     * @param viewName Name of the view template to render
     * @param data Map of variable names to values for template injection
     */
    void render(const std::string& viewName, const ViewData& data = ViewData());
    
    /**
     * Send a JSON response
     * 
     * @param data Poco JSON object to send as response
     */
    void json(const Poco::JSON::Object& data);
    
    /**
     * Send a redirect response
     * 
     * @param url URL to redirect to
     * @param statusCode HTTP status code (default 302 for temporary redirect)
     */
    void redirect(const std::string& url, int statusCode = 302);
    
protected:
    /**
     * Get the InputHandler instance
     * Lazy-loads the InputHandler on first access
     * 
     * @return Reference to InputHandler
     */
    InputHandler& getInputHandler();
    
    std::shared_ptr<Request> _request;
    std::shared_ptr<Response> _response;
    std::shared_ptr<ServiceContainer> _container;
    
private:
    std::shared_ptr<InputHandler> _inputHandler;
};

} // namespace PocoWebFramework

#endif // BASECONTROLLER_H
