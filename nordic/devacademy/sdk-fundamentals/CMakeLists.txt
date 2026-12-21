# SPDX-License-Identifier: Apache-2.0

cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(blinky)

set(EXERCISE l6_e1)

target_sources(app PRIVATE src/${EXERCISE}.c)
target_sources_ifdef(CONFIG_MYFUNCTION app PRIVATE src/myfunction.c)
target_sources_ifdef(CONFIG_APP_MAX30102 app PRIVATE src/max30102.c)