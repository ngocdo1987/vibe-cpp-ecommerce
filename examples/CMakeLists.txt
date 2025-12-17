# Example application demonstrating Poco Web Framework features
add_executable(ExampleApp
    main.cpp
    controllers/HomeController.cpp
    controllers/HomeController_impl.cpp
    models/User.cpp
)

# Link framework library
target_link_libraries(ExampleApp
    PRIVATE
        poco_web_framework
)

# Set output name
set_target_properties(ExampleApp PROPERTIES
    OUTPUT_NAME "ExampleApp"
)

# Copy configuration files to build directory
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/config)
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/config/app.yaml
    ${CMAKE_CURRENT_BINARY_DIR}/examples/config/app.yaml
    COPYONLY
)

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/config/app.development.yaml
    ${CMAKE_CURRENT_BINARY_DIR}/examples/config/app.development.yaml
    COPYONLY
)

# Copy views directory to build directory
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/views
     DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/examples)

# Copy schema file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/schema.sql
    ${CMAKE_CURRENT_BINARY_DIR}/examples/schema.sql
    COPYONLY
)

# Create storage directories
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/storage)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/storage/logs)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/storage/sessions)
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/examples/storage/uploads)

# Copy README
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/README.md
    ${CMAKE_CURRENT_BINARY_DIR}/examples/README.md
    COPYONLY
)

# Installation rules (optional)
install(TARGETS ExampleApp
    RUNTIME DESTINATION bin
)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/config
    DESTINATION share/poco-web-framework/examples
)

install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/views
    DESTINATION share/poco-web-framework/examples
)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/README.md
    DESTINATION share/poco-web-framework/examples
)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/schema.sql
    DESTINATION share/poco-web-framework/examples
)

# Authorization Policies Example
add_executable(authorization_policies_example
    authorization_policies_example.cpp
)

target_link_libraries(authorization_policies_example
    PRIVATE
        poco_web_framework
)

set_target_properties(authorization_policies_example PROPERTIES
    OUTPUT_NAME "authorization_policies_example"
)

# Authorization Scenarios Example
add_executable(authorization_scenarios_example
    authorization_scenarios_example.cpp
)

target_link_libraries(authorization_scenarios_example
    PRIVATE
        poco_web_framework
)

set_target_properties(authorization_scenarios_example PROPERTIES
    OUTPUT_NAME "authorization_scenarios_example"
)
