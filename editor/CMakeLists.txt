add_executable(VanguardEditor
    src/main.cpp
    src/Layers/EditorLayer.cpp
)

target_link_libraries(VanguardEditor
    PRIVATE VanguardEngine
)

target_include_directories(VanguardEditor
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)