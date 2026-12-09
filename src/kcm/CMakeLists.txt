include(KDEInstallDirs)

add_definitions(-DTRANSLATION_DOMAIN="mygoterialdecoration")

find_package(Qt${QT_MAJOR_VERSION} REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    UiTools
    DBus
)

find_package(KF6 REQUIRED COMPONENTS
    Config
    ConfigWidgets
    CoreAddons
    I18n
    KCMUtils
    Service
)

set(KCM_SRCS
    kcm.cpp
    DetectDialog.cc
    ExceptionDialog.cc
    ExceptionModel.cc
    ExceptionListWidget.cc
    TilingLayoutPreview.h
)

ki18n_wrap_ui(KCM_SRCS
    config.ui
)

add_library(mygoterialdecoration_kcm MODULE ${KCM_SRCS})

target_link_libraries(mygoterialdecoration_kcm
    PUBLIC
        materialdecoration_core
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::UiTools
        Qt::DBus
        KF6::ConfigCore
        KF6::ConfigGui
        KF6::ConfigWidgets
        KF6::CoreAddons
        KF6::I18n
        KF6::KCMUtils
        KF6::WindowSystem
)

target_include_directories(mygoterialdecoration_kcm
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

install(TARGETS mygoterialdecoration_kcm DESTINATION ${KDE_INSTALL_PLUGINDIR}/org.kde.kdecoration3.kcm/)
install(FILES mygoterialdecoration_kcm.json DESTINATION ${KDE_INSTALL_METAINFODIR})
kcmutils_generate_desktop_file(mygoterialdecoration_kcm)
