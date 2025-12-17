#include "HomeController.cpp"
#include "../../src/ViewEngine.h"
#include <Poco/JSON/Object.h>
#include <iostream>

void HomeController::index(const std::map<std::string, std::string>& params) {
    (void)params; // Unused in this action
    
    // Prepare data for the view
    PocoWebFramework::ViewData data;
    data["title"] = "Welcome to Poco Web Framework";
    data["heading"] = "Welcome to Poco Web Framework!";
    data["message"] = "This is a complete example application demonstrating the MVC architecture.";
    data["framework_version"] = "1.0.0";
    
    // Track page views in session
    try {
        auto& sess = session();
        int views = 0;
        if (sess.has(sess.getId(), "page_views")) {
            views = sess.get(sess.getId(), "page_views").convert<int>();
        }
        views++;
        sess.set(sess.getId(), "page_views", views);
        data["page_views"] = std::to_string(views);
    } catch (const std::exception& e) {
        std::cerr << "Session error: " << e.what() << std::endl;
        data["page_views"] = "N/A";
    }
    
    // Render the view
    render("home", data);
}

void HomeController::about(const std::map<std::string, std::string>& params) {
    (void)params;
    
    PocoWebFramework::ViewData data;
    data["title"] = "About - Poco Web Framework";
    data["heading"] = "About This Framework";
    data["description"] = "A modern C++ web framework built on Poco libraries.";
    
    render("about", data);
}

void HomeController::contact(const std::map<std::string, std::string>& params) {
    (void)params;
    
    PocoWebFramework::ViewData data;
    data["title"] = "Contact Us";
    data["heading"] = "Get in Touch";
    data["message"] = "";
    
    render("contact", data);
}

void HomeController::submitContact(const std::map<std::string, std::string>& params) {
    (void)params;
    
    // Get form data
    std::string name = post("name", "");
    std::string email = post("email", "");
    std::string message = post("message", "");
    
    // Simple validation
    if (name.empty() || email.empty() || message.empty()) {
        PocoWebFramework::ViewData data;
        data["title"] = "Contact Us";
        data["heading"] = "Get in Touch";
        data["message"] = "Error: All fields are required!";
        data["error"] = "true";
        render("contact", data);
        return;
    }
    
    // In a real application, you would save to database or send email
    std::cout << "Contact form submitted:" << std::endl;
    std::cout << "  Name: " << name << std::endl;
    std::cout << "  Email: " << email << std::endl;
    std::cout << "  Message: " << message << std::endl;
    
    // Show success message
    PocoWebFramework::ViewData data;
    data["title"] = "Thank You!";
    data["heading"] = "Message Sent";
    data["message"] = "Thank you for contacting us, " + name + "! We'll get back to you soon.";
    data["success"] = "true";
    render("contact", data);
}

void HomeController::apiInfo(const std::map<std::string, std::string>& params) {
    (void)params;
    
    // Create JSON response
    Poco::JSON::Object jsonData;
    jsonData.set("framework", "Poco Web Framework");
    jsonData.set("version", "1.0.0");
    jsonData.set("language", "C++");
    jsonData.set("status", "running");
    
    Poco::JSON::Array features;
    features.add("MVC Architecture");
    features.add("Routing");
    features.add("Template Engine");
    features.add("ORM/Active Record");
    features.add("Session Management");
    features.add("Security Features");
    jsonData.set("features", features);
    
    json(jsonData);
}

void HomeController::notFound(const std::map<std::string, std::string>& params) {
    (void)params;
    
    PocoWebFramework::ViewData data;
    data["title"] = "404 - Page Not Found";
    data["heading"] = "404 - Page Not Found";
    data["message"] = "The page you are looking for does not exist.";
    
    _response->setStatus(404);
    render("error", data);
}
