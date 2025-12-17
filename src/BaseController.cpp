#include "BaseController.h"
#include <Poco/JSON/Object.h>
#include <stdexcept>

namespace PocoWebFramework {

/**
 * Constructor
 */
BaseController::BaseController(std::shared_ptr<Request> request,
                              std::shared_ptr<Response> response,
                              std::shared_ptr<ServiceContainer> container)
    : _request(request)
    , _response(response)
    , _container(container)
    , _inputHandler(nullptr) {
}

/**
 * Get input value from either GET or POST data
 * Checks POST data first, then falls back to GET data
 */
std::string BaseController::input(const std::string& key, const std::string& defaultValue) {
    InputHandler& handler = getInputHandler();
    
    // Check POST data first
    std::string postValue = handler.post(key, "");
    if (!postValue.empty()) {
        return postValue;
    }
    
    // Fall back to GET data
    std::string getValue = handler.get(key, "");
    if (!getValue.empty()) {
        return getValue;
    }
    
    return defaultValue;
}

/**
 * Get value from GET parameters (query string)
 */
std::string BaseController::get(const std::string& key, const std::string& defaultValue) {
    InputHandler& handler = getInputHandler();
    return handler.get(key, defaultValue);
}

/**
 * Get value from POST data
 */
std::string BaseController::post(const std::string& key, const std::string& defaultValue) {
    InputHandler& handler = getInputHandler();
    return handler.post(key, defaultValue);
}

/**
 * Access the session manager
 */
SessionManager& BaseController::session() {
    if (!_container->has("SessionManager")) {
        throw std::runtime_error("SessionManager service is not registered in the service container");
    }
    
    return *_container->resolve<SessionManager>("SessionManager");
}

/**
 * Render a view template with data
 */
void BaseController::render(const std::string& viewName, const ViewData& data) {
    if (!_container->has("ViewEngine")) {
        throw std::runtime_error("ViewEngine service is not registered in the service container");
    }
    
    // Resolve ViewEngine from service container
    auto viewEngine = _container->resolve<ViewEngine>("ViewEngine");
    
    // Render the template
    std::string html = viewEngine->render(viewName, data);
    
    // Send the HTML response
    _response->sendHtml(html);
}

/**
 * Send a JSON response
 */
void BaseController::json(const Poco::JSON::Object& data) {
    _response->sendJson(data);
}

/**
 * Send a redirect response
 */
void BaseController::redirect(const std::string& url, int statusCode) {
    _response->redirect(url, statusCode);
}

/**
 * Get the InputHandler instance
 * Lazy-loads the InputHandler on first access
 */
InputHandler& BaseController::getInputHandler() {
    if (!_inputHandler) {
        // Lazy-load InputHandler
        _inputHandler = std::make_shared<InputHandler>(_request->getPocoRequest());
    }
    return *_inputHandler;
}

} // namespace PocoWebFramework
