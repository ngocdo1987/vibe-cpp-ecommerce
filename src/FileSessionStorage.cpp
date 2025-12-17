#include "FileSessionStorage.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <Poco/File.h>
#include <Poco/Path.h>

FileSessionStorage::FileSessionStorage(const std::string& storagePath)
    : _storagePath(storagePath) {
    ensureDirectoryExists();
}

void FileSessionStorage::save(const std::string& id, const std::string& data) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string filePath = getFilePath(id);
    std::ofstream file(filePath, std::ios::out | std::ios::trunc);
    
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open session file for writing: " + filePath);
    }
    
    file << data;
    file.close();
}

std::string FileSessionStorage::load(const std::string& id) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string filePath = getFilePath(id);
    
    // Check if file exists
    Poco::File file(filePath);
    if (!file.exists()) {
        return "";
    }
    
    std::ifstream inputFile(filePath, std::ios::in);
    if (!inputFile.is_open()) {
        throw std::runtime_error("Failed to open session file for reading: " + filePath);
    }
    
    std::stringstream buffer;
    buffer << inputFile.rdbuf();
    inputFile.close();
    
    return buffer.str();
}

void FileSessionStorage::remove(const std::string& id) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    std::string filePath = getFilePath(id);
    
    Poco::File file(filePath);
    if (file.exists()) {
        file.remove();
    }
}

std::string FileSessionStorage::getFilePath(const std::string& id) const {
    Poco::Path path(_storagePath);
    path.append("sess_" + id);
    return path.toString();
}

void FileSessionStorage::ensureDirectoryExists() {
    Poco::File dir(_storagePath);
    if (!dir.exists()) {
        dir.createDirectories();
    }
}
