cmake_minimum_required(VERSION 3.21)

project(LAG_Inc VERSION 1.0 LANGUAGES CXX)

# Configuration du langage C++

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Configuration automatique de Qt

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# Bibliothèques Qt nécessaires

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

# Fichiers de l'application

add_executable(LAG_Inc

        src/main.cpp

        src/views/AuthWindow.cpp
        src/views/AuthWindow.h

        src/views/DashboardWindow.cpp
        src/views/DashboardWindow.h

        src/views/ProjectTemplates.cpp
        src/views/ProjectTemplates.h

        src/views/TimesheetPage.cpp
        src/views/TimesheetPage.h

        src/views/ApprovalPage.cpp
        src/views/ApprovalPage.h

        src/security/PasswordHash.h
)

# Liaison avec les bibliothèques Qt

target_link_libraries(LAG_Inc PRIVATE
        Qt6::Widgets
        Qt6::Sql
)

# Tests automatisés

include(CTest)

if(BUILD_TESTING)

    add_executable(test_password
            tests/test_password.cpp
    )

    target_link_libraries(test_password PRIVATE
            Qt6::Core
    )

    add_test(NAME password_hash COMMAND test_password)

endif()

# Encodage UTF-8 sous Windows avec MSVC

if(MSVC)

    target_compile_options(LAG_Inc PRIVATE /utf-8)

    if(TARGET test_password)
        target_compile_options(test_password PRIVATE /utf-8)
    endif()

endif()