
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)     # Binaries
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)     # Shared libraries (.so, .dylib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)     # Static libraries (.a, .lib)


add_library(taglua taglua.c
                   readwrite.c
                   types.c
           )

target_link_libraries(taglua tagbase)
target_link_libraries(taglua ${LUA_LIBRARIES})
set_target_properties(taglua PROPERTIES OUTPUT_NAME taglua)



#add_compile_options(-fmacro-prefix-map=/home/$ENV{USER}/wisci/src/=)
configure_file(config.h.in config.h)

install(TARGETS taglua DESTINATION lib)

get_target_property(XX taglua OUTPUT_NAME)
message(${XX})
set(TAG_PACKAGE_SOURCE "${CMAKE_INSTALL_PREFIX}/lib/${CMAKE_SHARED_LIBRARY_PREFIX}${XX}${CMAKE_SHARED_LIBRARY_SUFFIX}")
set(TAG_PACKAGE_DIRECTORY "${CMAKE_INSTALL_PREFIX}/lib/lua/${LUA_VERSION_MAJOR}.${LUA_VERSION_MINOR}")
set(TAG_PACKAGE_DESTINATION "${TAG_PACKAGE_DIRECTORY}/tag${CMAKE_SHARED_LIBRARY_SUFFIX}")

install(DIRECTORY DESTINATION ${TAG_PACKAGE_DIRECTORY})
INSTALL(CODE "execute_process( \
    COMMAND ${CMAKE_COMMAND} -E create_symlink \
    ${TAG_PACKAGE_SOURCE}
    ${TAG_PACKAGE_DESTINATION}   \
    )"
)
install(CODE "message(\"-- Created symlink: ${TAG_PACKAGE_DESTINATION} -> ${TAG_PACKAGE_SOURCE}\")")

# This does something similar except that it does it at build time in the build directory so that we can test
# the dax lua package interface
# set(TAGLUA_TEST_SOURCE "${CMAKE_BINARY_DIR}/src/lib/lua/${CMAKE_SHARED_LIBRARY_PREFIX}${XX}${CMAKE_SHARED_LIBRARY_SUFFIX}")
# set(TAGLUA_TEST_DESTINATION "${CMAKE_BINARY_DIR}/src/lib/lua/tag${CMAKE_SHARED_LIBRARY_SUFFIX}")


# add_custom_command(TARGET taglua
#                    COMMAND ${CMAKE_COMMAND} -E create_symlink ${DAXLUA_TEST_SOURCE} ${DAXLUA_TEST_DESTINATION}
#                    DEPENDS taglua
#                    )
