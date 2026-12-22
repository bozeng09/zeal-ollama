# Copyright (C) Zeal Ollama contributors
# SPDX-License-Identifier: GPL-3.0-or-later
find_package(Qt6 REQUIRED COMPONENTS Network)
add_library(Translation STATIC ollamaclient.cpp)
target_link_libraries(Translation PUBLIC Qt6::Network PRIVATE Util)

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(translation_test translation_test.cpp)
    target_link_libraries(translation_test PRIVATE Translation Qt6::Test)
    zeal_add_test(translation_test)

    find_package(Qt6 REQUIRED COMPONENTS WebEngineWidgets)
    add_executable(page_test page_test.cpp)
    target_link_libraries(page_test PRIVATE Qt6::WebEngineWidgets Qt6::Test)
    zeal_add_test(page_test)
endif()
