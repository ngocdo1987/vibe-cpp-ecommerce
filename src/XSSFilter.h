#ifndef XSSFILTER_H
#define XSSFILTER_H

#include <string>

namespace PocoWebFramework {

/**
 * XSSFilter provides protection against Cross-Site Scripting (XSS) attacks
 * by escaping HTML special characters in user input.
 */
class XSSFilter {
public:
    XSSFilter() = default;
    ~XSSFilter() = default;
    
    /**
     * Sanitize a string for safe HTML output by escaping special characters.
     * Escapes: < > & " '
     * 
     * @param input The input string to sanitize
     * @return The sanitized string with HTML entities escaped
     */
    std::string sanitize(const std::string& input) const;
    
private:
    /**
     * Escape HTML special characters in the input string.
     * 
     * @param input The input string
     * @return The string with HTML entities escaped
     */
    std::string escapeHtml(const std::string& input) const;
};

} // namespace PocoWebFramework

#endif // XSSFILTER_H
