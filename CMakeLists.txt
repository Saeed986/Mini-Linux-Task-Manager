cmake_minimum_required(VERSION 3.24)

project(LinuxMiniTaskManager VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Charts Test)

qt_standard_project_setup()

qt_add_executable(LinuxMiniTaskManager
    src/main.cpp
    src/domain/ProcessInfo.h
    src/domain/MonitoringSnapshot.h
    src/domain/SystemStats.h
    src/monitoring/ProcReader.cpp
    src/monitoring/ProcReader.h
    src/monitoring/ProcessCollector.cpp
    src/monitoring/ProcessCollector.h
    src/monitoring/ProcessCpuTracker.cpp
    src/monitoring/ProcessCpuTracker.h
    src/monitoring/SystemStatsCalculator.cpp
    src/monitoring/SystemStatsCalculator.h
    src/monitoring/SystemMonitor.cpp
    src/monitoring/SystemMonitor.h
    src/processes/ProcessController.cpp src/processes/ProcessController.h
    src/processes/ProcessActionWorker.cpp src/processes/ProcessActionWorker.h
    src/gui/FluentIcons.cpp
    src/gui/FluentIcons.h
    src/gui/MainWindow.cpp
    src/gui/MainWindow.h
    src/gui/NavigationSidebar.cpp
    src/gui/NavigationSidebar.h
    src/gui/ProcessFilterProxy.cpp
    src/gui/ProcessFilterProxy.h
    src/gui/ProcessItemDelegate.cpp
    src/gui/ProcessItemDelegate.h
    src/gui/ProcessTableModel.cpp
    src/gui/ProcessTableModel.h
    src/gui/PerformanceWidget.cpp src/gui/PerformanceWidget.h
)
set_target_properties(LinuxMiniTaskManager PROPERTIES
    AUTOMOC ON
)
target_link_libraries(LinuxMiniTaskManager
    PRIVATE
        Qt6::Widgets
        Qt6::Charts
)

target_include_directories(LinuxMiniTaskManager PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(LinuxMiniTaskManager PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)

if(BUILD_TESTING)
    qt_add_executable(domain_model_tests
        tests/test_domain_models.cpp
        src/domain/ProcessInfo.h
        src/domain/SystemStats.h
    )

    target_link_libraries(domain_model_tests PRIVATE Qt6::Test)
    target_include_directories(domain_model_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(domain_model_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME domain_model_tests COMMAND domain_model_tests)

    qt_add_executable(system_statistics_tests
        tests/test_system_statistics.cpp
        src/domain/SystemStats.h
        src/monitoring/ProcReader.cpp
        src/monitoring/ProcReader.h
        src/monitoring/SystemStatsCalculator.cpp
        src/monitoring/SystemStatsCalculator.h
    )

    target_link_libraries(system_statistics_tests PRIVATE Qt6::Test)
    target_include_directories(system_statistics_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(system_statistics_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME system_statistics_tests COMMAND system_statistics_tests)

    qt_add_executable(process_monitoring_tests
        tests/test_process_monitoring.cpp
        src/domain/ProcessInfo.h
        src/domain/SystemStats.h
        src/monitoring/ProcReader.cpp
        src/monitoring/ProcReader.h
        src/monitoring/ProcessCollector.cpp
        src/monitoring/ProcessCollector.h
        src/monitoring/ProcessCpuTracker.cpp
        src/monitoring/ProcessCpuTracker.h
    )

    target_link_libraries(process_monitoring_tests PRIVATE Qt6::Test)
    target_include_directories(process_monitoring_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(process_monitoring_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(NAME process_monitoring_tests COMMAND process_monitoring_tests)

    qt_add_executable(system_monitor_tests
        tests/test_system_monitor.cpp
        src/domain/MonitoringSnapshot.h
        src/domain/ProcessInfo.h
        src/domain/SystemStats.h
        src/monitoring/ProcReader.cpp src/monitoring/ProcReader.h
        src/monitoring/ProcessCollector.cpp src/monitoring/ProcessCollector.h
        src/monitoring/ProcessCpuTracker.cpp src/monitoring/ProcessCpuTracker.h
        src/monitoring/SystemStatsCalculator.cpp src/monitoring/SystemStatsCalculator.h
        src/monitoring/SystemMonitor.cpp src/monitoring/SystemMonitor.h
    )
    target_link_libraries(system_monitor_tests PRIVATE Qt6::Test)
    target_include_directories(system_monitor_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(system_monitor_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME system_monitor_tests COMMAND system_monitor_tests)

    qt_add_executable(gui_model_tests
        tests/test_gui_models.cpp
        src/domain/ProcessInfo.h
        src/gui/ProcessFilterProxy.cpp
        src/gui/ProcessFilterProxy.h
        src/gui/ProcessTableModel.cpp
        src/gui/ProcessTableModel.h
    )
    target_link_libraries(gui_model_tests PRIVATE Qt6::Test)
    target_include_directories(gui_model_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(gui_model_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME gui_model_tests COMMAND gui_model_tests)

    qt_add_executable(process_controller_tests tests/test_process_controller.cpp src/domain/ProcessInfo.h src/monitoring/ProcReader.cpp src/monitoring/ProcReader.h src/processes/ProcessController.cpp src/processes/ProcessController.h)
    target_link_libraries(process_controller_tests PRIVATE Qt6::Test)
    target_include_directories(process_controller_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(process_controller_tests PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME process_controller_tests COMMAND process_controller_tests)
endif()
