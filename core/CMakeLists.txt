# core/CMakeLists.txt
add_library(mmac_core STATIC
    src/address.cpp
    src/dhcp.cpp
    src/interface.cpp
    src/network.cpp
    src/rotator.cpp
    src/store.cpp
    src/util.cpp
)

target_include_directories(mmac_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(mmac_core PUBLIC cxx_std_17)
target_link_libraries(mmac_core PRIVATE project_options)

install(TARGETS mmac_core
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)