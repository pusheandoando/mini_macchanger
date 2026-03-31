# cli/CMakeLists.txt
add_executable(mini_macchanger src/main.cpp)

target_link_libraries(mini_macchanger
    PRIVATE
        mmac_core
        project_options
)

install(TARGETS mini_macchanger
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)