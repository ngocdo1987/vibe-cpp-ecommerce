#include "Request.h"
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/URI.h>

namespace PocoWebFramework {

/**
 * Constructor
 */
Request::Request(Poco::Net::HTTPServerRequest& request)
    : _request(request) {
}

/**
 * Get the HTTP method
 */
std::string Request::getMethod() const {
    return _request.getMethod();
}

/**
 * Get the request URI
 */
std::string Request::getURI() const {
    return _request.getURI();
}

/**
 * Get the request path (URI without query string)
 */
std::string Request::getPath() const {
    Poco::URI uri(_request.getURI());
    return uri.getPath();
}

/**
 * Get a header value by name
 */
std::string Request::getHeader(const std::string& name, const std::string& defaultValue) const {
    if (_request.has(name)) {
        return _request.get(name);
    }
    return defaultValue;
}

/**
 * Check if a header exists
 */
bool Request::hasHeader(const std::string& name) const {
    return _request.has(name);
}

/**
 * Get all headers
 */
std::map<std::string, std::string> Request::getHeaders() const {
    std::map<std::string, std::string> headers;
    
    // Iterate through all headers in the request
    for (auto it = _request.begin(); it != _request.end(); ++it) {
        headers[it->first] = it->second;
    }
    
    return headers;
}

/**
 * Get the content type
 */
std::string Request::getContentType() const {
    return _request.getContentType();
}

/**
 * Get the content length
 */
size_t Request::getContentLength() const {
    return static_cast<size_t>(_request.getContentLength());
}

/**
 * Get the client IP address
 */
std::string Request::getClientAddress() const {
    return _request.clientAddress().toString();
}

/**
 * Get the HTTP version
 */
std::string Request::getVersion() const {
    return _request.getVersion();
}

/**
 * Get the host from the request
 */
std::string Request::getHost() const {
    return _request.getHost();
}

/**
 * Check if the request is secure (HTTPS)
 */
bool Request::isSecure() const {
    // Check if the request is using HTTPS
    // This can be determined by checking the URI scheme or server configuration
    Poco::URI uri(_request.getURI());
    return uri.getScheme() == "https";
}

/**
 * Get access to the underlying Poco request object
 */
Poco::Net::HTTPServerRequest& Request::getPocoRequest() {
    return _request;
}

/**
 * Get access to the underlying Poco request object (const version)
 */
const Poco::Net::HTTPServerRequest& Request::getPocoRequest() const {
    return _request;
}

/**
 * Set a custom attribute on the request
 */
void Request::setAttribute(const std::string& key, const std::any& value) {
    _attributes[key] = value;
}

/**
 * Get a custom attribute from the request
 */
std::any Request::getAttribute(const std::string& key) const {
    auto it = _attributes.find(key);
    if (it != _attributes.end()) {
        return it->second;
    }
    return std::any();
}

/**
 * Check if a custom attribute exists
 */
bool Request::hasAttribute(const std::string& key) const {
    return _attributes.find(key) != _attributes.end();
}

} // namespace PocoWebFramework
