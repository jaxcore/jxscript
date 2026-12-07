idf_build_get_property(http_benchmark JXSCRIPT_HTTP_BENCHMARK)
if(http_benchmark)
    idf_component_register(SRCS "http-bench.c" PRIV_REQUIRES
        espressif__quickjs-ng esp_wifi esp_netif esp_event lwip nvs_flash esp_timer)
    set(JXNODE_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../jxnode" CACHE PATH "JXNode source tree")
    include(FetchContent)
    set(cached_llhttp "${JXNODE_SOURCE_DIR}/build-command/_deps/llhttp-release")
    if(NOT FETCHCONTENT_SOURCE_DIR_LLHTTP AND EXISTS "${cached_llhttp}/include/llhttp.h")
        set(FETCHCONTENT_SOURCE_DIR_LLHTTP "${cached_llhttp}")
    endif()
    FetchContent_Declare(llhttp
        URL https://codeload.github.com/nodejs/llhttp/tar.gz/refs/tags/release/v9.4.3
        URL_HASH SHA256=1eb813c7437b31a87496a1cd3ed79f00746720f5e7e29c79b42c02cb69f36c39
        SOURCE_SUBDIR jxnode-no-subproject)
    FetchContent_MakeAvailable(llhttp)
    target_sources(${COMPONENT_LIB} PRIVATE "${JXNODE_SOURCE_DIR}/host/http-fields.c"
        "${llhttp_SOURCE_DIR}/src/api.c" "${llhttp_SOURCE_DIR}/src/http.c" "${llhttp_SOURCE_DIR}/src/llhttp.c")
    target_include_directories(${COMPONENT_LIB} PRIVATE "${JXNODE_SOURCE_DIR}/host" "${llhttp_SOURCE_DIR}/include")
    target_add_binary_data(${COMPONENT_LIB} "${JXNODE_SOURCE_DIR}/src/buffer.js" TEXT)
    target_add_binary_data(${COMPONENT_LIB} "${JXNODE_SOURCE_DIR}/host/http-request.js" TEXT)
    target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/http-bench.js" TEXT)
elseif(JXSCRIPT_BENCHMARK)
    idf_component_register(SRCS "../../benchmarks/jit.c" PRIV_REQUIRES esp_timer espressif__quickjs-ng)
else()
    idf_component_register(SRCS "main.c" PRIV_REQUIRES log espressif__quickjs-ng esp_timer)
endif()
