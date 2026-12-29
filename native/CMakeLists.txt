cmake_minimum_required(VERSION 3.24)
project(ABCNative VERSION 0.1.0 LANGUAGES C CXX)

option(ABC_BUILD_IDE "Build the Qt desktop editor" OFF)
option(ABC_BUILD_TK "Build the Tcl/Tk comparison editor" OFF)
option(ABC_SANITIZERS "Enable address and undefined behavior sanitizers" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
find_package(Threads REQUIRED)
add_subdirectory(third_party/libtommath)
add_subdirectory(third_party/pcre2)

add_library(abc_core
    src/big_integer.cpp
    src/big_integer_runtime.cpp
    src/big_integer_bytes.cpp
    src/type_references.cpp
    src/string_slice_assignment.cpp
    src/string_slice.cpp
    src/stdlib.cpp
    src/utils_eval.cpp
    src/utils_marshal.cpp
    src/guid.cpp
    src/sql_scalar.cpp
    src/sql_decimal.cpp
    src/sql_money.cpp
    src/sql_date_time.cpp
    src/sql_guid.cpp
    src/sql_binary.cpp
    src/countries.cpp
    src/reflection.cpp
    src/optional_attribute.cpp
    src/random.cpp
    src/random_sequence.cpp
    src/console_input.cpp
    src/console_output.cpp
    src/formatting.cpp
    src/collections_text.cpp
    src/print.cpp
    src/files.cpp
    src/file_names.cpp
    src/file_reader.cpp
    src/file_writer.cpp
    src/binary_stream.cpp
    src/binary_codec.cpp
    src/scalar_serialization.cpp
    src/string_builder.cpp
    src/composite_format.cpp
    src/number_format.cpp
    src/complex_number.cpp
    src/calendar.cpp
    src/decimal.cpp
    src/binary_file.cpp
    src/native_resource.cpp
    src/fixed_array.cpp
    src/file_lines.cpp
    src/directory_sequence.cpp
    src/file_encoding.cpp
    src/sbcs.cpp
    src/dbcs.cpp
    src/gb18030.cpp
    src/iscii.cpp
    src/iso2022.cpp
    src/utf7.cpp
    src/text_encoder.cpp
    src/encoding.cpp
    src/encoding_metadata.cpp
    src/enumeration.cpp
    src/comparable.cpp
    src/comparison.cpp
    src/sorted_set.cpp
    src/equality.cpp
    src/sorting.cpp
    src/ini_file.cpp
    src/compound.cpp
    src/mixed_array_concat.cpp
    src/tuple_assignments.cpp
    src/sockets.cpp
    src/hash_set.cpp
    src/value_hash.cpp
    src/dictionary.cpp
    src/enumerator.cpp
    src/interfaces.cpp
    src/collection_interface.cpp
    src/record_interface.cpp
    src/record_initialization.cpp
    src/ordinal_range.cpp
    src/real_interval.cpp
    src/new_set.cpp
    src/cp1251.cpp
    src/file_moves.cpp
    src/file_operations.cpp
    src/text_file.cpp
    src/stdlib_text.cpp
    src/string_replace.cpp
    src/string_arrays.cpp
    src/school.cpp
    src/school_text.cpp
    src/regex.cpp
    src/school_ip.cpp
    src/sequences.cpp
    src/generators.cpp
    src/real_range.cpp
    src/sequence_numeric.cpp
    src/sequence_slice.cpp
    src/sequence_concat.cpp
    src/sequence_compare.cpp
    src/sequence_set.cpp
    src/grouping.cpp
    src/sequence_transform.cpp
    src/sequence_join.cpp
    src/sequence_predicate.cpp
    src/sequence_zip.cpp
    src/sequence_cartesian.cpp
    src/sequence_combinatorics.cpp
    src/array_views.cpp
    src/matrix_operations.cpp
    src/array_operations.cpp
    src/ml_labels.cpp
    src/vector_binding.cpp
    src/matrix_binding.cpp
    src/matrix_spectral.cpp
    src/linear_solver_binding.cpp
    src/metrics_binding.cpp
    src/metrics_multiclass_binding.cpp
    src/confusion_binding.cpp
    src/confusion_format_binding.cpp
    src/metrics_report_binding.cpp
    src/metrics_ari_binding.cpp
    src/metrics_silhouette_binding.cpp
    src/metrics_centroid_binding.cpp
    src/graph_binding.cpp
    src/graph_runtime.cpp
    src/graph_planar.cpp
    src/drawing_color.cpp
    src/drawing_color_binding.cpp
    src/drawing_point.cpp
    src/graphabc_runtime.cpp
    src/graphabc_binding.cpp
    src/collection_operations.cpp
    src/matrix_construction.cpp
    src/list_operations.cpp
    src/list_bulk_user.cpp
    src/list_storage.cpp
    src/timing.cpp
    src/single.cpp
    src/type_names.cpp
    src/type_properties.cpp
    src/callable_identity.cpp
    src/environment.cpp
    src/disk_space.cpp
    src/diagnostics.cpp
    src/compiler_diagnostics.cpp
    src/types.cpp
    src/pascal.cpp
    src/constant.cpp
    src/bytecode.cpp
    src/vm.cpp)
target_include_directories(abc_core PUBLIC include)
target_link_libraries(abc_core PRIVATE abc_math abc_regex Threads::Threads)
if(WIN32)
    target_link_libraries(abc_core PRIVATE ws2_32)
endif()
if(NOT WIN32)
    find_package(ICU 60 REQUIRED COMPONENTS i18n uc data)
    target_link_libraries(abc_core PRIVATE ICU::i18n ICU::uc ICU::data)
endif()
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("#include <charconv>
int main() { const char text[] = \"1.5\"; double value; return std::from_chars(text, text + 3, value).ec == std::errc{} ? 0 : 1; }"
    ABC_HAS_FLOAT_FROM_CHARS)
if(ABC_HAS_FLOAT_FROM_CHARS)
    target_compile_definitions(abc_core PRIVATE ABC_HAS_FLOAT_FROM_CHARS=1)
endif()
if(MSVC)
    target_compile_options(abc_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(abc_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(ABC_SANITIZERS)
    if(MSVC)
        message(FATAL_ERROR "ABC_SANITIZERS requires GCC or Clang on Unix")
    endif()
    target_compile_options(abc_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(abc_math PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(abc_regex PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(abc_core PUBLIC -fsanitize=address,undefined)
endif()

add_executable(abc src/main.cpp src/runtime_log.cpp)
target_link_libraries(abc PRIVATE abc_core)
if(NOT DEFINED ABC_BUILD_REVISION)
    execute_process(COMMAND git rev-parse --short=12 HEAD WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE ABC_BUILD_REVISION OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT ABC_BUILD_REVISION)
        set(ABC_BUILD_REVISION "unknown")
    else()
        # A Git commit can change the revision without changing any compile inputs.
        execute_process(COMMAND git symbolic-ref --quiet HEAD
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE ABC_BUILD_REF
            OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET ENCODING UTF-8)
        foreach(ref IN ITEMS HEAD packed-refs ${ABC_BUILD_REF})
            execute_process(COMMAND git rev-parse --path-format=absolute --git-path "${ref}"
                WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE ABC_BUILD_REF_FILE
                OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET ENCODING UTF-8)
            if(EXISTS "${ABC_BUILD_REF_FILE}")
                set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ABC_BUILD_REF_FILE}")
            endif()
        endforeach()
        execute_process(COMMAND git diff --quiet -- . WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" RESULT_VARIABLE ABC_BUILD_DIRTY ERROR_QUIET)
        if(ABC_BUILD_DIRTY)
            string(APPEND ABC_BUILD_REVISION "-modified")
        endif()
    endif()
endif()
target_compile_definitions(abc PRIVATE ABC_NATIVE_BUILD_ID="${ABC_BUILD_REVISION}")
if(MSVC)
    target_compile_options(abc PRIVATE /utf-8)
endif()

include(CTest)
if(WIN32)
    add_executable(abc-launch WIN32 src/windows_launcher.cpp src/runtime_log.cpp)
    target_compile_features(abc-launch PRIVATE cxx_std_20)
    target_compile_definitions(abc-launch PRIVATE ABC_NATIVE_BUILD_ID="${ABC_BUILD_REVISION}")
    target_link_libraries(abc-launch PRIVATE user32)
    if(MSVC OR CMAKE_CXX_SIMULATE_ID STREQUAL "MSVC")
        set_property(TARGET abc-launch PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
    if(MSVC)
        target_compile_options(abc-launch PRIVATE /utf-8)
    endif()
    if(BUILD_TESTING)
        add_test(NAME native_launcher_logs COMMAND ${CMAKE_COMMAND} "-DABC_LAUNCHER=$<TARGET_FILE:abc-launch>" "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_TEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/diagnostics-tests" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/launcher_log.cmake")
    endif()
endif()
if(BUILD_TESTING)
    add_test(NAME native_runtime_logs COMMAND ${CMAKE_COMMAND} "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_TEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/diagnostics-tests" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/runtime_log.cmake")
    add_executable(abc_tests tests/core_tests.cpp)
    target_link_libraries(abc_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_big_integer_tests tests/big_integer_tests.cpp)
    target_link_libraries(abc_big_integer_tests PRIVATE abc_core)
    add_test(NAME core COMMAND abc_tests)
    add_executable(abc_reflection_tests tests/reflection_tests.cpp)
    target_link_libraries(abc_reflection_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_reflection_tests PRIVATE /utf-8)
    endif()
    add_test(NAME property_reflection COMMAND abc_reflection_tests)
    add_executable(abc_property_index_tests tests/property_index_tests.cpp)
    target_link_libraries(abc_property_index_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_property_index_tests PRIVATE /utf-8)
    endif()
    add_test(NAME property_index_conversions COMMAND abc_property_index_tests)
    set_tests_properties(property_index_conversions PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    add_test(NAME property_value_conversions COMMAND abc_property_index_tests --setters)
    set_tests_properties(property_value_conversions PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    add_test(NAME property_enum_index_conversions COMMAND abc_property_index_tests --enums)
    add_test(NAME property_enum_value_conversions COMMAND abc_property_index_tests --enums --setters)
    set_tests_properties(property_enum_index_conversions property_enum_value_conversions PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    add_test(NAME property_lookup_conversions COMMAND abc_property_index_tests --lookup)
    set_tests_properties(property_lookup_conversions PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    add_executable(abc_method_value_tests tests/method_value_tests.cpp)
    target_link_libraries(abc_method_value_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_method_value_tests PRIVATE /utf-8)
    endif()
    add_test(NAME bound_method_values COMMAND abc_method_value_tests)
    add_executable(abc_single_tests tests/single_tests.cpp)
    target_link_libraries(abc_single_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_single_tests PRIVATE /utf-8)
    endif()
    add_test(NAME single_precision COMMAND abc_single_tests)
    add_executable(abc_dictionary_tests tests/dictionary_tests.cpp)
    target_link_libraries(abc_dictionary_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dictionary_tests PRIVATE /utf-8)
    endif()
    add_test(NAME dictionary_compatibility COMMAND abc_dictionary_tests)
    add_test(NAME dictionary_example COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=dictionary-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_dictionary_array COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/new_templ_arr.pas")
    add_test(NAME original_dictionary_keys COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/nested_class1.pas")
    add_test(NAME original_dictionary_view_addition COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/extensionmethods30.pas")
    add_test(NAME original_dictionary_actions COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/foreach14.pas")
    add_test(NAME original_dictionary_values_enumerator COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/dValues.pas")
    add_executable(abc_dictionary_enumerator_tests tests/dictionary_enumerator_tests.cpp)
    target_link_libraries(abc_dictionary_enumerator_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dictionary_enumerator_tests PRIVATE /utf-8)
    endif()
    add_test(NAME dictionary_enumerators COMMAND abc_dictionary_enumerator_tests)
    add_executable(abc_generic_enumerator_tests tests/generic_enumerator_tests.cpp)
    target_link_libraries(abc_generic_enumerator_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_generic_enumerator_tests PRIVATE /utf-8)
    endif()
    add_test(NAME generic_enumerators COMMAND abc_generic_enumerator_tests)
    add_executable(abc_collection_enumerator_tests tests/collection_enumerator_tests.cpp)
    target_link_libraries(abc_collection_enumerator_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_collection_enumerator_tests PRIVATE /utf-8)
    endif()
    add_test(NAME collection_enumerators COMMAND abc_collection_enumerator_tests)
    add_executable(abc_user_interface_tests tests/user_interface_tests.cpp)
    target_link_libraries(abc_user_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_user_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME user_interfaces COMMAND abc_user_interface_tests)
    add_executable(abc_user_enumerable_tests tests/user_enumerable_tests.cpp)
    target_link_libraries(abc_user_enumerable_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_user_enumerable_tests PRIVATE /utf-8)
    endif()
    add_test(NAME user_enumerables COMMAND abc_user_enumerable_tests)
    add_executable(abc_comparer_tests tests/comparer_tests.cpp)
    target_link_libraries(abc_comparer_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_comparer_tests PRIVATE /utf-8)
    endif()
    add_test(NAME comparers COMMAND abc_comparer_tests)
    add_executable(abc_sorting_tests tests/sorting_tests.cpp)
    target_link_libraries(abc_sorting_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sorting_tests PRIVATE /utf-8)
    endif()
    add_test(NAME typed_sorting COMMAND abc_sorting_tests)
    add_executable(abc_list_sorting_tests tests/list_sorting_tests.cpp)
    target_link_libraries(abc_list_sorting_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_list_sorting_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_array_sorting_tests tests/array_sorting_tests.cpp)
    add_executable(abc_array_factory_tests tests/array_factory_tests.cpp)
    target_link_libraries(abc_array_factory_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_array_factory_tests PRIVATE /utf-8)
    endif()
    add_test(NAME array_factory COMMAND abc_array_factory_tests)
    add_executable(abc_scalar_text_tests tests/scalar_text_tests.cpp)
    target_link_libraries(abc_scalar_text_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_scalar_text_tests PRIVATE /utf-8)
    endif()
    add_test(NAME scalar_text COMMAND abc_scalar_text_tests)
    add_executable(abc_big_integer_bytes_tests tests/big_integer_bytes_tests.cpp)
    target_link_libraries(abc_big_integer_bytes_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_big_integer_bytes_tests PRIVATE /utf-8)
    endif()
    add_test(NAME big_integer_bytes COMMAND abc_big_integer_bytes_tests)
    add_executable(abc_scalar_method_values_tests tests/scalar_method_values_tests.cpp)
    target_link_libraries(abc_scalar_method_values_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_scalar_method_values_tests PRIVATE /utf-8)
    endif()
    add_test(NAME scalar_method_values COMMAND abc_scalar_method_values_tests)
    add_executable(abc_type_references_tests tests/type_references_tests.cpp)
    target_link_libraries(abc_type_references_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_type_references_tests PRIVATE /utf-8)
    endif()
    add_test(NAME type_references COMMAND abc_type_references_tests)
    add_executable(abc_typed_file_reads_tests tests/typed_file_reads_tests.cpp)
    target_link_libraries(abc_typed_file_reads_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_typed_file_reads_tests PRIVATE /utf-8)
    endif()
    add_test(NAME typed_file_reads COMMAND abc_typed_file_reads_tests)
    add_executable(abc_binary_factories_tests tests/binary_factories_tests.cpp)
    target_link_libraries(abc_binary_factories_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_binary_factories_tests PRIVATE /utf-8)
    endif()
    add_test(NAME binary_factories COMMAND abc_binary_factories_tests)
    add_executable(abc_typed_factories_tests tests/typed_factories_tests.cpp)
    target_link_libraries(abc_typed_factories_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_typed_factories_tests PRIVATE /utf-8)
    endif()
    add_test(NAME typed_factories COMMAND abc_typed_factories_tests)
    add_executable(abc_typed_file_elements_tests tests/typed_file_elements_tests.cpp)
    target_link_libraries(abc_typed_file_elements_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_typed_file_elements_tests PRIVATE /utf-8)
    endif()
    add_test(NAME typed_file_elements COMMAND abc_typed_file_elements_tests)
    add_executable(abc_string_slice_assignment_tests tests/string_slice_assignment_tests.cpp)
    target_link_libraries(abc_string_slice_assignment_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_string_slice_assignment_tests PRIVATE /utf-8)
    endif()
    add_test(NAME string_slice_assignment COMMAND abc_string_slice_assignment_tests)
    add_executable(abc_string_slice_tests tests/string_slice_tests.cpp)
    target_link_libraries(abc_string_slice_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_string_slice_tests PRIVATE /utf-8)
    endif()
    add_test(NAME string_slice COMMAND abc_string_slice_tests)
    add_executable(abc_write_elements_tests tests/write_elements_tests.cpp)
    target_link_libraries(abc_write_elements_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_write_elements_tests PRIVATE /utf-8)
    endif()
    add_test(NAME write_elements COMMAND abc_write_elements_tests)
    add_executable(abc_sequence_factory_tests tests/sequence_factory_tests.cpp)
    target_link_libraries(abc_sequence_factory_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sequence_factory_tests PRIVATE /utf-8)
    endif()
    add_test(NAME sequence_factory COMMAND abc_sequence_factory_tests)
    add_executable(abc_object_join_tests tests/object_join_tests.cpp)
    target_link_libraries(abc_object_join_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_join_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_join COMMAND abc_object_join_tests)
    add_executable(abc_object_payload_tests tests/object_payload_tests.cpp)
    target_link_libraries(abc_object_payload_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_payload_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_payload COMMAND abc_object_payload_tests)
    add_executable(abc_collection_object_tests tests/collection_object_tests.cpp)
    target_link_libraries(abc_collection_object_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_collection_object_tests PRIVATE /utf-8)
    endif()
    add_test(NAME collection_object COMMAND abc_collection_object_tests)
    add_executable(abc_object_value_hash_tests tests/object_value_hash_tests.cpp)
    target_link_libraries(abc_object_value_hash_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_value_hash_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_value_hash COMMAND abc_object_value_hash_tests)
    add_executable(abc_object_scalar_hash_tests tests/object_scalar_hash_tests.cpp)
    target_link_libraries(abc_object_scalar_hash_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_scalar_hash_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_scalar_hash COMMAND abc_object_scalar_hash_tests)
    add_executable(abc_comparer_method_value_tests tests/comparer_method_value_tests.cpp)
    target_link_libraries(abc_comparer_method_value_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_comparer_method_value_tests PRIVATE /utf-8)
    endif()
    add_test(NAME comparer_method_values COMMAND abc_comparer_method_value_tests)
    add_executable(abc_object_ordering_tests tests/object_ordering_tests.cpp)
    target_link_libraries(abc_object_ordering_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_ordering_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_ordering COMMAND abc_object_ordering_tests)
    add_executable(abc_nongeneric_comparable_tests tests/nongeneric_comparable_tests.cpp)
    target_link_libraries(abc_nongeneric_comparable_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_nongeneric_comparable_tests PRIVATE /utf-8)
    endif()
    add_test(NAME nongeneric_comparable COMMAND abc_nongeneric_comparable_tests)
    add_executable(abc_interface_method_value_tests tests/interface_method_value_tests.cpp)
    target_link_libraries(abc_interface_method_value_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_interface_method_value_tests PRIVATE /utf-8)
    endif()
    add_test(NAME interface_method_values COMMAND abc_interface_method_value_tests)
    add_executable(abc_interface_object_tests tests/interface_object_tests.cpp)
    target_link_libraries(abc_interface_object_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_interface_object_tests PRIVATE /utf-8)
    endif()
    add_test(NAME interface_object COMMAND abc_interface_object_tests)
    add_executable(abc_endpoint_text_tests tests/endpoint_text_tests.cpp)
    target_link_libraries(abc_endpoint_text_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_endpoint_text_tests PRIVATE /utf-8)
    endif()
    add_test(NAME endpoint_text COMMAND abc_endpoint_text_tests)
    add_executable(abc_sf_tests tests/sf_tests.cpp)
    target_link_libraries(abc_sf_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sf_tests PRIVATE /utf-8)
    endif()
    add_test(NAME sf COMMAND abc_sf_tests)
    add_executable(abc_linear_solver_tests tests/linear_solver_tests.cpp)
    target_link_libraries(abc_linear_solver_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_linear_solver_tests PRIVATE /utf-8)
    endif()
    add_test(NAME linear_solvers COMMAND abc_linear_solver_tests)
    add_executable(abc_metrics_tests tests/metrics_tests.cpp)
    target_link_libraries(abc_metrics_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_metrics_tests PRIVATE /utf-8)
    endif()
    add_test(NAME metrics_regression COMMAND abc_metrics_tests)
    add_executable(abc_confusion_tests tests/confusion_tests.cpp)
    target_link_libraries(abc_confusion_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_confusion_tests PRIVATE /utf-8)
    endif()
    add_test(NAME confusion_matrix COMMAND abc_confusion_tests)
    add_executable(abc_metrics_report_tests tests/metrics_report_tests.cpp)
    target_link_libraries(abc_metrics_report_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_metrics_report_tests PRIVATE /utf-8)
    endif()
    add_test(NAME metrics_report COMMAND abc_metrics_report_tests)
    add_executable(abc_metrics_ari_tests tests/metrics_ari_tests.cpp)
    target_link_libraries(abc_metrics_ari_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_metrics_ari_tests PRIVATE /utf-8)
    endif()
    add_test(NAME metrics_ari COMMAND abc_metrics_ari_tests)
    add_executable(abc_metrics_silhouette_tests tests/metrics_silhouette_tests.cpp)
    target_link_libraries(abc_metrics_silhouette_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_metrics_silhouette_tests PRIVATE /utf-8)
    endif()
    add_test(NAME metrics_silhouette COMMAND abc_metrics_silhouette_tests)
    add_executable(abc_graph_wpf_tests tests/graph_wpf_tests.cpp)
    target_link_libraries(abc_graph_wpf_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_graph_wpf_tests PRIVATE /utf-8)
    endif()
    add_test(NAME graph_wpf_commands COMMAND abc_graph_wpf_tests)
    add_executable(abc_graph_planar_tests tests/graph_planar_tests.cpp)
    target_link_libraries(abc_graph_planar_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_graph_planar_tests PRIVATE /utf-8)
    endif()
    add_test(NAME graph_wpf_vector_types COMMAND abc_graph_planar_tests)
    foreach(profile vector vector-scope point-assign vector-order vector-methods vector-mutators vector-angles vector-static-scope vector-const vector-delegates vector-delegate-scope vector-delegate-values vector-delegate-object vector-delegate-inference planar-equals planar-equals-values planar-equals-collections planar-equals-order planar-equals-scope planar-equals-const point-methods point-storage point-factory-scope point-argument-order planar-parse planar-parse-scope planar-parse-locale planar-text planar-text-values planar-text-numbers planar-text-nested color-text)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME graph_wpf_${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=graph-wpf-${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_test(NAME graph3d_spatial_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=graph3d-spatial-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    foreach(profile type-output type-output-files type-output-width)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_executable(abc_string_replace_tests tests/string_replace_tests.cpp)
    target_link_libraries(abc_string_replace_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_string_replace_tests PRIVATE /utf-8)
    endif()
    add_test(NAME string_replace_methods COMMAND abc_string_replace_tests)
    foreach(profile string-replace string-replace-values string-replace-utf16 string-replace-order string-replace-unary)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_executable(abc_drawing_color_tests tests/drawing_color_tests.cpp)
    target_link_libraries(abc_drawing_color_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_drawing_color_tests PRIVATE /utf-8)
    endif()
    add_test(NAME drawing_color_types COMMAND abc_drawing_color_tests)
    add_executable(abc_drawing_point_tests tests/drawing_point_tests.cpp)
    target_link_libraries(abc_drawing_point_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_drawing_point_tests PRIVATE /utf-8)
    endif()
    add_test(NAME drawing_point_types COMMAND abc_drawing_point_tests)
    foreach(profile point point-scope point-storage point-matrix point-shadow point-static point-static-scope point-tuples point-tuple-overloads point-tuple-matrix point-scale point-scale-matrix)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME graph_abc_${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=graph-abc-${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_executable(abc_graphabc_tests tests/graphabc_tests.cpp)
    target_link_libraries(abc_graphabc_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_graphabc_tests PRIVATE /utf-8)
    endif()
    add_test(NAME graphabc_commands COMMAND abc_graphabc_tests)
    foreach(profile pen pen-values)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME graph_abc_${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=graph-abc-${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    foreach(profile graph-color-narrowing graph-color-narrowing-matrix graph-abc-color graph-abc-color-values graph-abc-color-order graph-abc-color-reverse graph-abc-color-matrix graph-abc-palette graph-abc-palette-values graph-abc-palette-scope graph-abc-moneygreen graph-abc-moneygreen-scope graph-abc-moneygreen-values graph-abc-color-hashes graph-abc-color-hash-values graph-abc-color-equals graph-abc-color-equals-order graph-abc-color-equals-scope graph-abc-static-colors graph-abc-static-color-values graph-abc-static-color-scope graph-abc-fromargb graph-abc-fromargb-values graph-abc-fromargb-matrix graph-abc-fromargb-scope)
        string(REPLACE "-" "_" test_name "${profile}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${profile}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_executable(abc_class_property_text_tests tests/class_property_text_tests.cpp)
    target_link_libraries(abc_class_property_text_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_class_property_text_tests PRIVATE /utf-8)
    endif()
    add_test(NAME class_property_text COMMAND abc_class_property_text_tests)
    add_executable(abc_constructor_overload_tests tests/constructor_overload_tests.cpp)
    target_link_libraries(abc_constructor_overload_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_constructor_overload_tests PRIVATE /utf-8)
    endif()
    add_test(NAME constructor_overloads COMMAND abc_constructor_overload_tests)
    add_executable(abc_tuple_ordering_tests tests/tuple_ordering_tests.cpp)
    target_link_libraries(abc_tuple_ordering_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_tuple_ordering_tests PRIVATE /utf-8)
    endif()
    add_test(NAME tuple_ordering COMMAND abc_tuple_ordering_tests)
    add_executable(abc_tuple_hash_tests tests/tuple_hash_tests.cpp)
    target_link_libraries(abc_tuple_hash_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_tuple_hash_tests PRIVATE /utf-8)
    endif()
    add_test(NAME tuple_hash COMMAND abc_tuple_hash_tests)
    add_executable(abc_floating_constants_tests tests/floating_constants_tests.cpp)
    target_link_libraries(abc_floating_constants_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_floating_constants_tests PRIVATE /utf-8)
    endif()
    add_test(NAME floating_constants COMMAND abc_floating_constants_tests)
    add_executable(abc_floating_predicates_tests tests/floating_predicates_tests.cpp)
    target_link_libraries(abc_floating_predicates_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_floating_predicates_tests PRIVATE /utf-8)
    endif()
    add_test(NAME floating_predicates COMMAND abc_floating_predicates_tests)
    add_executable(abc_floating_parse_tests tests/floating_parse_tests.cpp)
    target_link_libraries(abc_floating_parse_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_floating_parse_tests PRIVATE /utf-8)
    endif()
    add_test(NAME floating_parse COMMAND abc_floating_parse_tests)
    add_executable(abc_scalar_hash_member_tests tests/scalar_hash_member_tests.cpp)
    target_link_libraries(abc_scalar_hash_member_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_scalar_hash_member_tests PRIVATE /utf-8)
    endif()
    add_test(NAME scalar_hash_members COMMAND abc_scalar_hash_member_tests)
    add_executable(abc_tuple_hash_member_tests tests/tuple_hash_member_tests.cpp)
    target_link_libraries(abc_tuple_hash_member_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_tuple_hash_member_tests PRIVATE /utf-8)
    endif()
    add_test(NAME tuple_hash_members COMMAND abc_tuple_hash_member_tests)
    add_executable(abc_tuple_equals_member_tests tests/tuple_equals_member_tests.cpp)
    target_link_libraries(abc_tuple_equals_member_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_tuple_equals_member_tests PRIVATE /utf-8)
    endif()
    add_test(NAME tuple_equals_members COMMAND abc_tuple_equals_member_tests)
    add_executable(abc_single_cast_tests tests/single_cast_tests.cpp)
    target_link_libraries(abc_single_cast_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_single_cast_tests PRIVATE /utf-8)
    endif()
    add_test(NAME single_casts COMMAND abc_single_cast_tests)
    add_executable(abc_scalar_equals_member_tests tests/scalar_equals_member_tests.cpp)
    target_link_libraries(abc_scalar_equals_member_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_scalar_equals_member_tests PRIVATE /utf-8)
    endif()
    add_test(NAME scalar_equals_members COMMAND abc_scalar_equals_member_tests)
    add_executable(abc_scalar_compare_overload_tests tests/scalar_compare_overload_tests.cpp)
    target_link_libraries(abc_scalar_compare_overload_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_scalar_compare_overload_tests PRIVATE /utf-8)
    endif()
    add_test(NAME scalar_compare_overloads COMMAND abc_scalar_compare_overload_tests)
    add_executable(abc_routine_overload_tests tests/routine_overload_tests.cpp)
    target_link_libraries(abc_routine_overload_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_routine_overload_tests PRIVATE /utf-8)
    endif()
    add_test(NAME routine_overloads COMMAND abc_routine_overload_tests)
    add_executable(abc_procedure_repeat_tests tests/procedure_repeat_tests.cpp)
    target_link_libraries(abc_procedure_repeat_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_procedure_repeat_tests PRIVATE /utf-8)
    endif()
    add_test(NAME procedure_repeat COMMAND abc_procedure_repeat_tests)
    add_executable(abc_integral_array_membership_tests tests/integral_array_membership_tests.cpp)
    target_link_libraries(abc_integral_array_membership_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_integral_array_membership_tests PRIVATE /utf-8)
    endif()
    add_test(NAME integral_array_membership COMMAND abc_integral_array_membership_tests)
    add_executable(abc_mixed_array_concat_tests tests/mixed_array_concat_tests.cpp)
    target_link_libraries(abc_mixed_array_concat_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_mixed_array_concat_tests PRIVATE /utf-8)
    endif()
    add_test(NAME mixed_array_concat COMMAND abc_mixed_array_concat_tests)
    add_executable(abc_property_array_filter_tests tests/property_array_filter_tests.cpp)
    target_link_libraries(abc_property_array_filter_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_property_array_filter_tests PRIVATE /utf-8)
    endif()
    add_test(NAME property_array_filters COMMAND abc_property_array_filter_tests)
    add_executable(abc_type_array_metadata_tests tests/type_array_metadata_tests.cpp)
    target_link_libraries(abc_type_array_metadata_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_type_array_metadata_tests PRIVATE /utf-8)
    endif()
    add_test(NAME type_array_metadata COMMAND abc_type_array_metadata_tests)
    add_executable(abc_type_classification_tests tests/type_classification_tests.cpp)
    target_link_libraries(abc_type_classification_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_type_classification_tests PRIVATE /utf-8)
    endif()
    add_test(NAME type_classification COMMAND abc_type_classification_tests)
    add_executable(abc_reflection_identity_tests tests/reflection_identity_tests.cpp)
    target_link_libraries(abc_reflection_identity_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_reflection_identity_tests PRIVATE /utf-8)
    endif()
    add_test(NAME reflection_identity COMMAND abc_reflection_identity_tests)
    add_executable(abc_object_identity_tests tests/object_identity_tests.cpp)
    target_link_libraries(abc_object_identity_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_object_identity_tests PRIVATE /utf-8)
    endif()
    add_test(NAME object_identity COMMAND abc_object_identity_tests)
    add_executable(abc_named_tuple_tests tests/named_tuple_tests.cpp)
    target_link_libraries(abc_named_tuple_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_named_tuple_tests PRIVATE /utf-8)
    endif()
    add_test(NAME named_tuples COMMAND abc_named_tuple_tests)
    target_link_libraries(abc_array_sorting_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_array_sorting_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_paired_sorting_tests tests/paired_sorting_tests.cpp)
    target_link_libraries(abc_paired_sorting_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_paired_sorting_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_equality_tests tests/equality_tests.cpp)
    target_link_libraries(abc_equality_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_equality_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_collection_search_tests tests/collection_search_tests.cpp)
    target_link_libraries(abc_collection_search_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_collection_search_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_sequence_equality_tests tests/sequence_equality_tests.cpp)
    target_link_libraries(abc_sequence_equality_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sequence_equality_tests PRIVATE /utf-8)
    endif()
    add_executable(abc_sequence_set_tests tests/sequence_set_tests.cpp)
    target_link_libraries(abc_sequence_set_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sequence_set_tests PRIVATE /utf-8)
    endif()
    add_test(NAME sequence_sets COMMAND abc_sequence_set_tests)
    add_executable(abc_file_operations_tests tests/file_operations_tests.cpp)
    target_link_libraries(abc_file_operations_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_file_operations_tests PRIVATE /utf-8)
    endif()
    add_test(NAME file_operations_reference COMMAND abc_file_operations_tests)
    add_executable(abc_sockets_tests tests/sockets_tests.cpp)
    target_link_libraries(abc_sockets_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sockets_tests PRIVATE /utf-8)
    endif()
    add_test(NAME sockets_reference COMMAND abc_sockets_tests)
    set_tests_properties(sockets_reference PROPERTIES TIMEOUT 15)
    add_test(NAME file_streams_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/file-streams.pas")
    add_executable(abc_array_generics_tests tests/array_generics_tests.cpp)
    target_link_libraries(abc_array_generics_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_array_generics_tests PRIVATE /utf-8)
    endif()
    add_test(NAME array_generics COMMAND abc_array_generics_tests)
    add_executable(abc_collection_interface_tests tests/collection_interface_tests.cpp)
    target_link_libraries(abc_collection_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_collection_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME collection_interfaces COMMAND abc_collection_interface_tests)
    add_executable(abc_list_interface_tests tests/list_interface_tests.cpp)
    target_link_libraries(abc_list_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_list_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME list_interfaces COMMAND abc_list_interface_tests)
    add_test(NAME list_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/list-interfaces.pas")
    add_executable(abc_dictionary_property_tests tests/dictionary_property_tests.cpp)
    target_link_libraries(abc_dictionary_property_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dictionary_property_tests PRIVATE /utf-8)
    endif()
    add_test(NAME dictionary_property COMMAND abc_dictionary_property_tests)
    add_executable(abc_dictionary_interface_tests tests/dictionary_interface_tests.cpp)
    target_link_libraries(abc_dictionary_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dictionary_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME dictionary_interfaces COMMAND abc_dictionary_interface_tests)
    add_executable(abc_explicit_interface_tests tests/explicit_interface_tests.cpp)
    target_link_libraries(abc_explicit_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_explicit_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME explicit_interfaces COMMAND abc_explicit_interface_tests)
    add_executable(abc_set_interface_tests tests/set_interface_tests.cpp)
    target_link_libraries(abc_set_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_set_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME set_interfaces COMMAND abc_set_interface_tests)
    add_executable(abc_explicit_property_tests tests/explicit_property_tests.cpp)
    target_link_libraries(abc_explicit_property_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_explicit_property_tests PRIVATE /utf-8)
    endif()
    add_test(NAME explicit_properties COMMAND abc_explicit_property_tests)
    add_executable(abc_range_interface_tests tests/range_interface_tests.cpp)
    target_link_libraries(abc_range_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_range_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME range_interfaces COMMAND abc_range_interface_tests)
    add_test(NAME range_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/range-interfaces.pas")
    add_executable(abc_real_range_interface_tests tests/real_range_interface_tests.cpp)
    target_link_libraries(abc_real_range_interface_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_real_range_interface_tests PRIVATE /utf-8)
    endif()
    add_test(NAME real_range_interfaces COMMAND abc_real_range_interface_tests)
    add_test(NAME real_range_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/real-range-interfaces.pas")
    add_executable(abc_record_method_tests tests/record_method_tests.cpp)
    target_link_libraries(abc_record_method_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_record_method_tests PRIVATE /utf-8)
    endif()
    add_test(NAME record_methods COMMAND abc_record_method_tests)
    add_test(NAME record_methods_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/record-methods.pas")
    add_executable(abc_record_initialization_tests tests/record_initialization_tests.cpp)
    target_link_libraries(abc_record_initialization_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_record_initialization_tests PRIVATE /utf-8)
    endif()
    add_test(NAME record_initialization COMMAND abc_record_initialization_tests)
    add_test(NAME record_initialization_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/record-initialization.pas")
    add_test(NAME original_records13 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/records13.pas")
    add_test(NAME original_records15 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/records15.pas")
    add_executable(abc_list_user_bulk_tests tests/list_user_bulk_tests.cpp)
    target_link_libraries(abc_list_user_bulk_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_list_user_bulk_tests PRIVATE /utf-8)
    endif()
    add_test(NAME list_user_bulk COMMAND abc_list_user_bulk_tests)
    add_test(NAME list_user_bulk_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/list-user-bulk.pas")
    add_executable(abc_callable_family_tests tests/callable_family_tests.cpp)
    target_link_libraries(abc_callable_family_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_callable_family_tests PRIVATE /utf-8)
    endif()
    add_test(NAME callable_families COMMAND abc_callable_family_tests)
    add_test(NAME callable_families_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/callable-families.pas")
    add_executable(abc_type_property_tests tests/type_property_tests.cpp)
    target_link_libraries(abc_type_property_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_type_property_tests PRIVATE /utf-8)
    endif()
    add_test(NAME type_properties COMMAND abc_type_property_tests)
    add_executable(abc_named_callable_tests tests/named_callable_tests.cpp)
    target_link_libraries(abc_named_callable_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_named_callable_tests PRIVATE /utf-8)
    endif()
    add_test(NAME named_callables COMMAND abc_named_callable_tests)
    add_executable(abc_predicate_generic_tests tests/predicate_generic_tests.cpp)
    target_link_libraries(abc_predicate_generic_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_predicate_generic_tests PRIVATE /utf-8)
    endif()
    add_test(NAME predicate_generics COMMAND abc_predicate_generic_tests)
    add_executable(abc_sbcs_tests tests/sbcs_tests.cpp)
    target_link_libraries(abc_sbcs_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_sbcs_tests PRIVATE /utf-8)
    endif()
    add_test(NAME single_byte_encodings COMMAND abc_sbcs_tests)
    add_executable(abc_dbcs_tests tests/dbcs_tests.cpp)
    target_link_libraries(abc_dbcs_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dbcs_tests PRIVATE /utf-8)
    endif()
    add_test(NAME double_byte_encodings COMMAND abc_dbcs_tests)
    add_executable(abc_gb18030_tests tests/gb18030_tests.cpp)
    target_link_libraries(abc_gb18030_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_gb18030_tests PRIVATE /utf-8)
    endif()
    add_test(NAME gb18030_encodings COMMAND abc_gb18030_tests)
    add_executable(abc_iscii_tests tests/iscii_tests.cpp)
    target_link_libraries(abc_iscii_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_iscii_tests PRIVATE /utf-8)
    endif()
    add_test(NAME iscii_encodings COMMAND abc_iscii_tests)
    add_executable(abc_iso2022_tests tests/iso2022_tests.cpp)
    target_link_libraries(abc_iso2022_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_iso2022_tests PRIVATE /utf-8)
    endif()
    add_test(NAME iso2022_encodings COMMAND ${CMAKE_COMMAND} -DABC_RUNNER=$<TARGET_FILE:abc_iso2022_tests> "-DABC_ARCHIVE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/iso2022-reference.zip" "-DABC_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/iso2022-reference.cmake")
    add_test(NAME iso2022_encodings_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/iso2022-encodings.pas")
    add_executable(abc_utf7_tests tests/utf7_tests.cpp)
    target_link_libraries(abc_utf7_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_utf7_tests PRIVATE /utf-8)
    endif()
    add_test(NAME utf7_encoding COMMAND ${CMAKE_COMMAND} -DABC_RUNNER=$<TARGET_FILE:abc_utf7_tests> "-DABC_ARCHIVE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/utf7-reference.zip" "-DABC_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/utf7-reference.cmake")
    add_test(NAME utf7_encoding_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/utf7-encoding.pas")
    add_executable(abc_encoding_metadata_tests tests/encoding_metadata_tests.cpp)
    target_link_libraries(abc_encoding_metadata_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_encoding_metadata_tests PRIVATE /utf-8)
    endif()
    add_test(NAME encoding_metadata COMMAND abc_encoding_metadata_tests)
    add_test(NAME encoding_metadata_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/encoding-metadata.pas")
    add_executable(abc_binary_stream_tests tests/binary_stream_tests.cpp)
    target_link_libraries(abc_binary_stream_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_binary_stream_tests PRIVATE /utf-8)
    endif()
    add_test(NAME binary_stream COMMAND abc_binary_stream_tests)
    add_executable(abc_binary_codec_tests tests/binary_codec_tests.cpp)
    target_link_libraries(abc_binary_codec_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_binary_codec_tests PRIVATE /utf-8)
    endif()
    add_test(NAME binary_codec COMMAND ${CMAKE_COMMAND} -DABC_RUNNER=$<TARGET_FILE:abc_binary_codec_tests> "-DABC_ARCHIVE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/binary-codec-reference.zip" "-DABC_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/binary-codec-reference.cmake")
    add_executable(abc_binary_file_tests tests/binary_file_tests.cpp)
    target_link_libraries(abc_binary_file_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_binary_file_tests PRIVATE /utf-8)
    endif()
    add_test(NAME binary_files COMMAND abc_binary_file_tests)
    add_test(NAME binary_files_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/binary-files.pas")
    add_test(NAME binary_element_type_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=binary-element-type-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_builder_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-builder-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_builder_array_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-builder-array-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_builder_edit_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-builder-edit-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_builder_replace_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-builder-replace-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME composite_format_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=composite-format-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME number_format_info_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=number-format-info-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME number_format_provider_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=number-format-provider-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME number_format_settings_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=number-format-settings-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME complex_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=complex-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME complex_extended_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=complex-extended-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME complex_locale_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=complex-locale-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME datetime_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=datetime-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME calendar_parse_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=calendar-parse-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME write_format_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=write-format-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME calendar_format_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=calendar-format-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME calendar_zone_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=calendar-zone-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME decimal_core_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=decimal-core-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME decimal_operations_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=decimal-operations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME decimal_format_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=decimal-format-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME native_file_layout_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=native-file-layout-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME native_record_nrbf_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=native-record-nrbf-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME decimal_rounding_modes_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=decimal-rounding-modes-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME native_value_collections_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=native-value-collections-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_core_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-core-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_access_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-access-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_library_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-library-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME collection_class_text_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=collection-class-text-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME collection_text_callbacks_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=collection-text-callbacks-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_relations_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-relations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_algebra_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-algebra-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_operators_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-operators-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_set_view_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-set-view-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_dictionary_core_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-dictionary-core-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_dictionary_views_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-dictionary-views-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_list_core_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-list-core-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sorted_list_views_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sorted-list-views-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME oberon_system_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=oberon-system-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ini_derived_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ini-derived-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ini_explicit_constructor_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ini-explicit-constructor-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ini_constructor_chain_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ini-constructor-chain-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_inheritance_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=class-inheritance-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME virtual_dispatch_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=virtual-dispatch-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME short_virtual_methods_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=short-virtual-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=bound-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_identity_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=bound-method-identity-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_repeat_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=bound-method-repeat-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_overloads_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=bound-method-overloads-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_list_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_list_basic_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-basic-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_list_scope_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-method-scope-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_endpoint_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=endpoint-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_endpoint_callable_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=endpoint-callable-elements-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_buffer_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=buffer-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bound_method_linked_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=linked-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME extensions_locale_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=extensions-locale-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME extensions_locale_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=extensions-locale-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    foreach(fixture IN ITEMS extensions-slice extensions-slice-values extensions-messages)
        string(REPLACE "-" "_" test_name "${fixture}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${fixture}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    foreach(fixture IN ITEMS format-safe format-safe-objects format-safe-numeric format-safe-values format-live-arguments)
        string(REPLACE "-" "_" test_name "${fixture}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${fixture}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    foreach(fixture IN ITEMS explicit-array-simple explicit-array-expanded explicit-array-sequence explicit-array-covariance explicit-array-boxed-item explicit-array-record explicit-array-class explicit-array-result-types)
        string(REPLACE "-" "_" test_name "${fixture}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${fixture}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    foreach(fixture IN ITEMS scalar-tostring scalar-tostring-receiver scalar-tostring-widths)
        string(REPLACE "-" "_" test_name "${fixture}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${fixture}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    foreach(fixture IN ITEMS sf-metrics-centroids sf-metrics-centroids-invariants sf-metrics-centroids-scope sf-metrics-centroids-arrays sf-metrics-silhouette sf-metrics-silhouette-invariants sf-metrics-silhouette-scope sf-metrics-silhouette-arrays sf-metrics-ari sf-metrics-ari-invariants sf-metrics-ari-scope sf-metrics-ari-overflow sf-metrics-ari-large-46341 sf-metrics-ari-large-46342 sf-metrics-ari-large-65536 sf-metrics-ari-large-65537 sf-metrics-report sf-metrics-report-invariants sf-metrics-report-scope sf-metrics-report-rounding sf-confusion-matrix sf-confusion-format sf-confusion-invariants sf-confusion-scope sf-confusion-derived sf-metrics-averaging sf-metrics-averaging-invariants sf-metrics-averaging-scope sf-metrics-enums sf-metrics-enums-invariants sf-metrics-enums-scope sf-metrics-classification sf-metrics-classification-invariants sf-metrics-classification-scope sf-metrics-roc sf-metrics-roc-invariants sf-metrics-roc-scope sf-metrics-logloss sf-metrics-logloss-invariants sf-metrics-logloss-scope sf-metrics-median sf-metrics-median-invariants sf-metrics-median-scope sf-metrics-mape-r2 sf-metrics-mape-r2-invariants sf-metrics-mape-r2-scope sf-metrics-regression-invariants sf-metrics-regression-scope sf-metrics-regression sf-metrics-regression-arrays sf-solve-qr-invariants sf-solve-qr sf-solve-qr-scales sf-solve-qr-scope sf-solve-auto sf-solve-auto-nonfinite sf-solve-auto-scope sf-solve-auto-pivots sf-solve-ridge-defaults sf-solve-ridge sf-solve-ridge-invariants sf-solve-ridge-scope sf-solve sf-solve-invariants sf-solve-scope sf-solve-pivots sf-solve-spd-scaled sf-solve-spd-upper sf-solve-spd-scope sf-solve-spd sf-solve-spd-invariants sf-matrix-pca-state sf-matrix-pca sf-matrix-pca-invariants sf-matrix-eigen-tuple sf-matrix-eigen sf-matrix-eigen-ieee sf-matrix-eigen-invariants sf-floating-field-constants sf-real-unordered-relations sf-floating-unordered-constants sf-floating-unordered-matrix sf-params-method-values sf-params-nil sf-params-nil-overloads sf-matrix-print sf-matrix-selection sf-matrix-cols-callable sf-matrix-selection-sequence sf-matrix-symmetry sf-matrix-symmetry-ieee sf-matrix-symmetry-default-scope sf-matrix-extrema sf-matrix-extrema-ieee sf-matrix-moments sf-matrix-moments-ieee sf-matrix-moments-saved sf-matrix-special-ieee sf-matrix-static-fields sf-matrix-static-shadow sf-matrix-special sf-matrix-scalar-directions sf-matrix-products sf-matrix-operator-state sf-matrix-operators sf-matrix-operator-conversions sf-matrix-lines-format sf-matrix-lines sf-matrix-lines-saved sf-matrix-conversion-typed-field sf-matrix-conversion-late-function sf-matrix-conversion-early-function sf-matrix-conversion-field-shadow sf-matrix-conversion-state sf-matrix-conversion-casts sf-matrix-conversion-overloads sf-matrix-conversion-shadow sf-matrix-conversion-fields sf-matrix-conversions sf-matrix-signatures sf-matrix-type-shadow sf-matrix-foundation sf-matrix-vector-rows sf-matrix-output sf-vector-general-formats sf-vector-precision-saved sf-vector-precision sf-vector-precision-boundaries sf-vector-operators sf-vector-operator-state sf-vector-operator-target sf-vector-operator-ieee sf-vector-operator-lvalues sf-vector-operator-fields sf-vector-print-shadow sf-vector-normalization sf-vector-print sf-vector-normalization-saved sf-vector-numeric-values sf-vector-numeric-saved sf-real-ieee-compound sf-real-ieee-arithmetic sf-real-ieee-literals sf-real-ieee-constants sf-real-ieee-promoted sf-math-elementary-ieee sf-vector-math-saved sf-vector-math-transforms sf-callable-name-shadow sf-vector-callback-values sf-vector-callback-state sf-vector-callback-saved sf-lambda-overload-arity sf-vector-slice-state sf-vector-slices sf-vector-implicit-state sf-vector-cast-shadow sf-vector-cast-member-shadow sf-vector-implicit-values sf-vector-cast sf-ml-vector-implicit sf-ml-vector-field sf-ml-vector-values sf-ml-vector-inferred sf-ml-vector-saved sf-ml-vector-module-shadow sf-vector-format-boundaries sf-vector-signatures sf-vector-type-shadow sf-vector-properties sf-vector-values sf-vector-foundation sf-system-qualified-groupby-chain sf-system-tick-fields sf-ml-seed sf-ml-seed-state sf-ml-seed-tick-window sf-system-tick-type-shadow sf-system-tick-variable-shadow sf-ml-label-saved sf-ml-label-module-shadow sf-ml-label-arrays sf-ml-label-state sf-lifecycle sf-lifecycle-shadow sf-lifecycle-inferred sf-lifecycle-module-shadow sf-linq-groupby-static sf-linq-groupby-static-type-shadow sf-linq-groupby-static-variable-shadow sf-linq-groupby-static-no-import sf-linq-groupby-static-state sf-linq-groupby-comparer-values sf-linq-groupby-comparer-state sf-linq-groupby-comparer-nil-keys sf-linq-groupby-no-import sf-linq-groupby-values sf-linq-groupby-state sf-linq-groupby-record-keys sf-linq-groupby-forms sf-linq-groupby-sources sf-linq-groupby-shadow sf-linq-groupby-nonfinite sf-linq-groupby-cursor sf-groupby-base-types sf-interface-base-types sf-ml-exceptions-namespace sf-ml-exceptions-shadow sf-ml-exceptions-messages sf-record-search-policy sf-record-search-classes sf-record-search sf-collection-interface-boxes sf-grouping-list-records sf-grouping-list-values sf-groupby-property-metadata sf-groupby-metadata sf-groupby-shadow sf-groupby-sources sf-groupby-state sf-groupby-cursor sf-groupby-record-keys sf-groupby-nonfinite sf-groupby-forms sf-groupby-values sf-groupby-keys sf-groupby-enumerator sf-grouping-interface-state sf-grouping-interface-names sf-generic-type-arguments sf-grouping-interface-metadata sf-console-object-array sf-console-object-array-width sf-console-object-array-qualified sf-console-object-array-state sf-console-object-array-order sf-order-types sf-order-fixed sf-order-dispose sf-order-wrapped-reentry sf-order-state sf-order-reentry sf-order-strings sf-order-records sf-array-minmax-linq-mutation sf-array-minmax-linq-values sf-array-minmax-linq-records sf-array-minmax-mutation sf-array-minmax-state sf-array-minmax-values sf-array-minmax-records sf-tuple-extrema-types sf-tuple-extrema-values sf-tuple-extrema-state sf-tuple-extrema-records sf-tuple-extrema-explicit-types sf-generic-minmax-signed-zero-output sf-generic-minmax-values sf-generic-minmax-records sf-generic-minmax-classes sf-generic-minmax-array-conversion sf-generic-minmax-nonfinite-output sf-alias-tuples-inventory sf-alias-names-enum sf-alias-tuples sf-alias-tuples-shadow sf-tuple-print sf-tuple-print-state sf-print-free-ref-array sf-object-array-boxes sf-print-free-state sf-print-free sf-print-free-saved sf-print-free-params sf-print-map-factories sf-print-lines-value sf-print-views sf-print-scalar sf-print-scalar-state sf-default sf-combinatorics-fixed sf-combinatorics sf-combinatorics-state aggregate-evaluation aggregate-value-records aggregate-overloads sf-aggregate-numeric sf-aggregate-records sf-aggregate sf-dictionary-evaluation sf-dictionary-state sf-dictionary sf-array-operation-state sf-array-operation-evaluation sf-array-record-transforms sf-array-procedure-values sf-array-transforms sf-projection-callables sf-projection sf-projection-state sf-count-state sf-count-equality sf-count-evaluation sf-count-predicate sf-count-value index-evaluation index-directions index-reverse-records list-index-records list-index-explicit-records sf-index-snapshot sf-index-explicit-records sf-index-builtin-records index-class-values sf-index-values sf-index-records sf-array-receiver-state sf-array-equality-records sf-array-equality-policy sf-array-equality-contract sf-count-bounds-equality sf-average-state sf-average real-aggregate-nonfinite single-aggregate-nonfinite sf-conversion-state sf-fixed-sequence-views sf-sequence-conversions sf-join-state sf-join-aliases sf-object-string sf-string-evaluation sf-string-aliases signed-remainder-values sf-mutation-state sf-arithmetic sf-reader-shadow sf-array-evaluation sf-grouped-readers sf-array-saved-readers sf-scalar-casts sf-cast-shadow sf-cast-qualified sf-types sf-shadow sf-readers sf-callable-types record-property-replacement ini-class-property-output record-property-output record-interface-properties class-property-shapes class-property-output collection-object-state collection-object-references collection-text-identity native-collection-method-identity nested-collection-mutation nested-collections-text collection-scalar-text collection-array-names collection-native-elements collection-framework-elements saved-runtime-receiver-aliases saved-object-method-identity saved-object-receiver-identity saved-runtime-types saved-runtime-native-types runtime-type-name-priority file-runtime-types interface-object-identity-methods interface-object-overload-lookup interface-object-contract-priority bound-method-shapes bound-interface-method-identity bound-user-method-identity interface-object-text-methods interface-text-contract-priority record-default-text default-text-method-values default-text-overload-lookup interface-collection-defaults interface-collection-text interface-default-output interface-pascal-output arr-inference-copies arr-inference-contexts arr-record-inference arr-inference-sources arr-fixed-inference arr-fixed-field-copies record-override-output-contexts record-override-fields record-self-references association-text-mutation buffer-record-text buffer-object-text buffer-text-mutation buffer-record-print endpoint-record-text endpoint-object-text bound-record-methods bound-record-captures record-tostring-values record-tostring-semantics arrays-record-tostring arrays-class-output ini-constructor-overloads constructor-overload-definitions constructor-private-overload-access constructor-overload-evaluation constructor-overload-semantics record-constructor-overloads comparable-member-overloads comparable-overload-applicability comparable-instance-overloads builtin-comparable-implicit-conversions builtin-comparable-object-adapters builtin-comparable-adapter-policy interface-object-conversions enumeration-interface-method-values collection-interface-method-values interface-method-overloads interface-method-values nongeneric-record-ordering nongeneric-record-comparable nongeneric-comparable nongeneric-comparable-edge callable-operator-policy delegate-containing-equality tuple-create named-tuples named-tuple-alias-shadow record-nested-equality record-field-nil-equality record-reference-equality record-primitive-equality record-virtual-identity record-inherited-identity object-static-equals object-virtual-identity object-identity-methods reflection-identity-methods property-primitive-array-filters collections-qualified-types type-classification type-array-metadata property-array-index-filters mixed-integral-array-concat integral-array-membership integral-array-membership-matrix procedure-repeat routine-structured-numeric-overloads routine-object-overloads constructor-numeric-arguments routine-numeric-arguments routine-numeric-overloads-matrix callable-params-numeric factory-numeric-arguments callable-numeric-arguments scalar-member-implicit-functions scalar-compare-overloads biginteger-equals-methods scalar-instance-equals single-casts tuple-instance-equals tuple-instance-hashes scalar-instance-hashes floating-parse floating-predicates floating-constants tuple-hashes tuple-hash-matrix tuple-ordering object-ordering equality-method-values comparer-method-captures object-scalar-hashes scalar-default-hashes nan-key-signs object-default-comparer object-value-hashing object-key-lookups boxed-enum-identity collection-object-payloads collection-object-properties collection-object-nil native-object-payloads native-object-property object-join object-join-values explicit-sequence explicit-sequence-records write-elements write-elements-records string-slice-read string-slice-read-matrix string-slice-assignment string-slice-assignment-receivers string-slice-assignment-matrix typed-file-elements typed-file-elements-records typed-decimal-file typed-factories binary-factories binary-factory-values typed-file-read-values typed-file-read-records contains-reference-types contains-reference-records contains-reference-values nan-whitespace default-nan-parsing scalar-compare-values scalar-compare-widths enum-method-values scalar-method-values scalar-method-receivers string-method-values biginteger-bytes biginteger-bytes-boundaries biginteger-decimal-format biginteger-format biginteger-format-boundaries roundtrip-format roundtrip-bits roundtrip-edges current-number-symbols)
        string(REPLACE "-" "_" test_name "${fixture}")
        add_test(NAME ${test_name}_compatibility COMMAND ${CMAKE_COMMAND}
            "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
            -DABC_FIXTURE_NAME=${fixture}-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    endforeach()
    add_test(NAME bound_method_association_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=association-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME abstract_dispatch_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=abstract-dispatch-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME object_to_string_override_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=object-override-core-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_object_reference_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=class-object-reference-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME oberon_callable_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=oberon-callable-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_executable(abc_nested_routine_tests tests/nested_routine_tests.cpp)
    target_link_libraries(abc_nested_routine_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_nested_routine_tests PRIVATE /utf-8)
    endif()
    add_test(NAME nested_routines COMMAND abc_nested_routine_tests)
    add_test(NAME nested_routines_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/nested-routines.pas")
    add_executable(abc_fixed_array_tests tests/fixed_array_tests.cpp)
    target_link_libraries(abc_fixed_array_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_fixed_array_tests PRIVATE /utf-8)
    endif()
    add_test(NAME fixed_arrays COMMAND abc_fixed_array_tests)
    add_test(NAME fixed_arrays_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/fixed-arrays.pas")
    add_test(NAME array_literals_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/array-literals.pas")
    add_test(NAME array_constants_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/array-constants.pas")
    add_executable(abc_static_field_tests tests/static_field_tests.cpp)
    target_link_libraries(abc_static_field_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_static_field_tests PRIVATE /utf-8)
    endif()
    add_test(NAME static_fields COMMAND abc_static_field_tests)
    add_test(NAME static_fields_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/static-fields.pas")
    add_test(NAME record_statics_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/record-statics.pas")
    foreach(case_fixture IN ITEMS case1 case2 case3 case4 case5 case6 case7)
        add_test(NAME original_${case_fixture}
            COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/${case_fixture}.pas")
    endforeach()
    foreach(subrange_fixture IN ITEMS diapasons1 diapasons3 incdecdiap1 incdec1 arithm6 cast1 arrayofset2 fileofset1
            set1 set4 set7 set8 setofbyte1 dynarrayofset1 foreachset1)
        add_test(NAME original_${subrange_fixture}
            COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/${subrange_fixture}.pas")
    endforeach()
    foreach(overload_fixture IN ITEMS setinoverload1 overloads2 overloads6)
        add_test(NAME original_${overload_fixture}
            COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/${overload_fixture}.pas")
    endforeach()
    add_test(NAME original_short_class_constructor COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/ShortClassConstructor.pas")
    add_test(NAME original_static_constructor_closure COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/lambdas23.pas")
    add_test(NAME original_class_constructor_closure COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/lambda_closure_class_fields_5.pas")
    add_executable(abc_static_method_tests tests/static_method_tests.cpp)
    target_link_libraries(abc_static_method_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_static_method_tests PRIVATE /utf-8)
    endif()
    add_test(NAME static_methods COMMAND abc_static_method_tests)
    add_executable(abc_static_property_tests tests/static_property_tests.cpp)
    target_link_libraries(abc_static_property_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_static_property_tests PRIVATE /utf-8)
    endif()
    add_test(NAME static_properties COMMAND abc_static_property_tests)
    add_test(NAME static_properties_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/static-properties.pas")
    add_test(NAME original_defaultparams4 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/defaultparams4.pas")
    add_test(NAME original_lambda_static_1 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/lambda_static_1.pas")
    add_test(NAME original_static_property5 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/intellisense_tests/property5.pas")
    add_test(NAME static_methods_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/static-methods.pas")
    add_test(NAME original_lambda_nonstatic_from_static COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/lambda_nonstatic_from_static.pas")
    add_test(NAME original_static_arrays COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/arrays12.pas")
    foreach(original IN ITEMS fileof2 fileofenum1 fileofdiap1 arrayoffile1 binfile1 arrayoftext1 arrayinitializer1 arrays7 arrays2 arrays3)
        add_test(NAME original_${original} COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/${original}.pas")
        set_tests_properties(original_${original} PROPERTIES RUN_SERIAL TRUE)
    endforeach()
    add_test(NAME original_scalar_typed_files COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/fileof1.pas")
    add_test(NAME original_nested_methods COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/nested1.pas")
    add_test(NAME original_nested_record_reference COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/nested3.pas")
    add_test(NAME original_nested_class_reference COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/nested4.pas")
    add_test(NAME original_nested_result_shadow COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/fResult3.pas")
    add_test(NAME iscii_encodings_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/iscii-encodings.pas")
    add_test(NAME gb18030_encoding_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/gb18030-encoding.pas")
    add_test(NAME double_byte_encodings_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/double-byte-encodings.pas")
    add_test(NAME single_byte_encodings_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/single-byte-encodings.pas")
    add_test(NAME predicate_generics_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/predicate-generics.pas")
    add_test(NAME named_callables_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/named-callables.pas")
    add_test(NAME type_properties_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/type-properties.pas")
    add_test(NAME type_properties_cli COMMAND ${CMAKE_COMMAND} -DABC=$<TARGET_FILE:abc> -DABC_TEST_DIR=${CMAKE_CURRENT_BINARY_DIR} -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/type-properties-cli.cmake")
    add_test(NAME property_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/property-interfaces.pas")
    add_test(NAME set_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/set-interfaces.pas")
    add_test(NAME explicit_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/explicit-interfaces.pas")
    add_test(NAME dictionary_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/dictionary-interfaces.pas")
    add_test(NAME collection_property_writes_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/collection-property-writes.pas")
    add_test(NAME collection_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/collection-interfaces.pas")
    add_test(NAME array_generics_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/array-generics.pas")
    add_test(NAME sequence_sets_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/sequence-sets.pas")
    add_test(NAME sequence_equality COMMAND abc_sequence_equality_tests)
    add_test(NAME sequence_equality_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/sequence-equality.pas")
    add_test(NAME collection_search COMMAND abc_collection_search_tests)
    add_test(NAME collection_search_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/collection-search.pas")
    add_executable(abc_dictionary_comparer_tests tests/dictionary_comparer_tests.cpp)
    target_link_libraries(abc_dictionary_comparer_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_dictionary_comparer_tests PRIVATE /utf-8)
    endif()
    add_test(NAME dictionary_comparers COMMAND abc_dictionary_comparer_tests)
    add_test(NAME dictionary_comparers_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/dictionary-comparers.pas")
    add_executable(abc_hashset_comparer_tests tests/hashset_comparer_tests.cpp)
    target_link_libraries(abc_hashset_comparer_tests PRIVATE abc_core)
    if(MSVC)
        target_compile_options(abc_hashset_comparer_tests PRIVATE /utf-8)
    endif()
    add_test(NAME hashset_comparers COMMAND abc_hashset_comparer_tests)
    add_test(NAME hashset_comparers_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/hashset-comparers.pas")
    add_test(NAME typed_equality COMMAND abc_equality_tests)
    add_test(NAME paired_sorting COMMAND abc_paired_sorting_tests)
    add_test(NAME paired_sorting_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/paired-sorting.pas")
    add_test(NAME system_array_sorting COMMAND abc_array_sorting_tests)
    add_test(NAME array_sorting_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/array-sorting.pas")
    add_test(NAME list_sorting COMMAND abc_list_sorting_tests)
    add_test(NAME list_sorting_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/list-sorting.pas")
    add_test(NAME sorting_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/sorting.pas")
    add_test(NAME comparers_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/comparers.pas")
    add_test(NAME user_enumerables_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/user-enumerables.pas")
    add_test(NAME user_interfaces_example COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/user-interfaces.pas")
    add_test(NAME original_interface_class COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/interface1.pas")
    add_test(NAME single_numbers_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=single-numbers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_realsingle1 COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/realsingle1.pas")
    add_test(NAME cli_bilingual_diagnostics COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/examples/sum.pas"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli-diagnostics.cmake")
    add_executable(abc_number_fallback_tests tests/number_tests.cpp)
    add_test(NAME number_fallback COMMAND abc_number_fallback_tests)
    add_test(NAME big_integer_backend COMMAND abc_big_integer_tests)
    add_test(NAME cli_check COMMAND abc check "${CMAKE_CURRENT_SOURCE_DIR}/examples/sum.pas")
    add_test(NAME cli_run COMMAND abc run "${CMAKE_CURRENT_SOURCE_DIR}/examples/hello.pas")
    set_tests_properties(cli_run PROPERTIES PASS_REGULAR_EXPRESSION "ABC Native")
    add_test(NAME stdlib_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME cli_type_error COMMAND abc check "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/type-error.pas")
    add_test(NAME text_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=text-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    set_tests_properties(cli_type_error PROPERTIES WILL_FAIL TRUE)
    add_test(NAME foundations_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=foundations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME collections_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=collections-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME buffers_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=buffers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME association_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=association-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME linked_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=linked-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME single_node_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=single-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME nil_string_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=nil-strings-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_mutation_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=mutation-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME directory_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=directories-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME rename_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=renames-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_file_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=text-files-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_method_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=text-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_change_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=text-changes-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME loop_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=loops-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME foreach_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=foreach-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME character_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=characters-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME file_operations_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=file-operations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME file_operations_source_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=files-operations-source-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME pabcsystem_file_read_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=pabcsystem-file-read-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME counted_loop_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=counted-loop-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME foreach_index_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=foreach-index-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME foreach_tuple_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=foreach-tuple-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME tuple_declarations_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=tuple-declarations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME tuple_literal_declarations_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=tuple-literal-declarations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME tuple_value_assignment_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=tuple-value-assignment-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME tuple_literal_assignment_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=tuple-literal-assignment-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_benchmark_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-benchmark-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_scalar_eval_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-scalar-eval-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_expression_functions_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-expression-functions-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_expression_matches_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-expression-matches-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_convert_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-convert-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_numeric_convert_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-numeric-convert-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_object_eval_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-object-eval-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_date_expression_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-date-expression-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_expression_binding_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-expression-binding-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_record_layout_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-record-layout-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_timespan_convert_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-timespan-convert-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_guid_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-guid-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME guid_methods_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=guid-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_operator_precedence_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-operator-precedence-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_qualified_types_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-qualified-types-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_date_offset_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-date-offset-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_types_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-types-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_operations_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-operations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_decimal_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-decimal-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_money_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-money-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_date_time_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-datetime-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_guid_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-guid-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME utils_sql_binary_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=utils-sql-binary-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        "-DABC_FIXTURE_DATA=${CMAKE_CURRENT_SOURCE_DIR}/../ReleaseGenerators/Files/Databases/Страны.csv"
        -DABC_FIXTURE_NAME=countries-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_reflection_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=countries-reflection-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_object_methods_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-object-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_inheritance_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-inheritance-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_constructor_order_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-constructor-order-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_inherited_constructor_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-inherited-constructor-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_default_inheritance_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-default-inheritance-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_method_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=country-method-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_loader_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        "-DABC_FIXTURE_DATA=${CMAKE_CURRENT_SOURCE_DIR}/../ReleaseGenerators/Files/Databases/Страны.csv"
        -DABC_FIXTURE_NAME=countries-loader-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME countries_attribute_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=countries-attribute-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME user_property_attributes_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=user-property-attributes-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_signatures_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-signatures-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME inherited_properties_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=inherited-properties-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME static_property_reflection_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=static-property-reflection-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME indexed_property_values_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=indexed-property-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_set_value_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-set-value-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_info_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-info-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_defaults_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-defaults-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_attributes_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-attributes-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_flags_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-flags-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_flags_qualified_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-flags-qualified-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_flags_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-flags-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_flags_qualified_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-flags-qualified-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME reflection_enum_properties_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=reflection-enum-properties-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME short_property_reflection_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=short-property-reflection-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME short_property_accessors_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=short-property-accessors-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME optional_attribute_collections_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=optional-attribute-collections-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_constant_forms_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-constant-forms-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_short_default_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-short-default-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME parameter_member_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=parameter-member-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_return_filter_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-return-filter-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME property_index_filter_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=property-index-filter-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME reflection_enum_edges_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=reflection-enum-edges-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME small_integer_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=small-integers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME unsigned_integer_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=unsigned-integers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME mutation_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=sequence-mutation-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME extended_math_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=extended-math-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME array_output_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=array-output-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME bitwise_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=bitwise-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME console_input_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=console-input-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME console_functions_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=console-functions-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME halt_cli_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/halt-cli.pas"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/halt-cli.cmake")
    add_test(NAME type_names_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=type-names-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME system_services_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=system-services-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME arguments_cli_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/arguments-cli.pas"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/arguments-cli.cmake")
    add_test(NAME file_names_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=file-names-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME directory_sequences_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=directory-sequences-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME console_tuples_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=console-tuples-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME unicode_output_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=unicode-output-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME matrix_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=matrix-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME object_output_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=object-output-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME formatted_output_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=formatted-output-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME print_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=print-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME try_read_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=try-read-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_conversion_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=string-conversion-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_cursor_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=string-cursor-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_member_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=string-members-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_array_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=string-arrays-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_base_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-base-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_prime_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-prime-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_list_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-list-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_factor_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-factor-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_text_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-text-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_fold_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-fold-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME unicode_identifier_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=unicode-identifiers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME unicode_character_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=unicode-character-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME tuple_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=tuple-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_minmax_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=school-minmax-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME big_integer_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=big-integer-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_big_integer_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=school-big-integer-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_truth_table_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=school-truth-table-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_value_method_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-value-method-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_ip_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=school-ip-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ip_sequence_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ip-sequence-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_view_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-view-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME random_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=random-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME school_swap_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=school-swap-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME regex_search_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=regex-search-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_list_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-list-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_query_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-query-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME default_argument_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=default-argument-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME nested_default_argument_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=nested-defaults-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_in1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/in1.pas")
    add_test(NAME original_notin COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/notin.pas")
    add_test(NAME original_arithm7 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/arithm7.pas")
    add_test(NAME original_set9 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/set9.pas")
    add_test(NAME original_hset1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/hset1.pas")
    add_test(NAME original_typed_range COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/typedRange.pas")
    add_test(NAME random_sequences_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=random-sequences-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME real_range_random_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=real-range-random-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ordinal_ranges_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ordinal-ranges-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME hash_set_factories_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=hash-set-factories-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME print_extensions_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=print-extensions-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_set10 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/set10.pas")
    add_test(NAME original_set11 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/set11.pas")
    add_test(NAME set_literals_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=set-literals-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME new_sets_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=new-sets-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME hash_sets_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=hash-sets-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME hash_set_extra_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=hash-set-extra-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME membership_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=membership-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME array_operators_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=array-operators-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME compound_assignments_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=compound-assignments-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_params1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/params1.pas")
    add_test(NAME original_constparam2 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/constparam2.pas")
    foreach(short_string_fixture IN ITEMS shortstring2 shortstring3 constparam1)
        add_test(NAME original_${short_string_fixture}
            COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/${short_string_fixture}.pas")
    endforeach()
    add_test(NAME original_shortstring1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/shortstring1.pas")
    set_tests_properties(original_shortstring1 PROPERTIES RUN_SERIAL TRUE)
    add_test(NAME original_dynarrays1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/dynarrays1.pas")
    add_test(NAME original_decimal1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/decimal1.pas")
    add_test(NAME typed_file_short_strings COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=typed-file-short-strings -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME scalar_serialization_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=scalar-serialization-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME primitive_array_serialization_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=primitive-array-serialization-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_array_serialization_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=string-array-serialization-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME matrix_serialization_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=matrix-serialization-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_params5 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/params5.pas")
    add_test(NAME original_const1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/const1.pas")
    add_test(NAME original_const3 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/const3.pas")
    add_test(NAME original_delegates1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/delegates1.pas")
    add_test(NAME original_delegates2 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/delegates2.pas")
    add_test(NAME original_delegates6 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/delegates6.pas")
    add_test(NAME original_lambda_explicit_types COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/LambdaWithExplicitType.pas")
    add_test(NAME original_lambda_local_const COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/lambdas_closures_15_const.pas")
    add_test(NAME original_list_factory_reverse COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/extensionmethods25.pas")
    add_test(NAME original_person_external COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/CompilationSamples/PersonExternal.pas")
    set_tests_properties(original_person_external PROPERTIES PASS_REGULAR_EXPRESSION "Имя: Иванов  Возраст: 20" TIMEOUT 10)
    add_test(NAME original_short_fun COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/short_fun.pas")
    set_tests_properties(original_short_fun PROPERTIES PASS_REGULAR_EXPRESSION "133" TIMEOUT 10)
    add_test(NAME original_enum3 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/enum3.pas")
    add_test(NAME original_enum4 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/enum4.pas")
    add_test(NAME original_enum7 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/enum7.pas")
    add_test(NAME original_enum8 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/enum8.pas")
    add_test(NAME original_enum9 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/enum9.pas")
    add_test(NAME original_foreachenum1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/foreachenum1.pas")
    add_test(NAME original_for_step1 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/for_step1.pas")
    add_test(NAME ini_files_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=ini-files-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME ini_object_methods_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=ini-object-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME comparable_ranges_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=comparable-ranges-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME enumerations_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=enumerations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_for_step2 COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/for_step2.pas")
    add_test(NAME for_step_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=for-step-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME numeric_literals_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=numeric-literals-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_writer_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=text-writer-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_lines_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=text-lines-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME streaming_text_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=streaming-text-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME streaming_lines_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=streaming-lines-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME file_lines_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=file-lines-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME default_encoding_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=default-encoding-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME text_encodings_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=text-encodings-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME windows_characters_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=windows-characters-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME short_class_bodies_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=short-class-bodies-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_field_initializers_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-field-initializers-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_external_methods_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-external-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_constructors_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-constructors-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_properties_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-properties-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_methods_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-methods-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME class_fields_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=class-fields-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME list_copy_to_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-copy-to-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME explicit_list_types_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=explicit-list-types-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME list_factories_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-factories-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME list_capacity_compatibility COMMAND ${CMAKE_COMMAND}
        "-DABC_RUNNER=$<TARGET_FILE:abc>" "-DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
        -DABC_FIXTURE_NAME=list-capacity-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME timing_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=timing-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_text_flatten_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-text-flatten-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME list_bulk_ranges_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=list-bulk-ranges-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME list_ranges_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=list-ranges-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME replace_copy_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=replace-copy-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME original_if_expression COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/ifexpr2.pas")
    add_test(NAME original_question_expression COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/question1.pas")
    add_test(NAME original_ternary_byte COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/ternary_byte_value.pas")
    add_test(NAME original_question_biginteger COMMAND $<TARGET_FILE:abc> run "${CMAKE_CURRENT_SOURCE_DIR}/../TestSuite/question8.pas")
    add_test(NAME conditional_expressions_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=conditional-expressions-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME matrix_construction_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=matrix-construction-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME matrix_slices_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=matrix-slices-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME collection_callbacks_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=collection-callbacks-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME array_operations_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=array-operations-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME matrix_lines_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=matrix-lines-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME array_views_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=array-views-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME combinatorics_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=combinatorics-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME cartesian_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=cartesian-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME generators_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=generators-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME lambdas_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=lambdas-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME library_callables_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=library-callables-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME callable_values_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=callable-values-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    set_tests_properties(original_params1 original_constparam2 original_params5 original_const1 original_const3 original_delegates1 original_delegates2 original_delegates6 original_lambda_explicit_types original_lambda_local_const PROPERTIES TIMEOUT 10)
    add_test(NAME params_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=params-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME const_out_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=const-out-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_prefix_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-prefix-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_zip_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-zip-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_flatmap_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-flatmap-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_predicate_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-predicate-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_callback_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-callback-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_tools_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-tools-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME string_sequence_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=string-sequence-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_concat_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-concat-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_slice_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-slice-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME numeric_aggregate_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-aggregate-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME partial_sum_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=partial-sum-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME real_range_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=real-range-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME partition_point_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=partition-point-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME big_range_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=big-range-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME stepped_range_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=stepped-range-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
    add_test(NAME sequence_factory_compatibility COMMAND ${CMAKE_COMMAND}
        -DABC_RUNNER=$<TARGET_FILE:abc> -DABC_FIXTURE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures
        -DABC_FIXTURE_NAME=sequence-factory-compat -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/stdlib.cmake")
endif()

install(TARGETS abc RUNTIME DESTINATION bin)
set(abc_countries_csv "${CMAKE_CURRENT_SOURCE_DIR}/../ReleaseGenerators/Files/Databases/Страны.csv")
install(FILES "${abc_countries_csv}" DESTINATION bin/Files/Databases)
install(DIRECTORY examples/ DESTINATION examples)
install(FILES README.md DESTINATION .)
install(FILES stdlib-status.json sf-status.json ml-exceptions-status.json ml-utils-status.json DESTINATION .)
install(FILES licenses/DotNet-Runtime-MIT.txt DESTINATION licenses)
install(FILES licenses/DotNet-ReferenceSource-MIT.txt DESTINATION licenses)
install(FILES licenses/Unicode-License.txt DESTINATION licenses)
install(FILES licenses/LibTomMath-Unlicense.txt DESTINATION licenses)
install(FILES licenses/PCRE2-LICENCE.md DESTINATION licenses)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../doc/license.txt" DESTINATION licenses RENAME PascalABC.NET.txt)

if(ABC_BUILD_IDE)
    find_package(Qt6 6.8 REQUIRED COMPONENTS Widgets)
    qt_add_executable(abc-qt src/main.cpp src/runtime_log.cpp src/ide/message_dialog.cpp src/ide/qt_graph_host.cpp src/ide/theme.cpp)
    qt_add_resources(abc-qt abc_turtle_art PREFIX "/abc"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/../bin/Lib"
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/../bin/Lib/turtle.png")
    target_sources(abc-qt PRIVATE src/graph3d_scene.cpp src/ide/qt_plot_chart.cpp)
    target_compile_definitions(abc-qt PRIVATE ABC_QT_MESSAGE_HOST)
    target_compile_definitions(abc-qt PRIVATE ABC_NATIVE_BUILD_ID="${ABC_BUILD_REVISION}")
    target_link_libraries(abc-qt PRIVATE abc_core Qt6::Widgets)
    qt_add_executable(abc-ide WIN32 MACOSX_BUNDLE src/ide/main.cpp src/runtime_log.cpp src/ide/theme.cpp)
    add_dependencies(abc-ide abc abc-qt)
    if(MSVC)
        target_compile_options(abc-ide PRIVATE /utf-8)
        target_compile_options(abc-qt PRIVATE /utf-8)
    endif()
    target_link_libraries(abc-ide PRIVATE Qt6::Widgets)
    target_compile_definitions(abc-ide PRIVATE ABC_NATIVE_BUILD_ID="${ABC_BUILD_REVISION}")
    if(BUILD_TESTING)
        add_test(NAME native_ide_logs COMMAND ${CMAKE_COMMAND} "-DABC_IDE=$<TARGET_FILE:abc-ide>" "-DABC_TEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/diagnostics-tests" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/ide_log.cmake")
        add_test(NAME native_qt_runner_logs COMMAND ${CMAKE_COMMAND} "-DABC_RUNNER=$<TARGET_FILE:abc-qt>" "-DABC_TEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/diagnostics-tests" -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/qt_runner_log.cmake")
    endif()
    get_target_property(abc_qmake Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(abc_qt_bin "${abc_qmake}" DIRECTORY)
    if(WIN32)
        add_custom_command(TARGET abc-ide POST_BUILD
            COMMAND "${abc_qt_bin}/windeployqt.exe" --no-translations --no-compiler-runtime "$<TARGET_FILE:abc-ide>"
            VERBATIM)
        if(BUILD_TESTING)
            add_custom_command(TARGET abc-ide POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different "${abc_qt_bin}/../plugins/platforms/qoffscreen.dll" "$<TARGET_FILE_DIR:abc-ide>/platforms/qoffscreen.dll"
                VERBATIM)
            install(FILES "${abc_qt_bin}/../plugins/platforms/qoffscreen.dll" DESTINATION bin/platforms)
        endif()
    endif()
    set_target_properties(abc-ide PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "ABC Native"
        MACOSX_BUNDLE_GUI_IDENTIFIER "org.abcnative.ide")
    install(TARGETS abc-ide RUNTIME DESTINATION bin BUNDLE DESTINATION .)
    if(WIN32)
        install(TARGETS abc-launch RUNTIME DESTINATION bin)
        install(FILES scripts/Launch.cmd DESTINATION .)
    endif()
    if(APPLE)
        add_custom_command(TARGET abc-ide POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:abc-qt>" "$<TARGET_FILE_DIR:abc-ide>/abc-qt"
            VERBATIM)
        install(PROGRAMS "$<TARGET_FILE:abc-qt>" DESTINATION "$<TARGET_FILE_NAME:abc-ide>.app/Contents/MacOS")
        install(FILES "${abc_countries_csv}" DESTINATION "$<TARGET_FILE_NAME:abc-ide>.app/Contents/Resources/Files/Databases")
    else()
        install(TARGETS abc-qt RUNTIME DESTINATION bin)
        if(UNIX)
            set_target_properties(abc-ide abc-qt PROPERTIES INSTALL_RPATH "\$ORIGIN/../lib")
        endif()
    endif()
    if(BUILD_TESTING)
        add_test(NAME qt_editor COMMAND abc-ide --smoke-test -platform offscreen)
        add_test(NAME qt_runtime_error COMMAND abc-ide --smoke-runtime-error -platform offscreen)
        add_test(NAME qt_type_properties COMMAND abc-ide --smoke-type-properties -platform offscreen)
        add_executable(abc_graph_wpf_qt_tests tests/graph_wpf_qt_tests.cpp)
        add_executable(abc_graphabc_qt_tests tests/graphabc_qt_tests.cpp)
        target_link_libraries(abc_graphabc_qt_tests PRIVATE Qt6::Gui)
        add_dependencies(abc_graphabc_qt_tests abc-qt)
        foreach(profile pixels pixel-values pixel-scope window-title pen-scope lines line-overloads draw-rectangle draw-ellipses brush-fills combined-shapes angular-shapes rounded-rects flood-fill)
            if(profile STREQUAL "pixels")
                set(mode pixels)
            elseif(profile STREQUAL "pixel-values")
                set(mode values)
            elseif(profile STREQUAL "window-title")
                set(mode title)
            elseif(profile STREQUAL "pen-scope")
                set(mode pen)
            elseif(profile STREQUAL "lines")
                set(mode lines)
            elseif(profile STREQUAL "line-overloads")
                set(mode line-overloads)
            elseif(profile STREQUAL "draw-rectangle")
                set(mode draw-rectangle)
            elseif(profile STREQUAL "draw-ellipses")
                set(mode draw-ellipses)
            elseif(profile STREQUAL "brush-fills")
                set(mode brush-fills)
            elseif(profile STREQUAL "combined-shapes")
                set(mode combined-shapes)
            elseif(profile STREQUAL "angular-shapes")
                set(mode angular-shapes)
            elseif(profile STREQUAL "rounded-rects")
                set(mode rounded-rects)
            elseif(profile STREQUAL "flood-fill")
                set(mode flood-fill)
            else()
                set(mode mixed)
            endif()
            string(REPLACE "-" "_" test_name "${profile}")
            add_test(NAME qt_graphabc_${test_name} COMMAND abc_graphabc_qt_tests
                $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-abc-${profile}-compat.pas" ${mode})
            set_tests_properties(qt_graphabc_${test_name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 40)
        endforeach()
        add_executable(abc_graphabc_host_tests tests/graphabc_host_tests.cpp src/ide/qt_graph_host.cpp src/ide/qt_plot_chart.cpp
            src/ide/message_dialog.cpp src/ide/theme.cpp src/graph3d_scene.cpp)
        target_include_directories(abc_graphabc_host_tests PRIVATE src)
        target_link_libraries(abc_graphabc_host_tests PRIVATE abc_core Qt6::Widgets)
        add_test(NAME qt_graphabc_windows COMMAND abc_graphabc_host_tests)
        set_tests_properties(qt_graphabc_windows PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 10)
        target_link_libraries(abc_graph_wpf_qt_tests PRIVATE Qt6::Gui)
        add_dependencies(abc_graph_wpf_qt_tests abc-qt)
        add_test(NAME qt_graph_wpf_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-image.pas")
        add_test(NAME qt_graph_wpf_pen_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-pen-image.pas" pen)
        add_test(NAME qt_turtle_wpf_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/turtle-wpf-image.pas" turtle)
        add_test(NAME qt_graph_wpf_arc_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-arc-image.pas" arc)
        add_test(NAME qt_graph_wpf_point_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-point-image.pas" point)
        add_test(NAME qt_graph_wpf_polygon_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-polygon-image.pas" polygon)
        add_test(NAME qt_graph_wpf_window_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-window-image.pas" window)
        add_test(NAME qt_graph_wpf_image_load COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-image-load.pas" bitmap)
        add_test(NAME qt_graph_wpf_text_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-text-image.pas" text)
        add_test(NAME qt_graph_wpf_drawtext_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-drawtext-image.pas" drawtext)
        add_test(NAME qt_graph_wpf_rect_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-rect-image.pas" rect)
        add_test(NAME qt_graph_wpf_coordinates_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-coordinates-image.pas" coordinates)
        add_test(NAME qt_graph_wpf_arrows_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-arrows-image.pas" arrows)
        add_test(NAME qt_graph_wpf_lines_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-lines-image.pas" lines)
        add_test(NAME qt_graph_wpf_pixels_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-pixels-image.pas" pixels)
        add_test(NAME qt_graph_wpf_set_pixels_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-set-pixels-image.pas" pixel-cells)
        add_test(NAME qt_graph_wpf_pixel_budget COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-pixel-budget.pas" pixel-budget)
        add_test(NAME qt_graph3d_cube_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-cube-image.pas" cube3d)
        add_test(NAME qt_graph3d_boxes_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-boxes-image.pas" boxes3d)
        add_test(NAME qt_graph3d_spheres_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-spheres-image.pas" spheres3d)
        add_test(NAME qt_graph3d_object_images COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-object-image.pas" object3d)
        add_test(NAME qt_graph3d_cones_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-cones-image.pas" cones3d)
        add_test(NAME qt_graph3d_rotations_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-rotations-image.pas" rotations3d)
        add_test(NAME qt_graph3d_scale_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-scale-image.pas" scale3d)
        add_test(NAME qt_graph3d_local_move_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-local-move-image.pas" local-move3d)
        add_test(NAME qt_graph3d_camera_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-camera-image.pas" camera3d)
        add_test(NAME qt_graph3d_triangle_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph3d-triangle-image.pas" triangle3d)
        add_test(NAME qt_plot_wpf_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/plot-wpf-image.pas" plot)
        add_test(NAME qt_plot_wpf_markers COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/plot-wpf-markers.pas" markers)
        add_test(NAME qt_plot_wpf_series_images COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/plot-wpf-series.pas" plot-series)
        add_test(NAME qt_plot_wpf_grid_image COMMAND abc_graph_wpf_qt_tests
            $<TARGET_FILE:abc-qt> "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/plot-wpf-grid.pas" plot-grid)
        set_tests_properties(qt_graph_wpf_image qt_graph_wpf_pen_image qt_turtle_wpf_image
            qt_graph_wpf_arc_image qt_graph_wpf_point_image qt_graph_wpf_polygon_image
            qt_graph_wpf_window_image qt_graph_wpf_image_load qt_graph_wpf_text_image qt_graph_wpf_drawtext_image
            qt_graph_wpf_rect_image qt_graph_wpf_coordinates_image qt_graph_wpf_arrows_image qt_graph_wpf_lines_image qt_graph_wpf_pixels_image qt_graph_wpf_set_pixels_image
            qt_graph_wpf_pixel_budget
            qt_graph3d_cube_image
            qt_graph3d_boxes_image qt_graph3d_spheres_image qt_graph3d_object_images qt_graph3d_cones_image
            qt_graph3d_rotations_image
            qt_graph3d_scale_image
            qt_graph3d_local_move_image
            qt_graph3d_camera_image
            qt_graph3d_triangle_image
            qt_plot_wpf_image qt_plot_wpf_markers qt_plot_wpf_series_images qt_plot_wpf_grid_image
            PROPERTIES TIMEOUT 20)
        add_executable(abc_qt_message_tests tests/qt_message_tests.cpp src/ide/message_dialog.cpp src/ide/theme.cpp)
        target_link_libraries(abc_qt_message_tests PRIVATE abc_core Qt6::Widgets)
        if(MSVC)
            target_compile_options(abc_qt_message_tests PRIVATE /utf-8)
        endif()
        add_dependencies(abc_qt_message_tests abc-ide)
        add_test(NAME qt_show_message COMMAND abc_qt_message_tests -platform offscreen)
        set_tests_properties(qt_editor qt_runtime_error qt_type_properties qt_show_message PROPERTIES TIMEOUT 20)
    endif()
    if(APPLE)
        set(abc_deploy_executable "$<TARGET_FILE_NAME:abc-ide>.app")
        set(abc_deploy_runner "ADDITIONAL_EXECUTABLES \"${abc_deploy_executable}/Contents/MacOS/$<TARGET_FILE_NAME:abc-qt>\"")
    else()
        set(abc_deploy_executable "$<TARGET_FILE:abc-ide>")
        set(abc_deploy_runner "")
    endif()
    # Keep executable paths quoted, including spaces and non-ASCII directories.
    qt_generate_deploy_script(TARGET abc-ide OUTPUT_SCRIPT abc_deploy
        CONTENT "qt_deploy_runtime_dependencies(
            EXECUTABLE \"${abc_deploy_executable}\"
            ${abc_deploy_runner}
            GENERATE_QT_CONF BIN_DIR bin PLUGINS_DIR bin
            NO_TRANSLATIONS NO_COMPILER_RUNTIME
        )")
    install(SCRIPT ${abc_deploy})
    if(BUILD_TESTING AND UNIX AND NOT APPLE AND TARGET Qt6::QOffscreenIntegrationPlugin)
        install(FILES "$<TARGET_FILE:Qt6::QOffscreenIntegrationPlugin>" DESTINATION bin/platforms)
        add_test(NAME qt_installed_editor COMMAND ${CMAKE_COMMAND}
            "-DABC_BUILD_DIR=${CMAKE_CURRENT_BINARY_DIR}" "-DABC_CONFIG=$<CONFIG>"
            "-DABC_GRAPH_TEST=$<TARGET_FILE:abc_graph_wpf_qt_tests>"
            "-DABC_GRAPH_FIXTURE=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/graph-wpf-image.pas"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/qt_installed_editor.cmake")
        set_tests_properties(qt_installed_editor PROPERTIES TIMEOUT 90)
    endif()
endif()

if(ABC_BUILD_TK)
    set(ABC_TCL_LIBRARY "" CACHE FILEPATH "Tcl 8.6 import/shared library")
    set(ABC_TK_LIBRARY "" CACHE FILEPATH "Tk 8.6 import/shared library")
    set(ABC_TCL_RUNTIME_DIR "" CACHE PATH "Directory containing tcl8.6 and tk8.6 script directories")
    set(ABC_TCL_DLL "" CACHE FILEPATH "Tcl 8.6 Windows DLL")
    set(ABC_TK_DLL "" CACHE FILEPATH "Tk 8.6 Windows DLL")
    set(ABC_TCL_EXTRA_DLLS "" CACHE STRING "Additional runtime DLLs required by Tcl/Tk")
    if(NOT EXISTS "${ABC_TCL_LIBRARY}" OR NOT EXISTS "${ABC_TK_LIBRARY}"
        OR NOT EXISTS "${ABC_TCL_RUNTIME_DIR}/tcl8.6/init.tcl"
        OR NOT EXISTS "${ABC_TCL_RUNTIME_DIR}/tk8.6/tk.tcl")
        message(FATAL_ERROR "Set ABC_TCL_LIBRARY, ABC_TK_LIBRARY and ABC_TCL_RUNTIME_DIR to a Tcl/Tk 8.6 distribution")
    endif()
    add_executable(abc-tk WIN32 src/tcl/launcher.cpp)
    add_custom_target(abc-tk-ui ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:abc-tk>/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/src/tcl/editor.tcl" "$<TARGET_FILE_DIR:abc-tk>/ui/editor.tcl")
    add_dependencies(abc-tk abc-tk-ui)
    target_link_libraries(abc-tk PRIVATE abc_core "${ABC_TCL_LIBRARY}" "${ABC_TK_LIBRARY}")
    if(WIN32)
        target_link_libraries(abc-tk PRIVATE shell32 user32)
        if(NOT EXISTS "${ABC_TCL_DLL}" OR NOT EXISTS "${ABC_TK_DLL}")
            message(FATAL_ERROR "Set ABC_TCL_DLL and ABC_TK_DLL for a portable Windows build")
        endif()
        add_custom_command(TARGET abc-tk POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ABC_TCL_DLL}" "${ABC_TK_DLL}" "$<TARGET_FILE_DIR:abc-tk>")
        install(FILES "${ABC_TCL_DLL}" "${ABC_TK_DLL}" DESTINATION bin)
        get_filename_component(abc_tcl_bin "${ABC_TCL_DLL}" DIRECTORY)
        if(EXISTS "${abc_tcl_bin}/zlib1.dll")
            list(APPEND ABC_TCL_EXTRA_DLLS "${abc_tcl_bin}/zlib1.dll")
        endif()
        if(ABC_TCL_EXTRA_DLLS)
            add_custom_command(TARGET abc-tk POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different ${ABC_TCL_EXTRA_DLLS} "$<TARGET_FILE_DIR:abc-tk>")
            install(FILES ${ABC_TCL_EXTRA_DLLS} DESTINATION bin)
        endif()
    endif()
    add_dependencies(abc-tk abc)
    add_custom_command(TARGET abc-tk POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:abc-tk>/ui"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_CURRENT_SOURCE_DIR}/src/tcl/editor.tcl" "$<TARGET_FILE_DIR:abc-tk>/ui/editor.tcl"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${ABC_TCL_RUNTIME_DIR}/tcl8.6" "$<TARGET_FILE_DIR:abc-tk>/../lib/tcl8.6"
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${ABC_TCL_RUNTIME_DIR}/tk8.6" "$<TARGET_FILE_DIR:abc-tk>/../lib/tk8.6")
    install(TARGETS abc-tk RUNTIME DESTINATION bin)
    install(FILES src/tcl/editor.tcl DESTINATION share/abc)
    install(DIRECTORY "${ABC_TCL_RUNTIME_DIR}/tcl8.6" "${ABC_TCL_RUNTIME_DIR}/tk8.6" DESTINATION lib)
    if(BUILD_TESTING)
        add_test(NAME tk_editor COMMAND abc-tk --smoke-test)
        set_tests_properties(tk_editor PROPERTIES TIMEOUT 20)
    endif()
endif()

if(MSVC)
    set(CMAKE_INSTALL_UCRT_LIBRARIES TRUE)
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION bin)
    include(InstallRequiredSystemLibraries)
endif()

if(BUILD_TESTING)
    get_property(abc_all_tests DIRECTORY PROPERTY TESTS)
    if(abc_all_tests)
        set_property(TEST ${abc_all_tests} APPEND PROPERTY ENVIRONMENT_MODIFICATION "ABC_NATIVE_LOG_DIR=set:${CMAKE_CURRENT_BINARY_DIR}/test-logs")
    endif()
endif()
set(CPACK_GENERATOR ZIP)
set(CPACK_PACKAGE_FILE_NAME "ABC-Native-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
include(CPack)
