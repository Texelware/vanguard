add_executable(VanguardEditor
    src/main.cpp
)

target_link_libraries(VanguardEditor
    PRIVATE VanguardEngine
)