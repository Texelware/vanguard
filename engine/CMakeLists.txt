set(ENGINE_SOURCES
    # Core engine
    src/Core/Engine.cpp
    src/Core/Log.cpp
    src/Core/UUID.cpp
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
    src/Core/Subsystems/AssetManagerSubsystem.cpp
    src/Core/Subsystems/WorldSubsystem.cpp
    src/Core/Scene.cpp
    src/Core/SceneSerializer.cpp
    src/Core/Assets/StaticMesh.cpp
    src/Core/Assets/StaticMeshLoader.cpp
    src/Core/Assets/Texture.cpp
    src/Core/Assets/TextureLoader.cpp
    src/Core/Assets/Shader.cpp
    src/Core/Assets/ShaderLoader.cpp
    src/Core/Assets/Material.cpp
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

# Assimp Configuration
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL_PDB OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/assimp ${CMAKE_BINARY_DIR}/third_party/assimp)

# DXC Configuration (Pre-built Binaries)
set(DXC_ROOT "${CMAKE_SOURCE_DIR}/third_party/dxc_bin")

if(WIN32)
    set(DXC_PLATFORM "windows")
    set(DXC_LIB_NAME "dxcompiler.lib")
    set(DXC_DLL_NAME "dxcompiler.dll")
    set(DXC_DXIL_NAME "dxil.dll")
    
    # Simple architecture detection
    if(CMAKE_SIZEOF_VOID_P EQUAL 8)
        set(DXC_ARCH "x64")
    else()
        set(DXC_ARCH "x86")
    endif()

    # Path construction
    set(DXC_INCLUDE_DIR "${DXC_ROOT}/include")
    set(DXC_LIB_DIR "${DXC_ROOT}/lib/${DXC_ARCH}-${DXC_PLATFORM}")
    set(DXC_BIN_DIR "${DXC_ROOT}/bin/${DXC_ARCH}-${DXC_PLATFORM}")
    
    # Create Imported Target
    add_library(dxcompiler SHARED IMPORTED)
    set_target_properties(dxcompiler PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${DXC_INCLUDE_DIR}"
        IMPORTED_IMPLIB "${DXC_LIB_DIR}/${DXC_LIB_NAME}"
        IMPORTED_LOCATION "${DXC_BIN_DIR}/${DXC_DLL_NAME}"
    )
endif()


# ImGui Configuration
add_library(imgui 
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_draw.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_tables.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_widgets.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_demo.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_glfw.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_vulkan.cpp
    ${CMAKE_SOURCE_DIR}/third_party/ImGuizmo/ImGuizmo.cpp
)

target_include_directories(imgui
    PUBLIC
        ${CMAKE_SOURCE_DIR}/third_party/imgui
        ${CMAKE_SOURCE_DIR}/third_party/imgui/backends
        ${CMAKE_SOURCE_DIR}/third_party/IconFontCppHeaders
        ${CMAKE_SOURCE_DIR}/third_party/ImGuizmo
)

target_link_libraries(imgui
    PRIVATE glfw Vulkan::Vulkan
)

# Vanguard Engine Configuration
add_library(VanguardEngine ${ENGINE_SOURCES})

target_include_directories(VanguardEngine
    PUBLIC include
    PRIVATE ${CMAKE_SOURCE_DIR}/third_party/stb_image
    PRIVATE ${CMAKE_SOURCE_DIR}/third_party/json/include
    PUBLIC ${CMAKE_SOURCE_DIR}/third_party/entt/src
)

target_link_libraries(VanguardEngine
    PRIVATE glfw
    PUBLIC Vulkan::Vulkan
    PUBLIC spdlog
    PUBLIC imgui
    PUBLIC nvrhi
    PUBLIC glm
    PRIVATE nvrhi_vk
    PRIVATE assimp::assimp
)

if (MSVC)
    target_compile_options(VanguardEngine PRIVATE /utf-8)
    target_compile_options(imgui PRIVATE /utf-8)
endif()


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
        PRIVATE dxcompiler
    )
    
    # Copy DXC DLLs
    add_custom_command(TARGET VanguardEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${DXC_BIN_DIR}/${DXC_DLL_NAME}"
        $<TARGET_FILE_DIR:VanguardEngine>
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${DXC_BIN_DIR}/${DXC_DXIL_NAME}"
        $<TARGET_FILE_DIR:VanguardEngine>
        COMMENT "Copying DXC binaries to output directory"
    )
endif()
