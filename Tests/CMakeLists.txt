add_executable(ModusUiTests
  test_main.cpp
  test_memory.cpp
  test_text.cpp
  test_layout_events.cpp
  test_binding.cpp)

target_link_libraries(ModusUiTests PRIVATE ModusUi doctest::doctest)
modusui_apply_warnings(ModusUiTests)

add_test(NAME ModusUiTests COMMAND ModusUiTests)
