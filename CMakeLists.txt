cmake_minimum_required(VERSION 3.16)

project(RmcPlantAutomation VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick QuickControls2)

qt_standard_project_setup(REQUIRES 6.10)

# Content of downloaded design from Figma to Qt or similar
if (EXISTS "${CMAKE_CURRENT_LIST_DIR}/importedcontent/CMakeLists.txt")
    add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/importedcontent)
endif()

#Define the application executable and its source files.
qt_add_executable(appRmcPlantAutomation
    main.cpp
    core/PlantEnums.h
    core/TelemetryData.h
    core/MixDesign.h
    core/BatchData.h
    repositories/MixDesignRepository.h
    repositories/MixDesignRepository.cpp
    services/BatchValidator.h
    services/BatchValidator.cpp
    simulator/IPlantInterface.h
    simulator/PlantSimulatorWorker.h
    simulator/PlantSimulatorWorker.cpp
    controller/PlantController.h
    controller/PlantController.cpp
)


#Register QML files as a Qt QML module and associate them with your executable.
qt_add_qml_module(
    appRmcPlantAutomation
    URI RmcPlantAutomation
    VERSION 1.0
    QML_FILES qml/Main.qml
    QML_FILES qml/PlantDashboard.qml
    SOURCES core/PlantEnums.h

)

#Configure properties of an existing build target.
set_target_properties(appRmcPlantAutomation PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

#Define where the built application should be installed.
target_link_libraries(appRmcPlantAutomation
    PRIVATE
        Qt6::Quick
        Qt6::QuickControls2
)

install(TARGETS appRmcPlantAutomation
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)