find_package(Qt6 REQUIRED COMPONENTS Test)

# Motor matemático e conversões (sem interface)
qt_add_executable(tst_engine tst_engine.cpp reference.h)
target_link_libraries(tst_engine PRIVATE pcalccore Qt6::Test)
add_test(NAME engine COMMAND tst_engine)

# Ligação com a interface: teclas, área de transferência, histórico, preferências
qt_add_executable(tst_app tst_app.cpp)
target_link_libraries(tst_app PRIVATE pcalcui Qt6::Test)
add_test(NAME app COMMAND tst_app)

# A janela de verdade: teclado físico, cliques, modos e tamanhos
qt_add_executable(tst_window tst_window.cpp)
target_link_libraries(tst_window PRIVATE pcalcui pcalcuiplugin Qt6::Test)
add_test(NAME window COMMAND tst_window)

add_test(NAME cli-version COMMAND pcalc --version)
set_tests_properties(cli-version PROPERTIES PASS_REGULAR_EXPRESSION "pcalc ${PROJECT_VERSION}")
add_test(NAME cli-help COMMAND pcalc --help)
set_tests_properties(cli-help PROPERTIES PASS_REGULAR_EXPRESSION "--expression")
