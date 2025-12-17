#include "ErrorHandler.h"
#include "Logger.h"
#include "Response.h"
#include "ViewEngine.h"
#include "FrameworkException.h"
#include <sstream>
#include <algorithm>

namespace PocoWebFramework {

ErrorHandler::ErrorHandler(const std::string& environment, std::shared_ptr<Logger> logger)
    : _environment(environment), _logger(logger), _viewEngine(nullptr) {
}

void ErrorHandler::handleException(const std::exception& e, Response& response) {
    // Determine status code
    int statusCode = 500;
    std::string message = e.what();
    std::string details = "";
    
    // Check if it's a FrameworkException to get the status code
    const FrameworkException* frameworkEx = dynamic_cast<const FrameworkException*>(&e);
    if (frameworkEx) {
        statusCode = frameworkEx->statusCode();
    }
    
    // Log the error (always log regardless of environment)
    std::ostringstream logMessage;
    logMessage << "Exception caught: [" << statusCode << "] " << message;
    
    if (_logger) {
        if (statusCode >= 500) {
            _logger->error(logMessage.str());
        } else if (statusCode >= 400) {
            _logger->warning(logMessage.str());
        } else {
            _logger->info(logMessage.str());
        }
    }
    
    // In development mode, include exception details
    if (isDevelopment()) {
        details = message;
    }
    
    // Check if there's a custom error page for this status code
    if (_customErrorPages.find(statusCode) != _customErrorPages.end() && _viewEngine) {
        try {
            ViewData data;
            data["status_code"] = std::to_string(statusCode);
            data["message"] = isDevelopment() ? message : getGenericErrorMessage(statusCode);
            data["details"] = details;
            
            std::string errorPage = _viewEngine->render(_customErrorPages[statusCode], data);
            response.setStatus(statusCode);
            response.sendHtml(errorPage);
            return;
        } catch (const std::exception& renderEx) {
            // If custom error page fails to render, fall back to default
            if (_logger) {
                _logger->error(std::string("Failed to render custom error page: ") + renderEx.what());
            }
        }
    }
    
    // Render default error page
    std::string errorPage = renderErrorPage(statusCode, message, details);
    response.setStatus(statusCode);
    response.sendHtml(errorPage);
}

void ErrorHandler::setCustomErrorPage(int statusCode, const std::string& templatePath) {
    _customErrorPages[statusCode] = templatePath;
}

void ErrorHandler::setViewEngine(std::shared_ptr<ViewEngine> viewEngine) {
    _viewEngine = viewEngine;
}

std::string ErrorHandler::getEnvironment() const {
    return _environment;
}

bool ErrorHandler::isDevelopment() const {
    return _environment == "development" || _environment == "dev";
}

std::string ErrorHandler::renderErrorPage(int statusCode, const std::string& message, 
                                         const std::string& details) {
    if (isDevelopment()) {
        return renderDevelopmentError(statusCode, message, details);
    } else {
        return renderProductionError(statusCode, getGenericErrorMessage(statusCode));
    }
}

std::string ErrorHandler::renderDevelopmentError(int statusCode, const std::string& message,
                                                const std::string& details) {
    std::ostringstream html;
    
    html << "<!DOCTYPE html>\n"
         << "<html lang=\"en\">\n"
         << "<head>\n"
         << "    <meta charset=\"UTF-8\">\n"
         << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
         << "    <title>Error " << statusCode << " - " << getStatusReason(statusCode) << "</title>\n"
         << "    <style>\n"
         << "        body {\n"
         << "            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;\n"
         << "            margin: 0;\n"
         << "            padding: 20px;\n"
         << "            background-color: #f5f5f5;\n"
         << "            color: #333;\n"
         << "        }\n"
         << "        .container {\n"
         << "            max-width: 900px;\n"
         << "            margin: 0 auto;\n"
         << "            background: white;\n"
         << "            border-radius: 8px;\n"
         << "            box-shadow: 0 2px 10px rgba(0,0,0,0.1);\n"
         << "            overflow: hidden;\n"
         << "        }\n"
         << "        .header {\n"
         << "            background: #dc3545;\n"
         << "            color: white;\n"
         << "            padding: 30px;\n"
         << "        }\n"
         << "        .header h1 {\n"
         << "            margin: 0;\n"
         << "            font-size: 2.5em;\n"
         << "        }\n"
         << "        .header p {\n"
         << "            margin: 10px 0 0 0;\n"
         << "            font-size: 1.2em;\n"
         << "            opacity: 0.9;\n"
         << "        }\n"
         << "        .content {\n"
         << "            padding: 30px;\n"
         << "        }\n"
         << "        .error-details {\n"
         << "            background: #f8f9fa;\n"
         << "            border-left: 4px solid #dc3545;\n"
         << "            padding: 20px;\n"
         << "            margin: 20px 0;\n"
         << "            border-radius: 4px;\n"
         << "        }\n"
         << "        .error-details h2 {\n"
         << "            margin-top: 0;\n"
         << "            color: #dc3545;\n"
         << "        }\n"
         << "        .error-message {\n"
         << "            font-family: 'Courier New', monospace;\n"
         << "            background: #fff;\n"
         << "            padding: 15px;\n"
         << "            border-radius: 4px;\n"
         << "            border: 1px solid #dee2e6;\n"
         << "            white-space: pre-wrap;\n"
         << "            word-wrap: break-word;\n"
         << "        }\n"
         << "        .footer {\n"
         << "            padding: 20px 30px;\n"
         << "            background: #f8f9fa;\n"
         << "            border-top: 1px solid #dee2e6;\n"
         << "            color: #6c757d;\n"
         << "            font-size: 0.9em;\n"
         << "        }\n"
         << "    </style>\n"
         << "</head>\n"
         << "<body>\n"
         << "    <div class=\"container\">\n"
         << "        <div class=\"header\">\n"
         << "            <h1>" << statusCode << " " << getStatusReason(statusCode) << "</h1>\n"
         << "            <p>Development Mode - Detailed Error Information</p>\n"
         << "        </div>\n"
         << "        <div class=\"content\">\n"
         << "            <div class=\"error-details\">\n"
         << "                <h2>Error Message</h2>\n"
         << "                <div class=\"error-message\">" << escapeHtml(message) << "</div>\n"
         << "            </div>\n";
    
    if (!details.empty() && details != message) {
        html << "            <div class=\"error-details\">\n"
             << "                <h2>Additional Details</h2>\n"
             << "                <div class=\"error-message\">" << escapeHtml(details) << "</div>\n"
             << "            </div>\n";
    }
    
    html << "        </div>\n"
         << "        <div class=\"footer\">\n"
         << "            <strong>Note:</strong> This detailed error page is only shown in development mode. "
         << "In production, users will see a generic error message.\n"
         << "        </div>\n"
         << "    </div>\n"
         << "</body>\n"
         << "</html>";
    
    return html.str();
}

std::string ErrorHandler::renderProductionError(int statusCode, const std::string& message) {
    std::ostringstream html;
    
    html << "<!DOCTYPE html>\n"
         << "<html lang=\"en\">\n"
         << "<head>\n"
         << "    <meta charset=\"UTF-8\">\n"
         << "    <meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
         << "    <title>Error " << statusCode << "</title>\n"
         << "    <style>\n"
         << "        body {\n"
         << "            font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, 'Helvetica Neue', Arial, sans-serif;\n"
         << "            margin: 0;\n"
         << "            padding: 0;\n"
         << "            background-color: #f5f5f5;\n"
         << "            display: flex;\n"
         << "            align-items: center;\n"
         << "            justify-content: center;\n"
         << "            min-height: 100vh;\n"
         << "        }\n"
         << "        .error-container {\n"
         << "            text-align: center;\n"
         << "            padding: 40px;\n"
         << "            background: white;\n"
         << "            border-radius: 8px;\n"
         << "            box-shadow: 0 2px 10px rgba(0,0,0,0.1);\n"
         << "            max-width: 500px;\n"
         << "        }\n"
         << "        .error-code {\n"
         << "            font-size: 6em;\n"
         << "            font-weight: bold;\n"
         << "            color: #dc3545;\n"
         << "            margin: 0;\n"
         << "            line-height: 1;\n"
         << "        }\n"
         << "        .error-message {\n"
         << "            font-size: 1.5em;\n"
         << "            color: #333;\n"
         << "            margin: 20px 0;\n"
         << "        }\n"
         << "        .error-description {\n"
         << "            color: #6c757d;\n"
         << "            margin: 20px 0;\n"
         << "            line-height: 1.6;\n"
         << "        }\n"
         << "        .back-link {\n"
         << "            display: inline-block;\n"
         << "            margin-top: 20px;\n"
         << "            padding: 10px 20px;\n"
         << "            background: #007bff;\n"
         << "            color: white;\n"
         << "            text-decoration: none;\n"
         << "            border-radius: 4px;\n"
         << "            transition: background 0.3s;\n"
         << "        }\n"
         << "        .back-link:hover {\n"
         << "            background: #0056b3;\n"
         << "        }\n"
         << "    </style>\n"
         << "</head>\n"
         << "<body>\n"
         << "    <div class=\"error-container\">\n"
         << "        <div class=\"error-code\">" << statusCode << "</div>\n"
         << "        <div class=\"error-message\">" << getStatusReason(statusCode) << "</div>\n"
         << "        <div class=\"error-description\">" << escapeHtml(message) << "</div>\n"
         << "        <a href=\"/\" class=\"back-link\">Go to Homepage</a>\n"
         << "    </div>\n"
         << "</body>\n"
         << "</html>";
    
    return html.str();
}

std::string ErrorHandler::getGenericErrorMessage(int statusCode) const {
    switch (statusCode) {
        case 400:
            return "The request could not be understood by the server.";
        case 401:
            return "You must be authenticated to access this resource.";
        case 403:
            return "You do not have permission to access this resource.";
        case 404:
            return "The requested resource was not found.";
        case 405:
            return "The request method is not allowed for this resource.";
        case 422:
            return "The request data could not be processed.";
        case 500:
            return "An internal server error occurred. Please try again later.";
        case 502:
            return "Bad gateway. The server received an invalid response.";
        case 503:
            return "The service is temporarily unavailable. Please try again later.";
        default:
            if (statusCode >= 500) {
                return "A server error occurred. Please try again later.";
            } else if (statusCode >= 400) {
                return "There was a problem with your request.";
            } else {
                return "An error occurred while processing your request.";
            }
    }
}

std::string ErrorHandler::getStatusReason(int statusCode) const {
    switch (statusCode) {
        case 400: return "Bad Request";
        case 401: return "Unauthorized";
        case 403: return "Forbidden";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 422: return "Unprocessable Entity";
        case 500: return "Internal Server Error";
        case 502: return "Bad Gateway";
        case 503: return "Service Unavailable";
        default:
            if (statusCode >= 500) {
                return "Server Error";
            } else if (statusCode >= 400) {
                return "Client Error";
            } else {
                return "Error";
            }
    }
}

std::string ErrorHandler::escapeHtml(const std::string& text) const {
    std::string escaped;
    escaped.reserve(text.length());
    
    for (char c : text) {
        switch (c) {
            case '<':
                escaped += "&lt;";
                break;
            case '>':
                escaped += "&gt;";
                break;
            case '&':
                escaped += "&amp;";
                break;
            case '"':
                escaped += "&quot;";
                break;
            case '\'':
                escaped += "&#39;";
                break;
            default:
                escaped += c;
                break;
        }
    }
    
    return escaped;
}

} // namespace PocoWebFramework
