# If not stated otherwise in this file or this component's LICENSE file the
# following copyright and licenses apply:
#
# Copyright 2022 Liberty Global Service B.V.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

cmake_minimum_required(VERSION 3.5)
project(cobalt-launcher)

find_package(PkgConfig)

set(CMAKE_CXX_STANDARD 14)
set(CXX_STANDARD_REQUIRED YES)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror")

include_directories(src/.)

pkg_search_module(JSONCPP REQUIRED "jsoncpp")
find_package(rpcserver REQUIRED)

if (WSRPC_COBALT_EVERGREEN_LITE)
    add_definitions(-DENABLE_EVERGREEN_LITE=1)
    find_library(COBALT_LIBRARY loader_app REQUIRED HINTS ${CMAKE_PREFIX_PATH}${COBALT_LIBRARY_HINT})
else()
    find_library(COBALT_LIBRARY cobalt REQUIRED)
endif()

include_directories(
    ${JSONCPP_INCLUDE_DIRS}
    ${RPCSERVER_INCLUDE_DIRS}
)

link_directories(
    ${JSONCPP_LIBRARY_DIRS}
    ${RPCSERVER_LIBRARY_DIRS}
)

set(SOURCE_FILES
    src/main.cc
    src/cobalt_rpc_ws.cc
    src/cobalt_config.cc
)

#AS_CONNECTOR is utility to connect to APIs offered by Liberty Global Application Services
#This makes it Liberty Global specific, do not enable for deployments outside of Liberty Global devices
#In future we aim to replace this api usage gradually with associated Firebolt APIs when these become generally available
if (ENABLE_AS_CONNECTOR)
    set(SOURCE_FILES ${SOURCE_FILES} src/as_utils.cc)
    add_definitions(-DENABLE_AS_CONNECTOR=1)
endif()

add_executable(${PROJECT_NAME} ${SOURCE_FILES})

target_link_libraries(${PROJECT_NAME}
    ${JSONCPP_LIBRARIES}
    rpcserver
    jansson
)

if(ENABLE_NPLB)
    target_link_libraries(${PROJECT_NAME} nplb)
    add_definitions(-DENABLE_NPLB=1)
else()
    target_link_libraries(${PROJECT_NAME} ${COBALT_LIBRARY})
endif()

if (ENABLE_AS_CONNECTOR)
    target_link_libraries(${PROJECT_NAME}
        asconnector
        rdkloggers
        pthread
        websocketclient
    )
endif()

install (TARGETS ${PROJECT_NAME} DESTINATION bin)
