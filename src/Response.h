#ifndef POCO_WEB_FRAMEWORK_RESPONSE_H
#define POCO_WEB_FRAMEWORK_RESPONSE_H

#include <string>
#include <map>
#include <ostream>

namespace Poco {
    namespace Net {
        class HTTPServerResponse;
    }
    namespace JSON {
        class Object;
    }
}

namespace PocoWebFramework {

/**
 * Response wrapper class
 * 
 * Wraps Poco::Net::HTTPServerResponse to provide convenient methods for sending responses.
 * This class provides a simplified interface for setting status codes, headers, cookies,
 * and sending various types of response content.
 */
class Response {
public:
    /**
     * Constructor
     * @param response Reference to the underlying Poco HTTPServerResponse
     */
    explicit Response(Poco::Net::HTTPServerResponse& response);
    
    /**
     * Set the HTTP status code
     * @param status HTTP status code (e.g., 200, 404, 500)
     * @return Reference to this Response for method chaining
     */
    Response& setStatus(int status);
    
    /**
     * Set the status code with reason phrase
     * @param status HTTP status code
     * @param reason Reason phrase (e.g., "OK", "Not Found")
     * @return Reference to this Response for method chaining
     */
    Response& setStatus(int status, const std::string& reason);
    
    /**
     * Get the current status code
     * @return HTTP status code
     */
    int getStatus() const;
    
    /**
     * Set a response header
     * @param name Header name
     * @param value Header value
     * @return Reference to this Response for method chaining
     */
    Response& setHeader(const std::string& name, const std::string& value);
    
    /**
     * Set the content type
     * @param contentType Content type string (e.g., "text/html", "application/json")
     * @return Reference to this Response for method chaining
     */
    Response& setContentType(const std::string& contentType);
    
    /**
     * Set a cookie
     * @param name Cookie name
     * @param value Cookie value
     * @param maxAge Maximum age in seconds (0 = session cookie, -1 = delete cookie)
     * @param path Cookie path
     * @param domain Cookie domain
     * @param secure Secure flag (HTTPS only)
     * @param httpOnly HttpOnly flag (not accessible via JavaScript)
     * @return Reference to this Response for method chaining
     */
    Response& setCookie(const std::string& name, const std::string& value,
                       int maxAge = 0, const std::string& path = "/",
                       const std::string& domain = "", bool secure = false,
                       bool httpOnly = true);
    
    /**
     * Delete a cookie
     * @param name Cookie name
     * @param path Cookie path
     * @param domain Cookie domain
     * @return Reference to this Response for method chaining
     */
    Response& deleteCookie(const std::string& name, const std::string& path = "/",
                          const std::string& domain = "");
    
    /**
     * Send a text response
     * @param content Text content to send
     * @param contentType Content type (defaults to "text/plain")
     */
    void send(const std::string& content, const std::string& contentType = "text/plain");
    
    /**
     * Send an HTML response
     * @param html HTML content to send
     */
    void sendHtml(const std::string& html);
    
    /**
     * Send a JSON response
     * @param json JSON string to send
     */
    void sendJson(const std::string& json);
    
    /**
     * Send a JSON response from a Poco JSON object
     * @param jsonObject Poco JSON object
     */
    void sendJson(const Poco::JSON::Object& jsonObject);
    
    /**
     * Send a redirect response
     * @param url URL to redirect to
     * @param statusCode HTTP status code (default 302 for temporary redirect)
     */
    void redirect(const std::string& url, int statusCode = 302);
    
    /**
     * Send a file as response
     * @param filePath Path to the file to send
     * @param contentType Content type (auto-detected if empty)
     */
    void sendFile(const std::string& filePath, const std::string& contentType = "");
    
    /**
     * Get the output stream for writing response body
     * @return Reference to output stream
     */
    std::ostream& getOutputStream();
    
    /**
     * Check if the response has been sent
     * @return true if response sent, false otherwise
     */
    bool isSent() const;
    
    /**
     * Get access to the underlying Poco response object
     * @return Reference to Poco::Net::HTTPServerResponse
     */
    Poco::Net::HTTPServerResponse& getPocoResponse();
    
    /**
     * Get access to the underlying Poco response object (const version)
     * @return Const reference to Poco::Net::HTTPServerResponse
     */
    const Poco::Net::HTTPServerResponse& getPocoResponse() const;

private:
    Poco::Net::HTTPServerResponse& _response;
    bool _sent;
};

} // namespace PocoWebFramework

#endif // POCO_WEB_FRAMEWORK_RESPONSE_H
