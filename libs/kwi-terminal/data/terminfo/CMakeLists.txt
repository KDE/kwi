# SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

set(terminfo_source "${CMAKE_CURRENT_SOURCE_DIR}/kwi.terminfo")
set(terminfo_dir "${CMAKE_CURRENT_BINARY_DIR}/terminfo")

execute_process(COMMAND "${Tic_EXECUTABLE}" -x -c "${terminfo_source}"
    RESULT_VARIABLE tic_result)
if(NOT tic_result STREQUAL "0")
    message(FATAL_ERROR "${Tic_EXECUTABLE} could not check Kwi's terminfo entry. Use tic from ncurses or configure with -DBUILD_TERMINFO=OFF.")
endif()

add_custom_command(
    OUTPUT terminfo.stamp
    COMMAND ${CMAKE_COMMAND} -E rm -rf "${terminfo_dir}"
    COMMAND $<TARGET_FILE:Tic::Tic> -x -o "${terminfo_dir}" "${terminfo_source}"
    COMMAND ${CMAKE_COMMAND} -E touch terminfo.stamp
    DEPENDS Tic::Tic "${terminfo_source}"
    COMMENT "Compiling Kwi's terminfo entry"
    VERBATIM)
add_custom_target(kwi-terminfo ALL DEPENDS terminfo.stamp)
set_property(TARGET kwi-terminfo PROPERTY ADDITIONAL_CLEAN_FILES "${terminfo_dir}")

if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    set(terminfo_subdir site-terminfo)
else()
    set(terminfo_subdir terminfo)
endif()

# tic determines the directory layout for xterm-kwi and its alias.
install(DIRECTORY "${terminfo_dir}/" DESTINATION "${KDE_INSTALL_DATADIR}/${terminfo_subdir}")
target_compile_definitions(kwi-terminal PRIVATE KWI_TERMINFO_DIR="${KDE_INSTALL_FULL_DATADIR}/${terminfo_subdir}")
