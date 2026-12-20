cmake_minimum_required(VERSION 3.16)
set(PATCH_VERSION "1" CACHE STRING "Patch version number")
project(bulk_server VERSION 0.0.${PATCH_VERSION})

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)
find_package(Boost REQUIRED CONFIG COMPONENTS program_options system)

add_library(async SHARED async.cpp output_pipeline.cpp)
target_include_directories(async PUBLIC .)
target_link_libraries(async PRIVATE Threads::Threads)

add_executable(async_demo main.cpp)
target_link_libraries(async_demo PRIVATE async)

add_executable(bulk_server
        bulk_server.cpp
        server.cpp
        session.cpp
        network_router.cpp
)
target_link_libraries(bulk_server PRIVATE async Threads::Threads Boost::program_options Boost::system)

option(WITH_GTEST "Build with Google Test" ON)
if(WITH_GTEST)
    include(FetchContent)
    FetchContent_Declare(googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.17.0
            GIT_SHALLOW ON)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_executable(test_async test_async.cpp)
    target_link_libraries(test_async PRIVATE async GTest::gtest_main Threads::Threads)
    include(GoogleTest)
    gtest_discover_tests(test_async)
endif()

if (MSVC)
    target_compile_options(async PRIVATE /W4)
    target_compile_options(async_demo PRIVATE /W4)
    target_compile_options(bulk_server PRIVATE /W4)
    if(WITH_GTEST)
        target_compile_options(test_async PRIVATE /W4)
    endif()
else()
    target_compile_options(async PRIVATE -Wall -Wextra -pedantic -Werror)
    target_compile_options(async_demo PRIVATE -Wall -Wextra -pedantic -Werror)
    target_compile_options(bulk_server PRIVATE -Wall -Wextra -pedantic -Werror)
    if(WITH_GTEST)
        target_compile_options(test_async PRIVATE -Wall -Wextra -pedantic -Werror)
    endif()
endif()

install(TARGETS async async_demo bulk_server
        LIBRARY DESTINATION lib
        RUNTIME DESTINATION bin)
install(FILES async.h DESTINATION include)

set(CPACK_GENERATOR "DEB")
set(CPACK_PACKAGE_NAME "bulk_server")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_CONTACT "Kirill Panishev")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Kirill Panishev")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)

include(CPack)