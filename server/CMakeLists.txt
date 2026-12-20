add_executable(image_server main.cpp)

target_include_directories(image_server PRIVATE
    ${sockpp_SOURCE_DIR}/include
)

target_link_libraries(image_server PRIVATE sockpp-static)