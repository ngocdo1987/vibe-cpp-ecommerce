# Poco Web Framework - Example Application

This is a complete example application demonstrating the features and capabilities of the Poco Web Framework.

## Features Demonstrated

This example application showcases:

- **MVC Architecture**: Clean separation of concerns with Models, Views, and Controllers
- **Routing**: Multiple routes with different HTTP methods
- **Template Engine**: Views with layouts, partials, and variable injection
- **Session Management**: Page view tracking using sessions
- **Form Handling**: Contact form with POST data processing
- **JSON API**: RESTful API endpoint returning JSON
- **Error Handling**: Custom 404 page
- **Configuration**: Environment-based configuration (development/production)

## Directory Structure

```
examples/
├── config/
│   ├── app.yaml              # Base configuration
│   └── app.development.yaml  # Development overrides
├── controllers/
│   ├── HomeController.cpp    # Controller header
│   └── HomeController_impl.cpp # Controller implementation
├── models/
│   └── User.cpp              # Example User model
├── views/
│   ├── layout.html           # Main layout template
│   ├── header.html           # Header partial
│   ├── footer.html           # Footer partial
│   ├── home.html             # Home page view
│   ├── about.html            # About page view
│   ├── contact.html          # Contact form view
│   └── error.html            # Error page view
├── main.cpp                  # Application entry point
└── CMakeLists.txt            # Build configuration
```

## Building the Example

From the project root directory:

```bash
# Create build directory
mkdir -p build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build .

# Or on Windows with Visual Studio
cmake --build . --config Release
```

## Running the Example

### Development Mode (default)

```bash
# From the build directory
./examples/ExampleApp

# Or specify environment explicitly
./examples/ExampleApp development
```

### Production Mode

```bash
./examples/ExampleApp production
```

The server will start on `http://localhost:8080` by default.

## Available Routes

Once the server is running, you can access:

- **GET /** - Home page with framework information
- **GET /about** - About page describing the framework
- **GET /contact** - Contact form
- **POST /contact/submit** - Submit contact form
- **GET /api/info** - JSON API endpoint with framework info

## Configuration

### Base Configuration (config/app.yaml)

Contains production settings:
- Server host and port
- Database connection
- Session configuration
- Security settings
- Logging configuration
- Views path

### Development Configuration (config/app.development.yaml)

Overrides for development:
- Debug mode enabled
- Verbose logging
- Template caching disabled

## Controllers

### HomeController

The main controller demonstrating:

- **index()** - Renders home page with session tracking
- **about()** - Renders about page
- **contact()** - Displays contact form
- **submitContact()** - Processes form submission
- **apiInfo()** - Returns JSON response
- **notFound()** - Custom 404 handler

## Models

### User Model

Example Active Record model showing:
- Table name definition
- Attribute getters/setters
- Custom query methods (findByUsername, findByEmail)
- Database operations (save, delete, find)

## Views

### Layout System

The example uses a layout-based template system:

1. **layout.html** - Main layout with header, content block, and footer
2. **header.html** - Navigation partial included in layout
3. **footer.html** - Footer partial included in layout
4. **Page views** - Extend the layout and fill the content block

### Template Syntax

- `{{ variable }}` - Variable injection
- `{% extends "layout" %}` - Extend a layout
- `{% block content %}...{% endblock %}` - Define content blocks
- `{% include "partial" %}` - Include partial views

## Session Management

The home page demonstrates session usage by tracking page views:

```cpp
auto& sess = session();
int views = sess.get(sess.getId(), "page_views").convert<int>();
views++;
sess.set(sess.getId(), "page_views", views);
```

## Form Handling

The contact form shows POST data handling:

```cpp
std::string name = post("name", "");
std::string email = post("email", "");
std::string message = post("message", "");
```

## JSON API

The `/api/info` endpoint demonstrates JSON responses:

```cpp
Poco::JSON::Object jsonData;
jsonData.set("framework", "Poco Web Framework");
jsonData.set("version", "1.0.0");
json(jsonData);
```

## Extending the Example

To add new features:

1. **Add a new route** in `main.cpp`:
   ```cpp
   app.route("GET", "/new-page", "HomeController", "newPage");
   ```

2. **Add controller action** in `HomeController_impl.cpp`:
   ```cpp
   void HomeController::newPage(const std::map<std::string, std::string>& params) {
       ViewData data;
       data["title"] = "New Page";
       render("new_page", data);
   }
   ```

3. **Create view template** at `views/new_page.html`:
   ```html
   {% extends "layout" %}
   {% block content %}
   <h1>New Page</h1>
   {% endblock %}
   ```

4. **Register the action** in `main.cpp`:
   ```cpp
   app.registerAction("HomeController", "newPage",
       [](void* controller, const std::map<std::string, std::string>& params) {
           static_cast<HomeController*>(controller)->newPage(params);
       });
   ```

## Troubleshooting

### Server won't start

- Check if port 8080 is already in use
- Verify configuration files exist in `examples/config/`
- Check file permissions for log and session directories

### Views not rendering

- Ensure views path is correct in configuration
- Check that view files exist in `examples/views/`
- Verify template syntax is correct

### Database errors

- The example uses SQLite by default
- Ensure database file path is writable
- Check database connection settings in config

## Next Steps

- Explore the framework source code in `src/`
- Read the design document at `.kiro/specs/poco-web-framework/design.md`
- Check the requirements at `.kiro/specs/poco-web-framework/requirements.md`
- Review the test suite in `tests/`

## License

This example application is part of the Poco Web Framework project.
