add_executable(image_client main.cpp)

target_include_directories(image_client PRIVATE
    ${sockpp_SOURCE_DIR}/include
)

target_link_libraries(image_client PRIVATE sockpp-static)