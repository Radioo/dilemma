find_package(Git QUIET)

set(version_text "unknown")
if(GIT_FOUND)
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" describe --tags --match "v[0-9]*" --always --dirty --abbrev=7
        WORKING_DIRECTORY "${SOURCE_DIR}"
        OUTPUT_VARIABLE described
        OUTPUT_STRIP_TRAILING_WHITESPACE
        RESULT_VARIABLE describe_result
        ERROR_QUIET)
    if(describe_result EQUAL 0 AND described)
        string(REGEX REPLACE "^v" "" version_text "${described}")
    endif()
endif()

set(version_major 0)
set(version_minor 0)
set(version_patch 0)
set(version_commits 0)
set(version_flags VS_FF_PRERELEASE)
if(version_text MATCHES "^([0-9]+)\\.([0-9]+)\\.([0-9]+)")
    set(version_major ${CMAKE_MATCH_1})
    set(version_minor ${CMAKE_MATCH_2})
    set(version_patch ${CMAKE_MATCH_3})
    if(version_text MATCHES "-([0-9]+)-g[0-9a-f]+")
        set(version_commits ${CMAKE_MATCH_1})
    endif()
    if(version_text MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
        set(version_flags 0)
    endif()
endif()

configure_file("${SOURCE_DIR}/cmake/version.h.in" "${OUTPUT_DIR}/dilemma_version.h" @ONLY)
configure_file("${SOURCE_DIR}/cmake/version.rc.in" "${OUTPUT_DIR}/dilemma_version.rc" @ONLY)
