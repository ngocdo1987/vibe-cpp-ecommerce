# Quick Start Guide

Get the Poco Web Framework example application up and running in minutes!

## Prerequisites

Before you begin, ensure you have:

- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- CMake 3.10 or higher
- Poco C++ Libraries (Foundation, Net, Util, JSON, Data, DataSQLite)
- yaml-cpp library
- Google Test (for running tests)
- RapidCheck (for property-based tests)

## Quick Build & Run

### 1. Clone and Build

```bash
# Navigate to project root
cd poco-web-framework

# Create build directory
mkdir build && cd build

# Configure
cmake ..

# Build
cmake --build .

# Or for faster parallel build
cmake --build . -j4
```

### 2. Run the Example

```bash
# From the build directory
./examples/ExampleApp

# Or specify production mode
./examples/ExampleApp production
```

### 3. Open Your Browser

Navigate to: **http://localhost:8080**

You should see the Poco Web Framework welcome page!

## What's Included

The example application demonstrates:

✅ **Home Page** (`/`) - Framework overview with session tracking  
✅ **About Page** (`/about`) - Detailed framework information  
✅ **Contact Form** (`/contact`) - Form handling with validation  
✅ **JSON API** (`/api/info`) - RESTful API endpoint  
✅ **404 Handler** - Custom error pages  

## Project Structure

```
examples/
├── config/              # Configuration files
├── controllers/         # Application controllers
├── models/             # Data models
├── views/              # HTML templates
├── storage/            # Runtime data (logs, sessions)
├── main.cpp            # Application entry point
└── README.md           # Detailed documentation
```

## Configuration

### Development Mode (Default)

- Debug logging enabled
- Detailed error messages
- Template caching disabled
- Runs on port 8080

### Production Mode

```bash
./examples/ExampleApp production
```

- Info-level logging
- Generic error messages
- Template caching enabled
- Optimized for performance

## Common Tasks

### Add a New Route

Edit `main.cpp`:

```cpp
app.route("GET", "/my-page", "HomeController", "myPage");
```

### Create a New View

Create `views/my_page.html`:

```html
{% extends "layout" %}
{% block content %}
<h1>My Page</h1>
<p>Hello, World!</p>
{% endblock %}
```

### Add Controller Action

Edit `controllers/HomeController_impl.cpp`:

```cpp
void HomeController::myPage(const std::map<std::string, std::string>& params) {
    ViewData data;
    data["title"] = "My Page";
    render("my_page", data);
}
```

## Database Setup (Optional)

If you want to use the User model:

```bash
# From the build directory
sqlite3 examples/database.db < examples/schema.sql
```

Update `examples/config/app.yaml`:

```yaml
database:
  driver: "sqlite"
  database: "./examples/database.db"
```

## Troubleshooting

### Port Already in Use

Change the port in `config/app.yaml`:

```yaml
server:
  port: 8081  # Use a different port
```

### Views Not Found

Ensure the views path is correct in configuration:

```yaml
views:
  path: "./examples/views"
```

### Build Errors

Make sure all dependencies are installed:

```bash
# Ubuntu/Debian
sudo apt-get install libpoco-dev libyaml-cpp-dev

# macOS
brew install poco yaml-cpp

# Windows
# Use vcpkg: vcpkg install poco yaml-cpp
```

## Next Steps

1. 📖 Read the full [README.md](README.md)
2. 🔍 Explore the [design document](../.kiro/specs/poco-web-framework/design.md)
3. ✅ Check out the [requirements](../.kiro/specs/poco-web-framework/requirements.md)
4. 🧪 Run the test suite: `cd build && ctest`
5. 🚀 Build your own application!

## Getting Help

- Check the documentation in `.kiro/specs/poco-web-framework/`
- Review the example code in `examples/`
- Look at the test files in `tests/` for usage examples

## License

Part of the Poco Web Framework project.

---

**Happy Coding! 🎉**
