# SPDX-FileCopyrightText: 2026 Eike Hein <hein@kde.org>
# SPDX-License-Identifier: BSD-2-Clause

find_program(Tic_EXECUTABLE NAMES tic NO_CMAKE_FIND_ROOT_PATH
    DOC "Path to tic on the build host")
mark_as_advanced(Tic_EXECUTABLE)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Tic
    REQUIRED_VARS Tic_EXECUTABLE
    REASON_FAILURE_MESSAGE "Install tic from ncurses on the build host or configure with -DBUILD_TERMINFO=OFF.")

if(Tic_FOUND AND NOT TARGET Tic::Tic)
    add_executable(Tic::Tic IMPORTED)
    set_target_properties(Tic::Tic PROPERTIES IMPORTED_LOCATION "${Tic_EXECUTABLE}")
endif()

include(FeatureSummary)
set_package_properties(Tic PROPERTIES
    URL "https://invisible-island.net/ncurses/"
    DESCRIPTION "Terminfo compiler")
