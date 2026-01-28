set(ENGINE_SOURCES
    src/Core/Engine.cpp
    src/Core/Application.cpp
    src/Core/Log.cpp
    src/Core/Input.cpp
    src/Core/Layer.cpp
    src/Core/LayerStack.cpp
)

# Platform-specific window implementation
if (WIN32)
    list(APPEND ENGINE_SOURCES
        src/Platform/Windows/WindowsWindow.cpp
        src/Platform/Windows/WindowsTime.cpp
    )
elseif (APPLE)
    list(APPEND ENGINE_SOURCES
        src/Platform/Mac/MacWindow.cpp
        src/Platform/Mac/MacTime.cpp
    )
elseif (UNIX)
    list(APPEND ENGINE_SOURCES
        src/Platform/Linux/LinuxWindow.cpp
        src/Platform/Linux/LinuxTime.cpp
    )
endif()



add_library(VanguardEngine ${ENGINE_SOURCES})

target_include_directories(VanguardEngine
    PUBLIC include
)

# GLFW options
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# spdlog options
set(SPDLOG_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SPDLOG_BUILD_BENCH OFF CACHE BOOL "" FORCE)
set(SPDLOG_FMT_EXTERNAL OFF CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/glfw ${CMAKE_BINARY_DIR}/third_party/glfw)
add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/spdlog ${CMAKE_BINARY_DIR}/third_party/spdlog)

target_link_libraries(VanguardEngine
    PRIVATE glfw
    PRIVATE spdlog
)