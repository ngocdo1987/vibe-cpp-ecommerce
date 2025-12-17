#ifndef POCO_WEB_FRAMEWORK_REQUEST_H
#define POCO_WEB_FRAMEWORK_REQUEST_H

#include <string>
#include <map>
#include <memory>
#include <any>

namespace Poco {
    namespace Net {
        class HTTPServerRequest;
    }
}

namespace PocoWebFramework {

/**
 * Request wrapper class
 * 
 * Wraps Poco::Net::HTTPServerRequest to provide convenient access to request data.
 * This class provides a simplified interface for accessing HTTP request information
 * including method, URI, headers, and body content.
 */
class Request {
public:
    /**
     * Constructor
     * @param request Reference to the underlying Poco HTTPServerRequest
     */
    explicit Request(Poco::Net::HTTPServerRequest& request);
    
    /**
     * Get the HTTP method (GET, POST, PUT, DELETE, etc.)
     * @return HTTP method as string
     */
    std::string getMethod() const;
    
    /**
     * Get the request URI
     * @return Request URI as string
     */
    std::string getURI() const;
    
    /**
     * Get the request path (URI without query string)
     * @return Request path as string
     */
    std::string getPath() const;
    
    /**
     * Get a header value by name
     * @param name Header name
     * @param defaultValue Default value if header not found
     * @return Header value or default value
     */
    std::string getHeader(const std::string& name, const std::string& defaultValue = "") const;
    
    /**
     * Check if a header exists
     * @param name Header name
     * @return true if header exists, false otherwise
     */
    bool hasHeader(const std::string& name) const;
    
    /**
     * Get all headers
     * @return Map of header names to values
     */
    std::map<std::string, std::string> getHeaders() const;
    
    /**
     * Get the content type
     * @return Content type string
     */
    std::string getContentType() const;
    
    /**
     * Get the content length
     * @return Content length in bytes
     */
    size_t getContentLength() const;
    
    /**
     * Get the client IP address
     * @return Client IP address as string
     */
    std::string getClientAddress() const;
    
    /**
     * Get the HTTP version
     * @return HTTP version string (e.g., "HTTP/1.1")
     */
    std::string getVersion() const;
    
    /**
     * Get the host from the request
     * @return Host string
     */
    std::string getHost() const;
    
    /**
     * Check if the request is secure (HTTPS)
     * @return true if secure, false otherwise
     */
    bool isSecure() const;
    
    /**
     * Get access to the underlying Poco request object
     * @return Reference to Poco::Net::HTTPServerRequest
     */
    Poco::Net::HTTPServerRequest& getPocoRequest();
    
    /**
     * Get access to the underlying Poco request object (const version)
     * @return Const reference to Poco::Net::HTTPServerRequest
     */
    const Poco::Net::HTTPServerRequest& getPocoRequest() const;
    
    /**
     * Set a custom attribute on the request
     * Used by middleware to attach data (e.g., authenticated user)
     * @param key Attribute key
     * @param value Attribute value (any type)
     */
    void setAttribute(const std::string& key, const std::any& value);
    
    /**
     * Get a custom attribute from the request
     * @param key Attribute key
     * @return Attribute value wrapped in std::any, or empty std::any if not found
     */
    std::any getAttribute(const std::string& key) const;
    
    /**
     * Check if a custom attribute exists
     * @param key Attribute key
     * @return true if attribute exists, false otherwise
     */
    bool hasAttribute(const std::string& key) const;

private:
    Poco::Net::HTTPServerRequest& _request;
    std::map<std::string, std::any> _attributes;
};

} // namespace PocoWebFramework

#endif // POCO_WEB_FRAMEWORK_REQUEST_H
