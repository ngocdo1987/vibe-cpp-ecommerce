# Authentication Layout Template

## Overview

The authentication layout provides a dedicated, focused design for authentication pages (login, register, forgot password, etc.) that is separate from the main application layout.

## Files

### Core Layout
- **auth_layout.html** - Main authentication layout template with centered card design
- **auth_header.html** - Header partial for authentication pages
- **auth_footer.html** - Footer partial for authentication pages

### Authentication Pages
- **login.html** - Login form (extends auth_layout)

## Design Features

### Visual Design
- **Centered Card Layout**: Authentication forms appear in a centered card on a gradient background
- **Gradient Background**: Purple gradient (from #667eea to #764ba2) creates visual appeal
- **Clean White Card**: Form content appears in a clean white card with rounded corners and shadow
- **Responsive**: Adapts to mobile devices with appropriate padding and sizing

### Layout Structure
```
┌─────────────────────────────────────┐
│     Gradient Background (Full)      │
│  ┌───────────────────────────────┐  │
│  │      Auth Header (Purple)     │  │
│  │   🚀 Poco Web Framework       │  │
│  │   Secure Authentication       │  │
│  ├───────────────────────────────┤  │
│  │                               │  │
│  │      Auth Content (White)     │  │
│  │      [Form Content Here]      │  │
│  │                               │  │
│  ├───────────────────────────────┤  │
│  │   Auth Footer (Light Gray)    │  │
│  │   © 2024 | Back to Home       │  │
│  └───────────────────────────────┘  │
└─────────────────────────────────────┘
```

### Styling Components

#### Form Elements
- **Input Fields**: 2px border with focus states (purple border + shadow)
- **Labels**: Medium weight, dark gray color
- **Buttons**: Full-width gradient buttons with hover effects
- **Checkboxes**: Styled checkbox groups with proper alignment

#### Alert Messages
- **Success**: Green background (#c6f6d5)
- **Error**: Red background (#fed7d7)
- **Info**: Blue background (#bee3f8)

#### Utility Classes
- `.text-center` - Center align text
- `.mt-1`, `.mt-2` - Margin top utilities
- `.divider` - Horizontal divider with text
- `.link-secondary` - Secondary link styling (purple)
- `.checkbox-group` - Checkbox with label alignment

## Usage

### Creating a New Authentication Page

1. Create a new HTML file in `examples/views/`
2. Extend the auth_layout template:

```html
{% extends "auth_layout" %}

{% block content %}
<!-- Your form content here -->
{% endblock %}
```

### Example: Login Page

```html
{% extends "auth_layout" %}

{% block content %}
{% if error %}
<div class="alert alert-error">
    {{ error }}
</div>
{% endif %}

<form method="POST" action="/login">
    <input type="hidden" name="csrf_token" value="{{ csrf_token }}">
    
    <div class="form-group">
        <label for="identifier">Username or Email *</label>
        <input type="text" id="identifier" name="identifier" required>
    </div>
    
    <div class="form-group">
        <label for="password">Password *</label>
        <input type="password" id="password" name="password" required>
    </div>
    
    <button type="submit" class="btn">Sign In</button>
</form>
{% endblock %}
```

## Customization

### Changing Colors

The main colors are defined in the `<style>` section of `auth_layout.html`:

- **Primary Gradient**: `#667eea` to `#764ba2`
- **Background**: White (`#ffffff`)
- **Text**: Dark gray (`#333`)
- **Borders**: Light gray (`#e2e8f0`)

### Modifying Header/Footer

Edit the partial files:
- `auth_header.html` - Change branding, title, or subtitle
- `auth_footer.html` - Change copyright or links

### Responsive Breakpoints

Mobile styles activate at `max-width: 480px`:
- Reduced padding
- Smaller font sizes
- Adjusted spacing

## Requirements Satisfied

This implementation satisfies **Requirement 3.1** from the authentication specification:
- Provides a dedicated layout for authentication pages
- Includes common header and footer components
- Adds comprehensive styling for authentication forms
- Creates a professional, secure-looking authentication experience
