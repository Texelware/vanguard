set(ENGINE_SOURCES
    # Core engine
    src/Core/Engine.cpp
    src/Core/Log.cpp
    src/Core/UIStyleSet.cpp
    src/Core/Renderer.cpp
    src/Core/StandardPipeline.cpp
    src/Core/HDRenderPipeline.cpp
    # Platform abstraction
    src/Platform/FileSystem.cpp
    src/Platform/Vulkan/VulkanContext.cpp
    
    # UI Backend
    src/Core/UI/VulkanImGuiBackend.cpp
    
    # Module system
    src/Core/ModuleManager.cpp
    src/Core/Modules/CoreModule.cpp
    src/Core/Modules/UIModule.cpp
    src/Core/Modules/ProjectModule.cpp
    
    # Subsystem architecture
    src/Core/SubsystemManager.cpp
    src/Core/Subsystems/WindowSubsystem.cpp
    src/Core/Subsystems/InputSubsystem.cpp
    src/Core/Subsystems/UISubsystem.cpp
    src/Core/Subsystems/RenderingSubsystem.cpp
    src/Core/Subsystems/ProjectSubsystem.cpp
    src/Core/Subsystems/AssetRegistrySubsystem.cpp
)



# Platform-specific implementations
if (WIN32)
    list(APPEND ENGINE_SOURCES
        src/Platform/Windows/WindowsWindow.cpp
        src/Platform/Windows/WindowsTime.cpp
        src/Platform/Windows/WindowsFileSystem.cpp
        src/Platform/Windows/DX12Context.cpp
        src/Core/UI/DX12ImGuiBackend.cpp
    )
elseif (APPLE)
    list(APPEND ENGINE_SOURCES
        src/Platform/Mac/MacWindow.cpp
        src/Platform/Mac/MacTime.cpp
        src/Platform/Mac/MacFileSystem.cpp
    )
elseif (UNIX)
    list(APPEND ENGINE_SOURCES
        src/Platform/Linux/LinuxWindow.cpp
        src/Platform/Linux/LinuxTime.cpp
        src/Platform/Linux/LinuxFileSystem.cpp
    )
endif()

find_package(Vulkan REQUIRED)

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

# GLM Configuration
set(GLM_TEST_ENABLE OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/glm ${CMAKE_BINARY_DIR}/third_party/glm)

# NVRHI Configuration
set(NVRHI_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(NVRHI_WITH_RTXMU OFF CACHE BOOL "" FORCE)
set(NVRHI_WITH_DX11 OFF CACHE BOOL "" FORCE)
set(NVRHI_WITH_DX12 ON CACHE BOOL "" FORCE)
set(NVRHI_WITH_VULKAN ON CACHE BOOL "" FORCE)

add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/nvrhi ${CMAKE_BINARY_DIR}/third_party/nvrhi)


# ImGui Configuration
add_library(imgui 
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_draw.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_tables.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_widgets.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_demo.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_glfw.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_vulkan.cpp
)

target_include_directories(imgui
    PUBLIC
        ${CMAKE_SOURCE_DIR}/third_party/imgui
        ${CMAKE_SOURCE_DIR}/third_party/imgui/backends
        ${CMAKE_SOURCE_DIR}/third_party/IconFontCppHeaders
)

target_link_libraries(imgui
    PRIVATE glfw Vulkan::Vulkan
)

# Vanguard Engine Configuration
add_library(VanguardEngine ${ENGINE_SOURCES})

target_include_directories(VanguardEngine
    PUBLIC include
)

target_link_libraries(VanguardEngine
    PRIVATE glfw
    PUBLIC Vulkan::Vulkan
    PUBLIC spdlog
    PUBLIC imgui
    PUBLIC nvrhi
    PUBLIC glm
    PRIVATE nvrhi_vk
)

if (WIN32)
    # ImGui DX12 Backend
    target_sources(imgui PRIVATE 
        ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_dx12.cpp
    )
    target_link_libraries(imgui PRIVATE d3d12 d3dcompiler dxgi)

    # Engine DX12 Dependencies
    target_link_libraries(VanguardEngine 
        PRIVATE d3d12 d3dcompiler dxgi
        PUBLIC nvrhi_d3d12
    )
endif()
