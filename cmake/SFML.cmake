# Share only the verified download. Debug and Release compile their own SFML.
set(sfml_hash d7c4c524b4224dbc31f802a270f62503a3c37540897de06290d856a74d6faf7c)
set(archive "${PROJECT_SOURCE_DIR}/build/sfml.zip")
set(sfml_source "${CMAKE_BINARY_DIR}/_deps/SFML-2.6.1")
file(MAKE_DIRECTORY "${PROJECT_SOURCE_DIR}/build" "${CMAKE_BINARY_DIR}/_deps")
file(LOCK "${archive}.lock" GUARD FILE TIMEOUT 120)
if(EXISTS "${archive}")
    file(SHA256 "${archive}" actual_hash)
endif()
if(NOT actual_hash STREQUAL sfml_hash)
    message(STATUS "Downloading SFML 2.6.1")
    find_program(CURL_EXECUTABLE curl.exe REQUIRED)
    execute_process(COMMAND "${CURL_EXECUTABLE}" --fail --silent --show-error --location
        --proto "=https" --max-time 120 --output "${archive}.part"
        "https://codeload.github.com/SFML/SFML/zip/refs/tags/2.6.1"
        COMMAND_ERROR_IS_FATAL ANY)
    file(SHA256 "${archive}.part" downloaded_hash)
    if(NOT downloaded_hash STREQUAL sfml_hash)
        message(FATAL_ERROR "SFML 2.6.1 archive failed SHA-256 verification")
    endif()
    file(RENAME "${archive}.part" "${archive}")
endif()
if(NOT EXISTS "${sfml_source}/.verified-${sfml_hash}" OR NOT EXISTS "${sfml_source}/CMakeLists.txt")
    # Skip macOS framework symlinks, which require extra privileges on Windows.
    find_program(TAR_EXECUTABLE tar REQUIRED)
    execute_process(COMMAND "${TAR_EXECUTABLE}" -xf "${archive}" --exclude "*/extlibs/libs-osx"
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/_deps" COMMAND_ERROR_IS_FATAL ANY)
    file(TOUCH "${sfml_source}/.verified-${sfml_hash}")
endif()
file(LOCK "${archive}.lock" RELEASE)

set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_NETWORK OFF)
add_subdirectory("${sfml_source}" "${CMAKE_BINARY_DIR}/_deps/sfml-build" EXCLUDE_FROM_ALL)

# The bundled MinGW FreeType and FLAC need two legacy CRT symbols on UCRT.
set(legacy "${CMAKE_BINARY_DIR}/sfml-crt")
file(CONFIGURE OUTPUT "${legacy}.def" CONTENT "LIBRARY msvcrt.dll\nEXPORTS\n_setjmp\n__iob_func\n")
add_custom_command(OUTPUT "${legacy}.a"
    COMMAND "${CMAKE_DLLTOOL}" -d "${legacy}.def" -l "${legacy}.a"
    DEPENDS "${legacy}.def" VERBATIM)
add_custom_target(sfml_crt DEPENDS "${legacy}.a")
add_dependencies(sfml-audio sfml_crt)
target_link_libraries(sfml-audio INTERFACE "${legacy}.a")
set(openal_dll "${sfml_source}/extlibs/bin/x64/openal32.dll")

