cmake_minimum_required(VERSION 3.19)
project(Lab4 LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(Lab4
    WIN32 MACOSX_BUNDLE
    main.cpp
    widget.cpp
    widget.h
    cshape.h
    ccircle.h
    cstorage.h
    crectangle.h
    cscene.h
    cgroup.h
    cgroup.cpp
    cshapefactory.h
    cshapefactory.cpp
    ceditorshapefactory.h
    README.md
    carrow.h
)

target_link_libraries(Lab4
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS Lab4
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Lab4
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
