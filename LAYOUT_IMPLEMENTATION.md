# Layout Support Implementation

## Overview
Implemented layout support for the ViewEngine component, allowing templates to extend layouts and define content blocks.

## Features Implemented

### 1. Extends Directive
Templates can now extend a layout using:
```html
{% extends "layout_name" %}
```

### 2. Block Definitions
Templates and layouts can define blocks:
```html
{% block blockName %}
  Content here
{% endblock %}
```

### 3. Layout Rendering
- Templates extending a layout have their blocks injected into the layout structure
- Layouts can define default content for blocks
- If a template doesn't override a block, the layout's default content is used

## Implementation Details

### New Methods Added

#### `extractBlocks(const std::string& content)`
- Parses template content to find all block definitions
- Returns a map of block names to their content
- Uses regex pattern: `\{%\s*block\s+(\w+)\s*%\}([\s\S]*?)\{%\s*endblock\s*%\}`

#### `renderLayout(const std::string& layoutContent, const std::map<std::string, std::string>& blocks, const ViewData& data)`
- Takes layout content and block definitions
- Replaces block placeholders in layout with template blocks
- Falls back to default block content if template doesn't override
- Processes variables and partials after block injection

### Modified Methods

#### `render(const std::string& templateName, const ViewData& data)`
Enhanced to:
1. Check for `{% extends "layout_name" %}` directive
2. Extract layout name from directive or use default layout
3. Extract blocks from template content
4. Load layout template
5. Render layout with blocks injected
6. Process variables and partials

## Usage Examples

### Basic Layout Extension
```html
<!-- layout.html -->
<html>
  <body>
    {% block content %}Default content{% endblock %}
  </body>
</html>

<!-- page.html -->
{% extends "layout" %}
{% block content %}
  <h1>My Page</h1>
{% endblock %}
```

### Multiple Blocks
```html
<!-- layout.html -->
<html>
  <head>
    {% block head %}<title>Default</title>{% endblock %}
  </head>
  <body>
    {% block content %}{% endblock %}
  </body>
</html>

<!-- page.html -->
{% extends "layout" %}
{% block head %}<title>My Page</title>{% endblock %}
{% block content %}<p>Content here</p>{% endblock %}
```

### Default Layout
```cpp
ViewEngine engine("views");
engine.setLayout("main_layout");
// Now all templates without explicit extends will use main_layout
```

### Variables in Blocks
```html
<!-- page.html -->
{% extends "layout" %}
{% block content %}
  <h1>{{ pageTitle }}</h1>
  <p>{{ pageContent }}</p>
{% endblock %}
```

### Partials in Blocks
```html
<!-- page.html -->
{% extends "layout" %}
{% block content %}
  {% include "header" %}
  <main>Content</main>
  {% include "footer" %}
{% endblock %}
```

## Test Coverage

Added comprehensive unit tests covering:
- Basic layout extension with single block
- Multiple blocks in template and layout
- Default block content in layouts
- Variables in blocks
- Partials in blocks
- Templates without extends (no layout)
- Default layout via setLayout()
- Extends directive overriding default layout

## Requirements Satisfied

✅ **Requirement 4.4**: WHEN a template specifies a layout THEN the View Engine SHALL render the template content within the layout structure

## Related Files

- `src/ViewEngine.h` - Added method declarations
- `src/ViewEngine.cpp` - Implemented layout support
- `tests/ViewEngineTest.cpp` - Added comprehensive test cases
