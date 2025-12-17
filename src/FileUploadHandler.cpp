#include "FileUploadHandler.h"
#include "InputHandler.h"
#include <Poco/File.h>
#include <Poco/Path.h>
#include <Poco/FileStream.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cctype>

FileUploadHandler::FileUploadHandler(const std::string& uploadPath)
    : _uploadPath(uploadPath), _maxSize(10 * 1024 * 1024) // 10MB default
{
    // Ensure upload directory exists
    Poco::File uploadDir(_uploadPath);
    if (!uploadDir.exists()) {
        uploadDir.createDirectories();
    }
}

void FileUploadHandler::setMaxSize(size_t bytes) {
    _maxSize = bytes;
}

void FileUploadHandler::setAllowedMimeTypes(const std::vector<std::string>& types) {
    _allowedMimeTypes = types;
}

ValidationResult FileUploadHandler::validate(const UploadedFile& file) {
    ValidationResult result;
    result.valid = true;
    result.error = "";
    
    // Check file size
    if (file.size > _maxSize) {
        result.valid = false;
        std::ostringstream oss;
        oss << "File size (" << file.size << " bytes) exceeds maximum allowed size (" 
            << _maxSize << " bytes)";
        result.error = oss.str();
        return result;
    }
    
    // Check MIME type if restrictions are configured
    if (!_allowedMimeTypes.empty()) {
        // Detect actual MIME type from file content
        std::string detectedMimeType = detectMimeType(file.tmpPath);
        
        bool mimeTypeAllowed = false;
        for (const auto& allowedType : _allowedMimeTypes) {
            if (detectedMimeType == allowedType) {
                mimeTypeAllowed = true;
                break;
            }
        }
        
        if (!mimeTypeAllowed) {
            result.valid = false;
            result.error = "File MIME type '" + detectedMimeType + "' is not allowed";
            return result;
        }
    }
    
    return result;
}

std::string FileUploadHandler::move(const UploadedFile& file, const std::string& destination) {
    std::string finalFilename;
    
    if (destination.empty()) {
        // Generate safe filename from original name
        finalFilename = generateSafeFilename(file.name);
    } else {
        // Use provided destination but still sanitize it
        finalFilename = generateSafeFilename(destination);
    }
    
    // Build full destination path
    Poco::Path destPath(_uploadPath);
    destPath.append(finalFilename);
    std::string destPathStr = destPath.toString();
    
    // Move file from temporary location to permanent storage
    Poco::File tmpFile(file.tmpPath);
    if (tmpFile.exists()) {
        tmpFile.moveTo(destPathStr);
    }
    
    return destPathStr;
}

std::string FileUploadHandler::generateSafeFilename(const std::string& originalName) {
    std::string safeName = originalName;
    
    // Remove any directory path components (handle both / and \ separators)
    size_t lastSlash = safeName.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        safeName = safeName.substr(lastSlash + 1);
    }
    
    // Remove directory traversal sequences
    size_t pos;
    while ((pos = safeName.find("..")) != std::string::npos) {
        safeName.erase(pos, 2);
    }
    
    // Remove or replace dangerous characters
    std::string result;
    for (char c : safeName) {
        // Allow alphanumeric, dots, hyphens, underscores
        if (std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '_') {
            result += c;
        } else {
            // Replace other characters with underscore
            result += '_';
        }
    }
    
    // Ensure filename is not empty
    if (result.empty()) {
        result = "upload";
    }
    
    // Ensure filename doesn't start with a dot (hidden file)
    if (result[0] == '.') {
        result = "file" + result;
    }
    
    return result;
}

std::string FileUploadHandler::detectMimeType(const std::string& filePath) {
    // Open file and read first few bytes to detect MIME type
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return "application/octet-stream";
    }
    
    // Read magic bytes (first 16 bytes should be enough for most formats)
    unsigned char buffer[16] = {0};
    file.read(reinterpret_cast<char*>(buffer), sizeof(buffer));
    size_t bytesRead = file.gcount();
    file.close();
    
    if (bytesRead < 2) {
        return "application/octet-stream";
    }
    
    // Check for common file signatures (magic bytes)
    
    // PNG: 89 50 4E 47
    if (bytesRead >= 4 && buffer[0] == 0x89 && buffer[1] == 0x50 && 
        buffer[2] == 0x4E && buffer[3] == 0x47) {
        return "image/png";
    }
    
    // JPEG: FF D8 FF
    if (bytesRead >= 3 && buffer[0] == 0xFF && buffer[1] == 0xD8 && buffer[2] == 0xFF) {
        return "image/jpeg";
    }
    
    // GIF: 47 49 46 38
    if (bytesRead >= 4 && buffer[0] == 0x47 && buffer[1] == 0x49 && 
        buffer[2] == 0x46 && buffer[3] == 0x38) {
        return "image/gif";
    }
    
    // PDF: 25 50 44 46
    if (bytesRead >= 4 && buffer[0] == 0x25 && buffer[1] == 0x50 && 
        buffer[2] == 0x44 && buffer[3] == 0x46) {
        return "application/pdf";
    }
    
    // ZIP: 50 4B 03 04 or 50 4B 05 06 or 50 4B 07 08
    if (bytesRead >= 4 && buffer[0] == 0x50 && buffer[1] == 0x4B &&
        (buffer[2] == 0x03 || buffer[2] == 0x05 || buffer[2] == 0x07)) {
        return "application/zip";
    }
    
    // Check for text files (ASCII/UTF-8)
    bool isText = true;
    for (size_t i = 0; i < bytesRead; ++i) {
        unsigned char c = buffer[i];
        // Check if character is printable ASCII or common whitespace
        if (c < 0x20 && c != 0x09 && c != 0x0A && c != 0x0D) {
            if (c != 0x00 || i < bytesRead - 1) { // Allow null at end
                isText = false;
                break;
            }
        }
        if (c > 0x7E && c < 0x80) { // Non-ASCII, non-UTF-8
            isText = false;
            break;
        }
    }
    
    if (isText) {
        return "text/plain";
    }
    
    // Default to binary stream
    return "application/octet-stream";
}
