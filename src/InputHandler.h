#ifndef INPUTHANDLER_H
#define INPUTHANDLER_H

#include <string>
#include <map>
#include <memory>
#include <cstddef>

// Forward declarations
namespace Poco {
    namespace Net {
        class HTTPServerRequest;
    }
}

class XSSFilter;
class CSRFProtection;

/**
 * Structure representing an uploaded file
 * Contains metadata and location information for files uploaded via HTTP
 */
struct UploadedFile {
    std::string name;      // Original filename
    std::string tmpPath;   // Temporary path where file is stored
    std::string mimeType;  // MIME type of the uploaded file
    size_t size;           // Size of the file in bytes
};

/**
 * InputHandler class
 * Parses and provides access to HTTP request input data including
 * GET parameters, POST data, cookies, and file uploads
 */
class InputHandler {
public:
    InputHandler(Poco::Net::HTTPServerRequest& request);
    
    std::string get(const std::string& key, const std::string& defaultValue = "");
    std::string post(const std::string& key, const std::string& defaultValue = "");
    std::string cookie(const std::string& key, const std::string& defaultValue = "");
    UploadedFile file(const std::string& key);
    
    std::string sanitize(const std::string& value);
    bool validateCSRF(const std::string& token);
    
private:
    void parseQueryString(Poco::Net::HTTPServerRequest& request);
    void parsePostData(Poco::Net::HTTPServerRequest& request);
    void parseCookies(Poco::Net::HTTPServerRequest& request);
    void parseMultipart(Poco::Net::HTTPServerRequest& request);
    
    std::map<std::string, std::string> _getData;
    std::map<std::string, std::string> _postData;
    std::map<std::string, std::string> _cookies;
    std::map<std::string, UploadedFile> _files;
    std::shared_ptr<XSSFilter> _xssFilter;
    std::shared_ptr<CSRFProtection> _csrfProtection;
};

#endif // INPUTHANDLER_H
