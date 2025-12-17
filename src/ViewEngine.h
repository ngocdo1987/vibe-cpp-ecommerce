#ifndef VIEWENGINE_H
#define VIEWENGINE_H

#include <string>
#include <map>
#include <mutex>

namespace PocoWebFramework {

// Type alias for view data (variable name -> value)
using ViewData = std::map<std::string, std::string>;

/**
 * ViewEngine - Template rendering engine for the framework
 * 
 * Loads and renders HTML templates with variable injection, partial views,
 * and layout support. Templates are cached in memory for performance.
 */
class ViewEngine {
public:
    /**
     * Constructor
     * @param viewsPath Path to the directory containing view templates
     */
    explicit ViewEngine(const std::string& viewsPath);
    
    /**
     * Render a template with provided data
     * @param templateName Name of the template file (without extension)
     * @param data Map of variable names to values for injection
     * @return Rendered HTML string
     * @throws std::runtime_error if template file not found
     */
    std::string render(const std::string& templateName, const ViewData& data = ViewData());
    
    /**
     * Set the default layout for templates
     * @param layoutName Name of the layout template
     */
    void setLayout(const std::string& layoutName);
    
    /**
     * Clear the template cache
     * Useful for development mode to reload templates on change
     */
    void clearCache();
    
    /**
     * Get the configured views path
     * @return Path to views directory
     */
    std::string getViewsPath() const;
    
private:
    /**
     * Load a template file from disk
     * @param name Template name (without extension)
     * @return Template content as string
     * @throws std::runtime_error if file not found
     */
    std::string loadTemplate(const std::string& name);
    
    /**
     * Parse template and inject variable values
     * @param content Template content
     * @param data Variable data for injection
     * @return Parsed template with injected values
     */
    std::string parseTemplate(const std::string& content, const ViewData& data);
    
    /**
     * Render a partial view
     * @param name Partial template name
     * @param data Variable data for injection
     * @return Rendered partial content
     */
    std::string renderPartial(const std::string& name, const ViewData& data);
    
    /**
     * Check if a template exists in cache
     * @param name Template name
     * @return true if cached, false otherwise
     */
    bool isCached(const std::string& name) const;
    
    /**
     * Get template from cache
     * @param name Template name
     * @return Cached template content
     */
    std::string getFromCache(const std::string& name) const;
    
    /**
     * Add template to cache
     * @param name Template name
     * @param content Template content
     */
    void addToCache(const std::string& name, const std::string& content);
    
    /**
     * Extract blocks from template content
     * @param content Template content with block definitions
     * @return Map of block names to block content
     */
    std::map<std::string, std::string> extractBlocks(const std::string& content);
    
    /**
     * Render layout with blocks
     * @param layoutContent Layout template content
     * @param blocks Map of block names to content
     * @param data Variable data for injection
     * @return Rendered layout with blocks injected
     */
    std::string renderLayout(const std::string& layoutContent, 
                            const std::map<std::string, std::string>& blocks,
                            const ViewData& data);
    
    std::string _viewsPath;
    std::string _defaultLayout;
    std::map<std::string, std::string> _templateCache;
    mutable std::mutex _mutex;
};

} // namespace PocoWebFramework

#endif // VIEWENGINE_H
