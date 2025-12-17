#ifndef FILEUPLOADHANDLER_H
#define FILEUPLOADHANDLER_H

#include <string>
#include <vector>
#include <cstddef>

// Forward declaration
struct UploadedFile;

/**
 * ValidationResult structure
 * 
 * Represents the result of file upload validation.
 * Contains a flag indicating validity and an error message if validation failed.
 * 
 * Requirements: 13.5
 */
struct ValidationResult {
    bool valid;           // True if validation passed, false otherwise
    std::string error;    // Error message describing validation failure (empty if valid)
};

/**
 * FileUploadHandler class
 * 
 * Handles file upload validation, MIME type detection, and file movement
 * to permanent storage with security checks.
 * 
 * Requirements: 13.1, 13.2, 13.3, 13.4, 13.5
 */
class FileUploadHandler {
public:
    /**
     * Constructor
     * @param uploadPath Base directory path for storing uploaded files
     */
    FileUploadHandler(const std::string& uploadPath);
    
    /**
     * Set maximum allowed file size
     * @param bytes Maximum file size in bytes
     */
    void setMaxSize(size_t bytes);
    
    /**
     * Set allowed MIME types for uploads
     * @param types Vector of allowed MIME type strings (e.g., "image/jpeg", "application/pdf")
     */
    void setAllowedMimeTypes(const std::vector<std::string>& types);
    
    /**
     * Validate an uploaded file
     * Checks file size and MIME type against configured restrictions
     * @param file The uploaded file to validate
     * @return ValidationResult with valid flag and error message if invalid
     * Requirements: 13.1, 13.2, 13.5
     */
    ValidationResult validate(const UploadedFile& file);
    
    /**
     * Move uploaded file to permanent storage
     * @param file The uploaded file to move
     * @param destination Optional destination filename (if empty, generates safe filename)
     * @return Final path where file was moved
     * Requirements: 13.3, 13.4
     */
    std::string move(const UploadedFile& file, const std::string& destination = "");
    
private:
    /**
     * Generate a safe filename from original filename
     * Removes directory traversal attempts and dangerous characters
     * @param originalName Original filename from upload
     * @return Sanitized safe filename
     * Requirements: 13.4
     */
    std::string generateSafeFilename(const std::string& originalName);
    
    /**
     * Detect MIME type by inspecting file content
     * @param filePath Path to file to inspect
     * @return Detected MIME type string
     * Requirements: 13.2
     */
    std::string detectMimeType(const std::string& filePath);
    
    std::string _uploadPath;
    size_t _maxSize;
    std::vector<std::string> _allowedMimeTypes;
};

#endif // FILEUPLOADHANDLER_H
