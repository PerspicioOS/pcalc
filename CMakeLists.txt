cmake_minimum_required(VERSION 3.21)
project(PCalc VERSION 0.1.1 LANGUAGES CXX
        DESCRIPTION "Compact, fast and minimalist calculator for Perspicio OS")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(PCALC_BUILD_TESTS "Compilar os testes automáticos" ON)

find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Svg Qml Quick QuickControls2)
# Boost.Multiprecision: só cabeçalhos, usados na compilação; o programa não depende do Boost
find_path(BOOST_INCLUDE_DIR boost/multiprecision/cpp_dec_float.hpp REQUIRED)
include(GNUInstallDirs)
qt_standard_project_setup(REQUIRES 6.7)
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# ---------- Motor matemático (C++ puro, sem Qt e sem interface) ----------
add_library(pcalccore STATIC
    src/core/number.h src/core/number.cpp
    src/core/token.h
    src/core/evaluator.h src/core/evaluator.cpp
    src/core/expression.h src/core/expression.cpp
    src/core/units.h src/core/units.cpp
)
set_target_properties(pcalccore PROPERTIES AUTOMOC OFF)
target_include_directories(pcalccore PUBLIC src)
target_include_directories(pcalccore SYSTEM PUBLIC ${BOOST_INCLUDE_DIR})
target_compile_options(pcalccore PRIVATE -Wall -Wextra)

# ---------- Interface (módulo QML interno, usado pelo programa e pelos testes) ----------
qt_add_library(pcalcui STATIC)

qt_add_qml_module(pcalcui
    URI PCalc
    VERSION 1.0
    DEPENDENCIES QtQuick
    SOURCES
        src/app/settings.h src/app/settings.cpp
        src/app/formatting.h src/app/formatting.cpp
        src/app/history.h src/app/history.cpp
        src/app/calculator.h src/app/calculator.cpp
        src/app/converter.h src/app/converter.cpp
        src/app/systeminfo.h
        src/ui/iconprovider.h src/ui/iconprovider.cpp
    QML_FILES
        qml/Main.qml
        qml/Key.qml
        qml/FitText.qml
        qml/Display.qml
        qml/BasicPad.qml
        qml/ScientificPad.qml
        qml/AngleSwitch.qml
        qml/CalculatorPane.qml
        qml/UnitCard.qml
        qml/ConverterPane.qml
        qml/HistoryDialog.qml
        qml/SettingsDialog.qml
        qml/controls/OptionSelector.qml
        qml/controls/SettingRow.qml
        qml/controls/SettingSwitch.qml
)
qt_add_resources(pcalcui icons
    PREFIX "/pcalc/icons"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons"
    FILES assets/icons/pcalc.svg assets/icons/backspace.svg assets/icons/swap.svg assets/icons/copy.svg
)
target_include_directories(pcalcui PUBLIC src PRIVATE src/app src/ui)
target_compile_definitions(pcalcui PUBLIC PCALC_VERSION="${PROJECT_VERSION}")
target_compile_options(pcalcui PRIVATE -Wall -Wextra)
target_link_libraries(pcalcui PUBLIC
    pcalccore Qt6::Core Qt6::Gui Qt6::Svg Qt6::Qml Qt6::Quick Qt6::QuickControls2)

# ---------- Aplicativo ----------
qt_add_executable(pcalc src/main.cpp)
target_link_libraries(pcalc PRIVATE pcalcui pcalcuiplugin)

# A aparência (tema, janela Liquid Glass com desfoque do KWin, barra de título, menus, diálogos,
# avisos) vem do módulo QML Perspicio.UI (pacote qml6-module-perspicio-ui), instalado no
# sistema. A PCalc não leva cópia da biblioteca.

# ---------- Instalação ----------
install(TARGETS pcalc RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES data/pcalc.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES data/org.perspicioos.pcalc.metainfo.xml DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES docs/pcalc.1 DESTINATION ${CMAKE_INSTALL_MANDIR}/man1)
install(FILES assets/icons/pcalc.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)

# ---------- Testes ----------
if(PCALC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
