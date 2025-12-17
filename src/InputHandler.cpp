#include "InputHandler.h"
#include "XSSFilter.h"
#include "CSRFProtection.h"
#include <Poco/Net/HTTPServerRequest.h>
#include <Poco/Net/HTMLForm.h>
#include <Poco/Net/PartHandler.h>
#include <Poco/Net/MessageHeader.h>
#include <Poco/URI.h>
#include <Poco/StreamCopier.h>
#include <Poco/File.h>
#include <Poco/Path.h>
#include <Poco/TemporaryFile.h>
#include <sstream>
#include <fstream>

/**
 * PartHandler implementation for handling multipart form data (file uploads)
 */
class FilePartHandler : public Poco::Net::PartHandler {
public:
    FilePartHandler(std::map<std::string, UploadedFile>& files) 
        : _files(files) {}
    
    void handlePart(const Poco::Net::MessageHeader& header, std::istream& stream) override {
        std::string contentDisposition = header.get("Content-Disposition", "");
        std::string name = extractFieldName(contentDisposition);
        std::string filename = extractFilename(contentDisposition);
        
        if (!filename.empty()) {
            // This is a file upload
            std::string mimeType = header.get("Content-Type", "application/octet-stream");
            
            // Create temporary file
            Poco::TemporaryFile tempFile;
            tempFile.keepUntilExit();
            std::string tmpPath = tempFile.path();
            
            // Write uploaded content to temporary file
            std::ofstream ofs(tmpPath, std::ios::binary);
            Poco::StreamCopier::copyStream(stream, ofs);
            ofs.close();
            
            // Get file size
            Poco::File file(tmpPath);
            size_t size = static_cast<size_t>(file.getSize());
            
            // Store file information
            UploadedFile uploadedFile;
            uploadedFile.name = filename;
            uploadedFile.tmpPath = tmpPath;
            uploadedFile.mimeType = mimeType;
            uploadedFile.size = size;
            
            _files[name] = uploadedFile;
        }
    }
    
private:
    std::string extractFieldName(const std::string& contentDisposition) {
        // Extract name from: form-data; name="fieldname"
        size_t namePos = contentDisposition.find("name=\"");
        if (namePos == std::string::npos) return "";
        
        namePos += 6; // Skip 'name="'
        size_t endPos = contentDisposition.find("\"", namePos);
        if (endPos == std::string::npos) return "";
        
        return contentDisposition.substr(namePos, endPos - namePos);
    }
    
    std::string extractFilename(const std::string& contentDisposition) {
        // Extract filename from: form-data; name="file"; filename="example.txt"
        size_t filenamePos = contentDisposition.find("filename=\"");
        if (filenamePos == std::string::npos) return "";
        
        filenamePos += 10; // Skip 'filename="'
        size_t endPos = contentDisposition.find("\"", filenamePos);
        if (endPos == std::string::npos) return "";
        
        return contentDisposition.substr(filenamePos, endPos - filenamePos);
    }
    
    std::map<std::string, UploadedFile>& _files;
};

/**
 * InputHandler constructor
 * Parses the HTTP request and extracts all input data
 */
InputHandler::InputHandler(Poco::Net::HTTPServerRequest& request) {
    // Initialize security components
    _xssFilter = std::make_shared<PocoWebFramework::XSSFilter>();
    _csrfProtection = std::make_shared<PocoWebFramework::CSRFProtection>();
    
    // Parse different types of input data
    parseQueryString(request);
    parseCookies(request);
    
    // Parse POST data based on content type
    std::string method = request.getMethod();
    if (method == "POST" || method == "PUT" || method == "PATCH") {
        std::string contentType = request.getContentType();
        
        if (contentType.find("multipart/form-data") != std::string::npos) {
            parseMultipart(request);
        } else if (contentType.find("application/x-www-form-urlencoded") != std::string::npos) {
            parsePostData(request);
        }
    }
}

/**
 * Get a GET parameter value
 */
std::string InputHandler::get(const std::string& key, const std::string& defaultValue) {
    auto it = _getData.find(key);
    if (it != _getData.end()) {
        return sanitize(it->second);
    }
    return defaultValue;
}

/**
 * Get a POST parameter value
 */
std::string InputHandler::post(const std::string& key, const std::string& defaultValue) {
    auto it = _postData.find(key);
    if (it != _postData.end()) {
        return sanitize(it->second);
    }
    return defaultValue;
}

/**
 * Get a cookie value
 */
std::string InputHandler::cookie(const std::string& key, const std::string& defaultValue) {
    auto it = _cookies.find(key);
    if (it != _cookies.end()) {
        return sanitize(it->second);
    }
    return defaultValue;
}

/**
 * Get an uploaded file
 */
UploadedFile InputHandler::file(const std::string& key) {
    auto it = _files.find(key);
    if (it != _files.end()) {
        return it->second;
    }
    
    // Return empty file if not found
    UploadedFile emptyFile;
    emptyFile.name = "";
    emptyFile.tmpPath = "";
    emptyFile.mimeType = "";
    emptyFile.size = 0;
    return emptyFile;
}

/**
 * Sanitize a value using XSS filter
 */
std::string InputHandler::sanitize(const std::string& value) {
    return _xssFilter->sanitize(value);
}

/**
 * Validate a CSRF token
 */
bool InputHandler::validateCSRF(const std::string& token) {
    // For now, we'll use a simple validation
    // In a real implementation, this would check against the session
    // This is a placeholder that will be properly implemented when session management is added
    return !token.empty();
}

/**
 * Parse query string parameters from the URI
 */
void InputHandler::parseQueryString(Poco::Net::HTTPServerRequest& request) {
    Poco::URI uri(request.getURI());
    std::string query = uri.getQuery();
    
    if (query.empty()) return;
    
    // Parse query string manually
    std::istringstream iss(query);
    std::string pair;
    
    while (std::getline(iss, pair, '&')) {
        size_t pos = pair.find('=');
        if (pos != std::string::npos) {
            std::string key = pair.substr(0, pos);
            std::string value = pair.substr(pos + 1);
            
            // URL decode key and value
            Poco::URI::decode(key, key);
            Poco::URI::decode(value, value);
            
            _getData[key] = value;
        }
    }
}

/**
 * Parse POST form data (application/x-www-form-urlencoded)
 */
void InputHandler::parsePostData(Poco::Net::HTTPServerRequest& request) {
    try {
        Poco::Net::HTMLForm form(request, request.stream());
        
        for (auto it = form.begin(); it != form.end(); ++it) {
            _postData[it->first] = it->second;
        }
    } catch (const std::exception& e) {
        // If parsing fails, leave _postData empty
        // This can happen with malformed POST data
    }
}

/**
 * Parse cookies from the request headers
 */
void InputHandler::parseCookies(Poco::Net::HTTPServerRequest& request) {
    Poco::Net::NameValueCollection cookies;
    request.getCookies(cookies);
    
    for (auto it = cookies.begin(); it != cookies.end(); ++it) {
        _cookies[it->first] = it->second;
    }
}

/**
 * Parse multipart form data (for file uploads)
 */
void InputHandler::parseMultipart(Poco::Net::HTTPServerRequest& request) {
    try {
        FilePartHandler partHandler(_files);
        Poco::Net::HTMLForm form(request, request.stream(), partHandler);
        
        // Also extract regular form fields from multipart data
        for (auto it = form.begin(); it != form.end(); ++it) {
            _postData[it->first] = it->second;
        }
    } catch (const std::exception& e) {
        // If parsing fails, leave data empty
        // This can happen with malformed multipart data
    }
}
