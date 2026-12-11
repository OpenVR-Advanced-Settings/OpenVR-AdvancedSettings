# Formats or checks the C++ sources with clang-format, the same files and
# flags as the clang-format job in .github/workflows/build.yml.
#
#   cmake -P cmake/ClangFormat.cmake                 # reformat in place
#   cmake -DMODE=check -P cmake/ClangFormat.cmake    # only report, like CI
#
# Also run by the format and format-check build targets. Pass
# -DCLANG_FORMAT=<path> to pick a specific clang-format.

cmake_minimum_required(VERSION 3.20)

# Keep in step with CLANG_FORMAT_VERSION in .github/workflows/build.yml:
# other versions can format some code differently and fail CI.
set(EXPECTED_VERSION 23.1.4)

if (NOT DEFINED MODE)
    set(MODE fix)
endif ()
if (NOT MODE MATCHES "^(fix|check)$")
    message(FATAL_ERROR "MODE must be fix or check, not '${MODE}'")
endif ()

get_filename_component(SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

if (NOT CLANG_FORMAT)
    # The standalone LLVM install first: Visual Studio's bundled copy is
    # usually an older version than CI's.
    find_program(CLANG_FORMAT clang-format
            HINTS "$ENV{ProgramFiles}/LLVM/bin" "C:/Program Files/LLVM/bin")
endif ()
if (NOT CLANG_FORMAT)
    message(FATAL_ERROR
            "clang-format not found. Install LLVM ${EXPECTED_VERSION} "
            "(or: pipx install clang-format==${EXPECTED_VERSION}) or pass "
            "-DCLANG_FORMAT=<path>.")
endif ()

execute_process(COMMAND "${CLANG_FORMAT}" --version
        OUTPUT_VARIABLE version_output OUTPUT_STRIP_TRAILING_WHITESPACE)
string(REGEX MATCH "version ([0-9]+\\.[0-9]+\\.[0-9]+)" _ "${version_output}")
set(found_version "${CMAKE_MATCH_1}")
if (NOT found_version VERSION_EQUAL EXPECTED_VERSION)
    message(WARNING
            "${CLANG_FORMAT} is version ${found_version}; CI uses "
            "${EXPECTED_VERSION}. Results may differ from the CI check.")
endif ()

# Same file list as CI: tracked .cpp and .h files under src/
execute_process(COMMAND git ls-files "src/*.cpp" "src/*.h"
        WORKING_DIRECTORY "${SOURCE_DIR}"
        OUTPUT_VARIABLE files RESULT_VARIABLE git_result
        OUTPUT_STRIP_TRAILING_WHITESPACE)
if (NOT git_result EQUAL 0 OR files STREQUAL "")
    # Not a git checkout: fall back to everything under src/
    file(GLOB_RECURSE files RELATIVE "${SOURCE_DIR}"
            "${SOURCE_DIR}/src/*.cpp" "${SOURCE_DIR}/src/*.h")
else ()
    string(REPLACE "\n" ";" files "${files}")
endif ()
list(LENGTH files file_count)

if (MODE STREQUAL "check")
    set(flags --dry-run --Werror)
    message(STATUS "Checking ${file_count} files with clang-format ${found_version}")
else ()
    set(flags -i)
    message(STATUS "Formatting ${file_count} files with clang-format ${found_version}")
endif ()

# In batches, to stay under the Windows command-line length limit
set(failed FALSE)
while (files)
    list(SUBLIST files 0 40 batch)
    list(LENGTH batch batch_size)
    list(LENGTH files remaining)
    if (batch_size EQUAL remaining)
        set(files "")
    else ()
        list(SUBLIST files ${batch_size} -1 files)
    endif ()
    execute_process(COMMAND "${CLANG_FORMAT}" ${flags} ${batch}
            WORKING_DIRECTORY "${SOURCE_DIR}" RESULT_VARIABLE result)
    if (NOT result EQUAL 0)
        set(failed TRUE)
    endif ()
endwhile ()

if (failed)
    if (MODE STREQUAL "check")
        message(FATAL_ERROR
                "Formatting issues found (above). Fix them with: "
                "cmake --build --preset format")
    else ()
        message(FATAL_ERROR "clang-format failed (see above)")
    endif ()
endif ()
message(STATUS "clang-format: done")
