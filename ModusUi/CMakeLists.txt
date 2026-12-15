file(GLOB_RECURSE MODUSUI_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/Core/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Common/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Windows/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Platform/Linux/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Platform/macOS/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Window/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Input/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/Compositor/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/Text/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/RHI/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/Metal/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/UI/*/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Controls/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Themes/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Resources/*.cpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/Debug/*.cpp")

if(MODUSUI_BACKEND STREQUAL "vulkan")
  list(APPEND MODUSUI_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/Vulkan/VulkanDevice.cpp")
endif()

add_library(ModusUi ${MODUSUI_SOURCES})
add_library(ModusUi::ModusUi ALIAS ModusUi)

target_compile_features(ModusUi PUBLIC cxx_std_20)
set_target_properties(ModusUi PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)

target_include_directories(ModusUi PUBLIC "${CMAKE_SOURCE_DIR}")
target_include_directories(ModusUi PRIVATE "${stb_SOURCE_DIR}")

target_link_libraries(ModusUi PRIVATE glfw freetype yogacore harfbuzz)
modusui_apply_warnings(ModusUi)

if(MODUSUI_BACKEND STREQUAL "vulkan")
  target_link_libraries(ModusUi PRIVATE Vulkan::Vulkan)

  find_program(GLSLANG_VALIDATOR glslangValidator
    HINTS "$ENV{VULKAN_SDK}/Bin" "$ENV{VULKAN_SDK}/bin")
  if(NOT GLSLANG_VALIDATOR)
    message(FATAL_ERROR "ModusUi: glslangValidator not found. Install the Vulkan SDK or set MODUSUI_BACKEND=null-ish (metal on macOS).")
  endif()

  set(SHADER_GEN_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
  file(MAKE_DIRECTORY "${SHADER_GEN_DIR}")

  foreach(SHADER_NAME color)
    foreach(STAGE vert frag)
      set(SHADER_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/Rendering/Vulkan/shaders/${SHADER_NAME}.${STAGE}")
      set(SHADER_HEADER "${SHADER_GEN_DIR}/${SHADER_NAME}_${STAGE}_spv.h")
      add_custom_command(
        OUTPUT "${SHADER_HEADER}"
        COMMAND "${GLSLANG_VALIDATOR}" -V "${SHADER_SOURCE}" -x --variable-name "${SHADER_NAME}_${STAGE}_spv" -o "${SHADER_HEADER}"
        DEPENDS "${SHADER_SOURCE}"
        COMMENT "Compiling ${SHADER_NAME}.${STAGE}")
      list(APPEND SHADER_HEADERS "${SHADER_HEADER}")
    endforeach()
  endforeach()

  add_custom_target(ModusUiShaders DEPENDS ${SHADER_HEADERS})
  add_dependencies(ModusUi ModusUiShaders)
  target_include_directories(ModusUi PRIVATE "${SHADER_GEN_DIR}")
endif()

if(MODUSUI_BUILD_EXAMPLES)
  foreach(EXAMPLE Hello Gallery MultiWindow)
    set(EXAMPLE_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/Examples/${EXAMPLE}/main.cpp")
    if(EXISTS "${EXAMPLE_SOURCE}")
      add_executable(ModusUi${EXAMPLE} "${EXAMPLE_SOURCE}")
      target_link_libraries(ModusUi${EXAMPLE} PRIVATE ModusUi)
      modusui_apply_warnings(ModusUi${EXAMPLE})
    endif()
  endforeach()
endif()
