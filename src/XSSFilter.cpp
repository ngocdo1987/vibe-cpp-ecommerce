#include "XSSFilter.h"
#include <sstream>

namespace PocoWebFramework {

std::string XSSFilter::sanitize(const std::string& input) const {
    return escapeHtml(input);
}

std::string XSSFilter::escapeHtml(const std::string& input) const {
    std::ostringstream escaped;
    
    for (char c : input) {
        switch (c) {
            case '<':
                escaped << "&lt;";
                break;
            case '>':
                escaped << "&gt;";
                break;
            case '&':
                escaped << "&amp;";
                break;
            case '"':
                escaped << "&quot;";
                break;
            case '\'':
                escaped << "&#39;";
                break;
            default:
                escaped << c;
                break;
        }
    }
    
    return escaped.str();
}

} // namespace PocoWebFramework
