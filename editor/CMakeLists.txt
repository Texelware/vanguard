add_executable(VanguardEditor
    src/main.cpp
    src/EditorModule.cpp
    src/EditorCamera.cpp
    src/Panels/AssetBrowserPanel.cpp
    src/Panels/ViewportPanel.cpp
    src/Panels/SceneHierarchyPanel.cpp
    src/Panels/PropertiesPanel.cpp
)

target_link_libraries(VanguardEditor
    PRIVATE VanguardEngine
)

target_include_directories(VanguardEditor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Copy assets folder to executable directory for runtime access
add_custom_command(TARGET VanguardEditor POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:VanguardEditor>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/config"
        "$<TARGET_FILE_DIR:VanguardEditor>/config"
    COMMENT "Copying assets and configs to output directory..."
)