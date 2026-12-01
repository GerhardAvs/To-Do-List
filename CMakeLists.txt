cmake_minimum_required(VERSION 3.16)
project(ToDoList LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
# compile_commands.json lets editors (clangd) find the Qt and include/ headers.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Model classes (no Qt, no console): shared by every program.
add_library(todo_model STATIC
    src/Task.cpp
    src/PriorityTask.cpp
    src/TaskWithDate.cpp
    src/TaskList.cpp
    src/FileManager.cpp
)
target_include_directories(todo_model PUBLIC include)
# rapidcsv: header-only CSV library (BSD-3), used only inside FileManager.cpp.
target_include_directories(todo_model SYSTEM PRIVATE third_party/rapidcsv)

add_executable(priority-test tests/PriorityTaskTest.cpp)
target_link_libraries(priority-test PRIVATE todo_model)

add_executable(file-test tests/FileManagerTest.cpp)
target_link_libraries(file-test PRIVATE todo_model)

# Phase 3: Qt parts.
find_package(Qt6 COMPONENTS Widgets Sql REQUIRED)

# SQLite persistence (QtSql), shared by the console program and its test.
add_library(todo_db STATIC src/DatabaseManager.cpp)
target_link_libraries(todo_db PUBLIC todo_model Qt6::Sql)

# Console program: loads the tasks from tasks.db when it starts.
add_executable(todo-console src/main.cpp src/Menu.cpp src/InputValidator.cpp)
target_link_libraries(todo-console PRIVATE todo_db)

add_executable(database-test tests/DatabaseManagerTest.cpp)
target_link_libraries(database-test PRIVATE todo_db)

# Loads styles/main.qss at runtime; the source path is the last place where it is searched.
add_library(todo_style STATIC src/AppStyle.cpp)
target_link_libraries(todo_style PUBLIC todo_model Qt6::Widgets)
target_compile_definitions(todo_style PRIVATE TODO_STYLE_FILE="${CMAKE_SOURCE_DIR}/styles/main.qss")

add_executable(task-dialog-demo
    tests/TaskDialogDemo.cpp
    src/TaskDialog.cpp
    include/TaskDialog.hpp   # listed so AUTOMOC finds Q_OBJECT
)
target_link_libraries(task-dialog-demo PRIVATE todo_style)

# Main window of the Qt app (MainWindow + TaskDialog).
add_executable(todo-gui
    src/mainGui.cpp
    src/MainWindow.cpp
    include/MainWindow.hpp   # listed so AUTOMOC finds Q_OBJECT
    src/TaskRow.cpp
    src/TaskDialog.cpp
    include/TaskDialog.hpp
)
target_link_libraries(todo-gui PRIVATE todo_db todo_style)
