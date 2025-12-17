#include <gtest/gtest.h>
#include "ViewEngine.h"
#include <fstream>
#include <filesystem>

using namespace PocoWebFramework;

// Test fixture for ViewEngine tests
class ViewEngineTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Create test views directory
        testViewsDir = "test_views_" + std::to_string(std::time(nullptr));
        std::filesystem::create_directories(testViewsDir);
    }
    
    void TearDown() override {
        // Clean up test files
        if (std::filesystem::exists(testViewsDir)) {
            std::filesystem::remove_all(testViewsDir);
        }
    }
    
    std::string testViewsDir;
    
    // Helper to create a test template file
    void createTemplate(const std::string& name, const std::string& content) {
        std::string filePath = testViewsDir + "/" + name + ".html";
        std::ofstream file(filePath);
        file << content;
        file.close();
    }
};

// Unit test: Constructor with valid path
TEST_F(ViewEngineTest, ConstructorWithValidPath) {
    EXPECT_NO_THROW({
        ViewEngine engine(testViewsDir);
        EXPECT_EQ(engine.getViewsPath(), testViewsDir);
    });
}

// Unit test: Constructor with invalid path throws exception
TEST_F(ViewEngineTest, ConstructorWithInvalidPathThrows) {
    EXPECT_THROW({
        ViewEngine engine("nonexistent_directory_12345");
    }, std::runtime_error);
}

// Unit test: Load template from disk
TEST_F(ViewEngineTest, LoadTemplateFromDisk) {
    createTemplate("test", "<h1>Hello World</h1>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("test");
    
    EXPECT_EQ(result, "<h1>Hello World</h1>");
}

// Unit test: Template not found throws exception with template path
// Requirement 4.5: WHEN a template file does not exist THEN the View Engine 
// SHALL throw an exception with the missing template path
TEST_F(ViewEngineTest, TemplateNotFoundThrows) {
    ViewEngine engine(testViewsDir);
    
    try {
        engine.render("nonexistent");
        FAIL() << "Expected std::runtime_error to be thrown";
    } catch (const std::runtime_error& e) {
        std::string errorMsg = e.what();
        // Verify the exception message contains the template name
        EXPECT_NE(errorMsg.find("nonexistent"), std::string::npos) 
            << "Error message should contain template name 'nonexistent'";
        // Verify the exception message contains path information
        EXPECT_NE(errorMsg.find("Searched for"), std::string::npos) 
            << "Error message should contain path information";
    } catch (...) {
        FAIL() << "Expected std::runtime_error, but got different exception type";
    }
}

// Unit test: Template caching
TEST_F(ViewEngineTest, TemplateCaching) {
    createTemplate("cached", "<p>Original content</p>");
    
    ViewEngine engine(testViewsDir);
    
    // First render - loads from disk
    std::string result1 = engine.render("cached");
    EXPECT_EQ(result1, "<p>Original content</p>");
    
    // Modify the file on disk
    createTemplate("cached", "<p>Modified content</p>");
    
    // Second render - should use cached version
    std::string result2 = engine.render("cached");
    EXPECT_EQ(result2, "<p>Original content</p>");
    
    // Clear cache and render again - should load new content
    engine.clearCache();
    std::string result3 = engine.render("cached");
    EXPECT_EQ(result3, "<p>Modified content</p>");
}

// Unit test: Variable injection
TEST_F(ViewEngineTest, VariableInjection) {
    createTemplate("vars", "<h1>Hello {{ name }}</h1><p>Age: {{ age }}</p>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["name"] = "John";
    data["age"] = "30";
    
    std::string result = engine.render("vars", data);
    
    EXPECT_NE(result.find("Hello John"), std::string::npos);
    EXPECT_NE(result.find("Age: 30"), std::string::npos);
}

// Unit test: Missing variables are replaced with empty string
TEST_F(ViewEngineTest, MissingVariablesEmpty) {
    createTemplate("missing", "<p>{{ existing }} and {{ missing }}</p>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["existing"] = "value";
    
    std::string result = engine.render("missing", data);
    
    EXPECT_NE(result.find("value"), std::string::npos);
    EXPECT_EQ(result.find("{{ missing }}"), std::string::npos);
}

// Unit test: Template with no variables
TEST_F(ViewEngineTest, TemplateWithNoVariables) {
    createTemplate("static", "<html><body><h1>Static Content</h1></body></html>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("static");
    
    EXPECT_EQ(result, "<html><body><h1>Static Content</h1></body></html>");
}

// Unit test: Variable with whitespace in placeholder
TEST_F(ViewEngineTest, VariableWithWhitespace) {
    createTemplate("whitespace", "<p>{{  name  }}</p>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["name"] = "Test";
    
    std::string result = engine.render("whitespace", data);
    
    EXPECT_NE(result.find("Test"), std::string::npos);
}

// Unit test: Multiple occurrences of same variable
TEST_F(ViewEngineTest, MultipleOccurrencesOfSameVariable) {
    createTemplate("multiple", "<p>{{ name }}</p><p>{{ name }}</p>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["name"] = "Repeated";
    
    std::string result = engine.render("multiple", data);
    
    // Count occurrences of "Repeated"
    size_t count = 0;
    size_t pos = 0;
    while ((pos = result.find("Repeated", pos)) != std::string::npos) {
        count++;
        pos++;
    }
    
    EXPECT_EQ(count, 2);
}

// Unit test: Clear cache functionality
TEST_F(ViewEngineTest, ClearCache) {
    createTemplate("clear", "<p>Content</p>");
    
    ViewEngine engine(testViewsDir);
    
    // Load template into cache
    engine.render("clear");
    
    // Clear cache
    EXPECT_NO_THROW(engine.clearCache());
    
    // Should still be able to render (loads from disk again)
    std::string result = engine.render("clear");
    EXPECT_EQ(result, "<p>Content</p>");
}

// Unit test: Set layout
TEST_F(ViewEngineTest, SetLayout) {
    ViewEngine engine(testViewsDir);
    
    EXPECT_NO_THROW(engine.setLayout("main"));
}

// Unit test: Partial view inclusion with single quotes
TEST_F(ViewEngineTest, PartialViewInclusionSingleQuotes) {
    createTemplate("header", "<header>Site Header</header>");
    createTemplate("page", "<html>{% include 'header' %}<body>Content</body></html>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<header>Site Header</header>"), std::string::npos);
    EXPECT_NE(result.find("<body>Content</body>"), std::string::npos);
    EXPECT_EQ(result.find("{% include"), std::string::npos); // Include directive should be replaced
}

// Unit test: Partial view inclusion with double quotes
TEST_F(ViewEngineTest, PartialViewInclusionDoubleQuotes) {
    createTemplate("footer", "<footer>Copyright 2024</footer>");
    createTemplate("page", "<html><body>Content</body>{% include \"footer\" %}</html>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<footer>Copyright 2024</footer>"), std::string::npos);
    EXPECT_EQ(result.find("{% include"), std::string::npos);
}

// Unit test: Multiple partial inclusions
TEST_F(ViewEngineTest, MultiplePartialInclusions) {
    createTemplate("header", "<header>Header</header>");
    createTemplate("footer", "<footer>Footer</footer>");
    createTemplate("page", "{% include 'header' %}<main>Content</main>{% include 'footer' %}");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<header>Header</header>"), std::string::npos);
    EXPECT_NE(result.find("<main>Content</main>"), std::string::npos);
    EXPECT_NE(result.find("<footer>Footer</footer>"), std::string::npos);
}

// Unit test: Partial with variables
TEST_F(ViewEngineTest, PartialWithVariables) {
    createTemplate("greeting", "<p>Hello {{ name }}</p>");
    createTemplate("page", "<div>{% include 'greeting' %}</div>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["name"] = "Alice";
    
    std::string result = engine.render("page", data);
    
    EXPECT_NE(result.find("Hello Alice"), std::string::npos);
}

// Unit test: Nested partial inclusions (recursive)
TEST_F(ViewEngineTest, NestedPartialInclusions) {
    createTemplate("inner", "<span>Inner Content</span>");
    createTemplate("middle", "<div>{% include 'inner' %}</div>");
    createTemplate("outer", "<section>{% include 'middle' %}</section>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("outer");
    
    EXPECT_NE(result.find("<section>"), std::string::npos);
    EXPECT_NE(result.find("<div>"), std::string::npos);
    EXPECT_NE(result.find("<span>Inner Content</span>"), std::string::npos);
}

// Unit test: Partial with whitespace in include directive
TEST_F(ViewEngineTest, PartialWithWhitespaceInDirective) {
    createTemplate("nav", "<nav>Navigation</nav>");
    createTemplate("page", "{%  include  \"nav\"  %}<main>Content</main>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<nav>Navigation</nav>"), std::string::npos);
}

// Unit test: Partial not found throws exception with template path
// Requirement 4.5: WHEN a template file does not exist THEN the View Engine 
// SHALL throw an exception with the missing template path
TEST_F(ViewEngineTest, PartialNotFoundThrows) {
    createTemplate("page", "{% include 'nonexistent' %}");
    
    ViewEngine engine(testViewsDir);
    
    try {
        engine.render("page");
        FAIL() << "Expected std::runtime_error to be thrown";
    } catch (const std::runtime_error& e) {
        std::string errorMsg = e.what();
        // Verify the exception message contains the partial template name
        EXPECT_NE(errorMsg.find("nonexistent"), std::string::npos) 
            << "Error message should contain partial template name 'nonexistent'";
        // Verify the exception message contains path information
        EXPECT_NE(errorMsg.find("Searched for"), std::string::npos) 
            << "Error message should contain path information";
    } catch (...) {
        FAIL() << "Expected std::runtime_error, but got different exception type";
    }
}

// Unit test: Partial with both variables and nested partials
TEST_F(ViewEngineTest, PartialWithVariablesAndNestedPartials) {
    createTemplate("title", "<h1>{{ title }}</h1>");
    createTemplate("header", "<header>{% include 'title' %}<p>{{ subtitle }}</p></header>");
    createTemplate("page", "{% include 'header' %}<main>{{ content }}</main>");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["title"] = "My Page";
    data["subtitle"] = "Welcome";
    data["content"] = "Page content here";
    
    std::string result = engine.render("page", data);
    
    EXPECT_NE(result.find("<h1>My Page</h1>"), std::string::npos);
    EXPECT_NE(result.find("<p>Welcome</p>"), std::string::npos);
    EXPECT_NE(result.find("<main>Page content here</main>"), std::string::npos);
}

// Unit test: Layout with extends directive
TEST_F(ViewEngineTest, LayoutWithExtendsDirective) {
    createTemplate("layout", "<html><head><title>Site</title></head><body>{% block content %}Default Content{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'layout' %}{% block content %}<h1>Page Content</h1>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<html>"), std::string::npos);
    EXPECT_NE(result.find("<h1>Page Content</h1>"), std::string::npos);
    EXPECT_EQ(result.find("Default Content"), std::string::npos);
    EXPECT_EQ(result.find("{% extends"), std::string::npos);
    EXPECT_EQ(result.find("{% block"), std::string::npos);
}

// Unit test: Layout with multiple blocks
TEST_F(ViewEngineTest, LayoutWithMultipleBlocks) {
    createTemplate("layout", "<html><head>{% block head %}<title>Default</title>{% endblock %}</head><body>{% block content %}Default Body{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'layout' %}{% block head %}<title>My Page</title>{% endblock %}{% block content %}<p>My Content</p>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<title>My Page</title>"), std::string::npos);
    EXPECT_NE(result.find("<p>My Content</p>"), std::string::npos);
    EXPECT_EQ(result.find("Default"), std::string::npos);
}

// Unit test: Layout with default block content
TEST_F(ViewEngineTest, LayoutWithDefaultBlockContent) {
    createTemplate("layout", "<html><body>{% block header %}<h1>Default Header</h1>{% endblock %}{% block content %}{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'layout' %}{% block content %}<p>Page Content</p>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    // Should use default header from layout since page doesn't override it
    EXPECT_NE(result.find("<h1>Default Header</h1>"), std::string::npos);
    EXPECT_NE(result.find("<p>Page Content</p>"), std::string::npos);
}

// Unit test: Layout with variables in blocks
TEST_F(ViewEngineTest, LayoutWithVariablesInBlocks) {
    createTemplate("layout", "<html><head><title>{% block title %}{{ siteName }}{% endblock %}</title></head><body>{% block content %}{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'layout' %}{% block content %}<h1>{{ pageTitle }}</h1>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    ViewData data;
    data["siteName"] = "My Site";
    data["pageTitle"] = "Welcome";
    
    std::string result = engine.render("page", data);
    
    EXPECT_NE(result.find("<title>My Site</title>"), std::string::npos);
    EXPECT_NE(result.find("<h1>Welcome</h1>"), std::string::npos);
}

// Unit test: Layout with partials in blocks
TEST_F(ViewEngineTest, LayoutWithPartialsInBlocks) {
    createTemplate("nav", "<nav>Navigation</nav>");
    createTemplate("layout", "<html><body>{% block content %}{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'layout' %}{% block content %}{% include 'nav' %}<main>Content</main>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("page");
    
    EXPECT_NE(result.find("<nav>Navigation</nav>"), std::string::npos);
    EXPECT_NE(result.find("<main>Content</main>"), std::string::npos);
}

// Unit test: Template without extends uses no layout
TEST_F(ViewEngineTest, TemplateWithoutExtendsUsesNoLayout) {
    createTemplate("layout", "<html><body>{% block content %}{% endblock %}</body></html>");
    createTemplate("standalone", "<div>Standalone Content</div>");
    
    ViewEngine engine(testViewsDir);
    std::string result = engine.render("standalone");
    
    // Should not include layout wrapper
    EXPECT_EQ(result.find("<html>"), std::string::npos);
    EXPECT_NE(result.find("<div>Standalone Content</div>"), std::string::npos);
}

// Unit test: Set default layout
TEST_F(ViewEngineTest, SetDefaultLayout) {
    createTemplate("layout", "<html><body>{% block content %}{% endblock %}</body></html>");
    createTemplate("page", "{% block content %}<p>Page Content</p>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    engine.setLayout("layout");
    
    std::string result = engine.render("page");
    
    // Should use default layout even without extends directive
    EXPECT_NE(result.find("<html>"), std::string::npos);
    EXPECT_NE(result.find("<p>Page Content</p>"), std::string::npos);
}

// Unit test: Extends directive overrides default layout
TEST_F(ViewEngineTest, ExtendsDirectiveOverridesDefaultLayout) {
    createTemplate("default_layout", "<html><body>DEFAULT: {% block content %}{% endblock %}</body></html>");
    createTemplate("custom_layout", "<html><body>CUSTOM: {% block content %}{% endblock %}</body></html>");
    createTemplate("page", "{% extends 'custom_layout' %}{% block content %}<p>Content</p>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    engine.setLayout("default_layout");
    
    std::string result = engine.render("page");
    
    // Should use custom_layout from extends, not default_layout
    EXPECT_NE(result.find("CUSTOM:"), std::string::npos);
    EXPECT_EQ(result.find("DEFAULT:"), std::string::npos);
}

// Unit test: Layout not found throws exception with template path
// Requirement 4.5: WHEN a template file does not exist THEN the View Engine 
// SHALL throw an exception with the missing template path
TEST_F(ViewEngineTest, LayoutNotFoundThrows) {
    createTemplate("page", "{% extends 'nonexistent_layout' %}{% block content %}<p>Content</p>{% endblock %}");
    
    ViewEngine engine(testViewsDir);
    
    try {
        engine.render("page");
        FAIL() << "Expected std::runtime_error to be thrown";
    } catch (const std::runtime_error& e) {
        std::string errorMsg = e.what();
        // Verify the exception message contains the layout template name
        EXPECT_NE(errorMsg.find("nonexistent_layout"), std::string::npos) 
            << "Error message should contain layout template name 'nonexistent_layout'";
        // Verify the exception message contains path information
        EXPECT_NE(errorMsg.find("Searched for"), std::string::npos) 
            << "Error message should contain path information";
    } catch (...) {
        FAIL() << "Expected std::runtime_error, but got different exception type";
    }
}
