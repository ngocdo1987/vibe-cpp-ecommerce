#include "ViewEngine.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <filesystem>
#include <regex>

namespace PocoWebFramework {

ViewEngine::ViewEngine(const std::string& viewsPath)
    : _viewsPath(viewsPath), _defaultLayout("") {
    
    // Ensure views path exists
    if (!std::filesystem::exists(viewsPath)) {
        throw std::runtime_error("Views directory does not exist: " + viewsPath);
    }
    
    if (!std::filesystem::is_directory(viewsPath)) {
        throw std::runtime_error("Views path is not a directory: " + viewsPath);
    }
}

std::string ViewEngine::render(const std::string& templateName, const ViewData& data) {
    std::lock_guard<std::mutex> lock(_mutex);
    
    // Load the template (from cache or disk)
    std::string content = loadTemplate(templateName);
    
    // Check if template extends a layout
    std::regex extendsPattern(R"(\{%\s*extends\s+["\']([^"\']+)["\']\s*%\})");
    std::smatch extendsMatch;
    
    std::string layoutName;
    if (std::regex_search(content, extendsMatch, extendsPattern)) {
        // Template extends a layout
        layoutName = extendsMatch[1].str();
        
        // Remove the extends directive from content
        content = std::regex_replace(content, extendsPattern, "");
    } else if (!_defaultLayout.empty()) {
        // Use default layout if set
        layoutName = _defaultLayout;
    }
    
    // If we have a layout, extract blocks and render within layout
    if (!layoutName.empty()) {
        // Extract blocks from the template content
        std::map<std::string, std::string> blocks = extractBlocks(content);
        
        // Load the layout template
        std::string layoutContent = loadTemplate(layoutName);
        
        // Replace block placeholders in layout with block content
        std::string rendered = renderLayout(layoutContent, blocks, data);
        
        return rendered;
    } else {
        // No layout, just parse and inject variables
        std::string rendered = parseTemplate(content, data);
        return rendered;
    }
}

void ViewEngine::setLayout(const std::string& layoutName) {
    std::lock_guard<std::mutex> lock(_mutex);
    _defaultLayout = layoutName;
}

void ViewEngine::clearCache() {
    std::lock_guard<std::mutex> lock(_mutex);
    _templateCache.clear();
}

std::string ViewEngine::getViewsPath() const {
    return _viewsPath;
}

std::string ViewEngine::loadTemplate(const std::string& name) {
    // Check cache first
    if (isCached(name)) {
        return getFromCache(name);
    }
    
    // Construct file path - try with .html extension first
    std::filesystem::path templatePath = std::filesystem::path(_viewsPath) / (name + ".html");
    std::filesystem::path attemptedPath = templatePath;
    
    // If .html doesn't exist, try without extension
    if (!std::filesystem::exists(templatePath)) {
        templatePath = std::filesystem::path(_viewsPath) / name;
    }
    
    // Check if file exists - throw exception with template path if not found
    if (!std::filesystem::exists(templatePath)) {
        // Requirement 4.5: Throw exception with the missing template path
        std::string errorMsg = "Template file not found: '" + name + "'. ";
        errorMsg += "Searched for: '" + attemptedPath.string() + "'";
        if (attemptedPath != templatePath) {
            errorMsg += " and '" + templatePath.string() + "'";
        }
        throw std::runtime_error(errorMsg);
    }
    
    // Read file content
    std::ifstream file(templatePath);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open template file: " + templatePath.string());
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    file.close();
    
    // Add to cache
    addToCache(name, content);
    
    return content;
}

std::string ViewEngine::parseTemplate(const std::string& content, const ViewData& data) {
    std::string result = content;
    
    // First, process partial includes: {% include "partial_name" %}
    // Using regex to find all {% include "..." %} patterns
    std::regex includePattern(R"(\{%\s*include\s+["\']([^"\']+)["\']\s*%\})");
    std::smatch includeMatch;
    
    std::string::const_iterator includeSearchStart(result.cbegin());
    std::stringstream includeOutput;
    
    while (std::regex_search(includeSearchStart, result.cend(), includeMatch, includePattern)) {
        // Add everything before the match
        includeOutput << std::string(includeSearchStart, includeSearchStart + includeMatch.position());
        
        // Get the partial name
        std::string partialName = includeMatch[1].str();
        
        // Render the partial recursively with the same data
        std::string partialContent = renderPartial(partialName, data);
        includeOutput << partialContent;
        
        // Move past this match
        includeSearchStart = includeSearchStart + includeMatch.position() + includeMatch.length();
    }
    
    // Add any remaining content
    includeOutput << std::string(includeSearchStart, result.cend());
    
    // Now process variable placeholders in the result
    result = includeOutput.str();
    
    // Replace variable placeholders: {{ variableName }}
    // Using regex to find all {{ ... }} patterns
    std::regex varPattern(R"(\{\{\s*(\w+)\s*\}\})");
    std::smatch match;
    
    std::string::const_iterator searchStart(result.cbegin());
    std::stringstream output;
    
    while (std::regex_search(searchStart, result.cend(), match, varPattern)) {
        // Add everything before the match
        output << std::string(searchStart, searchStart + match.position());
        
        // Get the variable name
        std::string varName = match[1].str();
        
        // Look up the variable in data
        auto it = data.find(varName);
        if (it != data.end()) {
            output << it->second;
        } else {
            // Variable not found, leave empty or keep placeholder
            // For now, we'll leave it empty
            output << "";
        }
        
        // Move past this match
        searchStart = searchStart + match.position() + match.length();
    }
    
    // Add any remaining content
    output << std::string(searchStart, result.cend());
    
    return output.str();
}

std::string ViewEngine::renderPartial(const std::string& name, const ViewData& data) {
    // Load and render the partial template
    std::string content = loadTemplate(name);
    return parseTemplate(content, data);
}

bool ViewEngine::isCached(const std::string& name) const {
    return _templateCache.find(name) != _templateCache.end();
}

std::string ViewEngine::getFromCache(const std::string& name) const {
    auto it = _templateCache.find(name);
    if (it != _templateCache.end()) {
        return it->second;
    }
    return "";
}

void ViewEngine::addToCache(const std::string& name, const std::string& content) {
    _templateCache[name] = content;
}

std::map<std::string, std::string> ViewEngine::extractBlocks(const std::string& content) {
    std::map<std::string, std::string> blocks;
    
    // Pattern to match {% block blockName %}...{% endblock %}
    std::regex blockPattern(R"(\{%\s*block\s+(\w+)\s*%\}([\s\S]*?)\{%\s*endblock\s*%\})");
    
    std::string::const_iterator searchStart(content.cbegin());
    std::smatch match;
    
    while (std::regex_search(searchStart, content.cend(), match, blockPattern)) {
        std::string blockName = match[1].str();
        std::string blockContent = match[2].str();
        
        blocks[blockName] = blockContent;
        
        // Move past this match
        searchStart = match.suffix().first;
    }
    
    return blocks;
}

std::string ViewEngine::renderLayout(const std::string& layoutContent, 
                                     const std::map<std::string, std::string>& blocks,
                                     const ViewData& data) {
    std::string result = layoutContent;
    
    // Replace {% block blockName %}...{% endblock %} in layout with block content from template
    std::regex blockPattern(R"(\{%\s*block\s+(\w+)\s*%\}([\s\S]*?)\{%\s*endblock\s*%\})");
    
    std::string::const_iterator searchStart(result.cbegin());
    std::stringstream output;
    
    while (std::regex_search(searchStart, result.cend(), blockPattern)) {
        std::smatch match;
        std::regex_search(searchStart, result.cend(), match, blockPattern);
        
        // Add everything before the match
        output << std::string(searchStart, searchStart + match.position());
        
        std::string blockName = match[1].str();
        std::string defaultContent = match[2].str();
        
        // Use block content from template if available, otherwise use default from layout
        auto it = blocks.find(blockName);
        if (it != blocks.end()) {
            output << it->second;
        } else {
            output << defaultContent;
        }
        
        // Move past this match
        searchStart = searchStart + match.position() + match.length();
    }
    
    // Add any remaining content
    output << std::string(searchStart, result.cend());
    
    // Now parse the result with variables and partials
    result = output.str();
    result = parseTemplate(result, data);
    
    return result;
}

} // namespace PocoWebFramework
