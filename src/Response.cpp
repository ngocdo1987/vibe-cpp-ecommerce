#include "Response.h"
#include <Poco/Net/HTTPServerResponse.h>
#include <Poco/Net/HTTPCookie.h>
#include <Poco/JSON/Object.h>
#include <Poco/File.h>
#include <Poco/FileStream.h>
#include <Poco/StreamCopier.h>
#include <Poco/Path.h>
#include <sstream>

namespace PocoWebFramework {

/**
 * Constructor
 */
Response::Response(Poco::Net::HTTPServerResponse& response)
    : _response(response), _sent(false) {
}

/**
 * Set the HTTP status code
 */
Response& Response::setStatus(int status) {
    _response.setStatus(static_cast<Poco::Net::HTTPResponse::HTTPStatus>(status));
    return *this;
}

/**
 * Set the status code with reason phrase
 */
Response& Response::setStatus(int status, const std::string& reason) {
    _response.setStatusAndReason(static_cast<Poco::Net::HTTPResponse::HTTPStatus>(status), reason);
    return *this;
}

/**
 * Get the current status code
 */
int Response::getStatus() const {
    return static_cast<int>(_response.getStatus());
}

/**
 * Set a response header
 */
Response& Response::setHeader(const std::string& name, const std::string& value) {
    _response.set(name, value);
    return *this;
}

/**
 * Set the content type
 */
Response& Response::setContentType(const std::string& contentType) {
    _response.setContentType(contentType);
    return *this;
}

/**
 * Set a cookie
 */
Response& Response::setCookie(const std::string& name, const std::string& value,
                             int maxAge, const std::string& path,
                             const std::string& domain, bool secure,
                             bool httpOnly) {
    Poco::Net::HTTPCookie cookie(name, value);
    
    if (!path.empty()) {
        cookie.setPath(path);
    }
    
    if (!domain.empty()) {
        cookie.setDomain(domain);
    }
    
    if (maxAge > 0) {
        cookie.setMaxAge(maxAge);
    } else if (maxAge < 0) {
        // Delete cookie by setting max age to 0 and expiry in the past
        cookie.setMaxAge(0);
    }
    
    cookie.setSecure(secure);
    cookie.setHttpOnly(httpOnly);
    
    _response.addCookie(cookie);
    return *this;
}

/**
 * Delete a cookie
 */
Response& Response::deleteCookie(const std::string& name, const std::string& path,
                                const std::string& domain) {
    return setCookie(name, "", -1, path, domain);
}

/**
 * Send a text response
 */
void Response::send(const std::string& content, const std::string& contentType) {
    if (_sent) {
        return;
    }
    
    setContentType(contentType);
    _response.setContentLength(content.length());
    
    std::ostream& out = _response.send();
    out << content;
    
    _sent = true;
}

/**
 * Send an HTML response
 */
void Response::sendHtml(const std::string& html) {
    send(html, "text/html; charset=utf-8");
}

/**
 * Send a JSON response
 */
void Response::sendJson(const std::string& json) {
    send(json, "application/json; charset=utf-8");
}

/**
 * Send a JSON response from a Poco JSON object
 */
void Response::sendJson(const Poco::JSON::Object& jsonObject) {
    std::ostringstream oss;
    jsonObject.stringify(oss);
    sendJson(oss.str());
}

/**
 * Send a redirect response
 */
void Response::redirect(const std::string& url, int statusCode) {
    if (_sent) {
        return;
    }
    
    setStatus(statusCode);
    setHeader("Location", url);
    
    // Send empty body
    _response.setContentLength(0);
    _response.send();
    
    _sent = true;
}

/**
 * Send a file as response
 */
void Response::sendFile(const std::string& filePath, const std::string& contentType) {
    if (_sent) {
        return;
    }
    
    Poco::File file(filePath);
    
    if (!file.exists() || !file.isFile()) {
        setStatus(404, "Not Found");
        send("File not found", "text/plain");
        return;
    }
    
    // Set content type
    if (!contentType.empty()) {
        setContentType(contentType);
    } else {
        // Auto-detect content type based on file extension
        Poco::Path path(filePath);
        std::string ext = path.getExtension();
        
        if (ext == "html" || ext == "htm") {
            setContentType("text/html");
        } else if (ext == "css") {
            setContentType("text/css");
        } else if (ext == "js") {
            setContentType("application/javascript");
        } else if (ext == "json") {
            setContentType("application/json");
        } else if (ext == "xml") {
            setContentType("application/xml");
        } else if (ext == "jpg" || ext == "jpeg") {
            setContentType("image/jpeg");
        } else if (ext == "png") {
            setContentType("image/png");
        } else if (ext == "gif") {
            setContentType("image/gif");
        } else if (ext == "svg") {
            setContentType("image/svg+xml");
        } else if (ext == "pdf") {
            setContentType("application/pdf");
        } else {
            setContentType("application/octet-stream");
        }
    }
    
    // Set content length
    _response.setContentLength(file.getSize());
    
    // Stream file content
    Poco::FileInputStream fis(filePath);
    std::ostream& out = _response.send();
    Poco::StreamCopier::copyStream(fis, out);
    
    _sent = true;
}

/**
 * Get the output stream for writing response body
 */
std::ostream& Response::getOutputStream() {
    if (!_sent) {
        _sent = true;
        return _response.send();
    }
    // If already sent, return the stream anyway (Poco handles this)
    return _response.send();
}

/**
 * Check if the response has been sent
 */
bool Response::isSent() const {
    return _sent;
}

/**
 * Get access to the underlying Poco response object
 */
Poco::Net::HTTPServerResponse& Response::getPocoResponse() {
    return _response;
}

/**
 * Get access to the underlying Poco response object (const version)
 */
const Poco::Net::HTTPServerResponse& Response::getPocoResponse() const {
    return _response;
}

} // namespace PocoWebFramework
