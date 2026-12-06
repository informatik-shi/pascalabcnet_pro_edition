if(NOT EXISTS "${ABC_BUILD_DIR}/CMakeCache.txt")
    message(FATAL_ERROR "ABC_BUILD_DIR must point to a configured CMake build")
endif()
string(RANDOM LENGTH 12 ALPHABET abcdef0123456789 nonce)
set(prefix "${ABC_BUILD_DIR}/installed-qt-${nonce}")
set(install_command "${CMAKE_COMMAND}" --install "${ABC_BUILD_DIR}" --prefix "${prefix}")
if(ABC_CONFIG)
    list(APPEND install_command --config "${ABC_CONFIG}")
endif()
execute_process(COMMAND ${install_command}
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 60)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Qt install failed in ${prefix} (${status})\n${output}\n${errors}")
endif()
set(environment "${CMAKE_COMMAND}" -E env
    --unset=LD_LIBRARY_PATH --unset=QT_PLUGIN_PATH --unset=QT_QPA_PLATFORM_PLUGIN_PATH
    "ABC_NATIVE_LOG_DIR=${prefix}/test-logs")
execute_process(COMMAND ${environment} "${prefix}/bin/abc-ide" --smoke-test -platform offscreen
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 20)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Installed Qt editor failed in ${prefix} (${status})\n${output}\n${errors}")
endif()
execute_process(COMMAND ${environment} "${ABC_GRAPH_TEST}" "${prefix}/bin/abc-qt" "${ABC_GRAPH_FIXTURE}"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 20)
if(NOT status STREQUAL "0")
    message(FATAL_ERROR "Installed Qt runner failed in ${prefix} (${status})\n${output}\n${errors}")
endif()
file(REMOVE_RECURSE "${prefix}")
