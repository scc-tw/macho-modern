add_executable(machodump machodump.cpp)
target_link_libraries(machodump PRIVATE macho-modern)

add_executable(write_obj write_obj.cpp)
target_link_libraries(write_obj PRIVATE macho-modern)
