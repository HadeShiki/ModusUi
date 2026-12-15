add_executable(ModusUiTests
  test_main.cpp
  test_memory.cpp
  test_text.cpp
  test_layout_events.cpp
  test_binding.cpp
  test_tokens.cpp
  test_resolver.cpp
  test_theme_switch.cpp
  test_compositor_scale.cpp
  test_compositor_geometry.cpp
  test_hit_testing.cpp
  test_bidi.cpp
  test_autosize.cpp)

target_link_libraries(ModusUiTests PRIVATE ModusUi doctest::doctest)
modusui_apply_warnings(ModusUiTests)

add_test(NAME ModusUiTests COMMAND ModusUiTests)
