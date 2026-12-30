# vic unit tests
# All tests are compiled into one executable, test cases are registered by name.
# Test case names are prefixed with the module name (util_, color_, gpr_, ...)
# so that ctest can run them per module via --filter.

add_executable(vic_tests
  test_main.cpp
  io_stub.cpp
  test_util.cpp
  test_color.cpp
  test_drv.cpp
  test_gpr_lines.cpp
  test_gpr_box_rect.cpp
  test_gpr_circle_disc_sector.cpp
  test_gpr_triangle_polyline.cpp
  test_gpr_fill.cpp
  test_gpr_aa.cpp
  test_dc.cpp
  test_shader.cpp
  test_txr_tc.cpp
  test_sprite.cpp
  test_multihead.cpp
  test_heads_compile.cpp
  test_heads_frame.cpp
  test_epd_1in69e.cpp
  test_avl_array.cpp
  test_vicpic.cpp
  test_vicpic_smooth.cpp
  test_perf.cpp
  test_widget.cpp
  test_widget_place.cpp
  test_widget_place_a.cpp
  test_widget_place_b.cpp
  test_widget_place_c.cpp
  test_widget_place_d.cpp
  test_widget_canvas.cpp
  test_widget_marquee.cpp
  test_layout.cpp
  test_framebuffer.cpp
  test_rgb565.cpp
  test_offset.cpp
  test_burnin_guard.cpp
  test_fonts.cpp
  test_vector_font.cpp
)

target_link_libraries(vic_tests PRIVATE vic::vic)

set_target_properties(vic_tests PROPERTIES
  CXX_STANDARD          11
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS        OFF
)

if(MSVC)
  # MSVC has no /std:c++11, C++14 is the lowest available standard.
  # /permissive- enforces two-phase name lookup like GCC/Clang do.
  target_compile_options(vic_tests PRIVATE
    /W4 /permissive- /utf-8 /EHsc /std:c++14 /Zc:__cplusplus
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:/WX>
  )
  if(VIC_TEST_ASAN)
    target_compile_options(vic_tests PRIVATE /fsanitize=address /Zi)
    target_link_options(vic_tests PRIVATE /INCREMENTAL:NO)
  endif()
else()
  target_compile_options(vic_tests PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:-Werror>
    # GCC's optimizer reports false positives for the index arrays of avl_array (an index can be the
    # INVALID_IDX marker in its view), keep them as warnings in optimized builds; a local widget in the
    # widget chain is a dangling pointer for GCC, but the widget dtor removes it from the chain
    $<$<CXX_COMPILER_ID:GNU>:-Wno-error=array-bounds -Wno-error=stringop-overflow -Wno-error=dangling-pointer>
  )
  if(VIC_TEST_ASAN)
    target_compile_options(vic_tests PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g)
    target_link_options(vic_tests PRIVATE -fsanitize=address,undefined)
  endif()
endif()

# one ctest entry per module
foreach(mod util color drv gpr dc shader txr tc sprite multihead heads epd avl vicpic perf widget framebuffer rgb565 offset burnin fonts layout)
  add_test(NAME vic.${mod} COMMAND vic_tests --filter ${mod}_)
endforeach()

# Settings of an application (vic_config.h, included by vic_cfg.h with VIC_INCLUDE_CONFIG_H): its own test program.
# All other programs don't define it and test the defaults.
add_executable(vic_tests_config test_main.cpp test_config.cpp)
target_link_libraries(vic_tests_config PRIVATE vic::vic)
target_include_directories(vic_tests_config PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/config)
target_compile_definitions(vic_tests_config PRIVATE VIC_INCLUDE_CONFIG_H)
set_target_properties(vic_tests_config PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
if(MSVC)
  target_compile_options(vic_tests_config PRIVATE
    /W4 /permissive- /utf-8 /EHsc /std:c++14 /Zc:__cplusplus
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:/WX>
  )
else()
  target_compile_options(vic_tests_config PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:-Werror>
    # a local widget in the widget chain, see vic_tests
    $<$<CXX_COMPILER_ID:GNU>:-Wno-error=dangling-pointer>
  )
endif()
add_test(NAME vic.config COMMAND vic_tests_config --filter config_)

# Layout engine at compile time (layout.h): its own test program, as it needs C++14. The checks are static_asserts,
# so building it is the test: the compiler works the designs out and compares them with the expected results.
add_executable(vic_tests_layout test_main.cpp io_stub.cpp test_layout_constexpr.cpp)
target_link_libraries(vic_tests_layout PRIVATE vic::vic)
set_target_properties(vic_tests_layout PROPERTIES CXX_STANDARD 14 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
if(MSVC)
  target_compile_options(vic_tests_layout PRIVATE
    /W4 /permissive- /utf-8 /EHsc /std:c++14 /Zc:__cplusplus
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:/WX>
  )
else()
  target_compile_options(vic_tests_layout PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:-Werror>
  )
endif()
add_test(NAME vic.layout_constexpr COMMAND vic_tests_layout --filter layout_constexpr_)

# LVGL adapter (src/gui/lvgl.h): its own test program, only with -DVIC_LVGL_DIR=<LVGL 9 checkout, the folder
# lvgl>, vic itself never needs LVGL. LVGL is built with its default warnings and test/lvgl/lv_conf.h, its
# headers are system headers for the test (the vic warning set is not LVGL's).
if(VIC_LVGL_DIR)
  enable_language(C)
  file(GLOB_RECURSE VIC_LVGL_SOURCES ${VIC_LVGL_DIR}/src/*.c)
  add_library(vic_lvgl STATIC ${VIC_LVGL_SOURCES})
  get_filename_component(VIC_LVGL_PARENT ${VIC_LVGL_DIR} DIRECTORY)
  target_include_directories(vic_lvgl SYSTEM PUBLIC ${VIC_LVGL_PARENT} ${CMAKE_CURRENT_SOURCE_DIR}/lvgl)
  target_compile_definitions(vic_lvgl PUBLIC LV_CONF_INCLUDE_SIMPLE)

  add_executable(vic_tests_lvgl test_main.cpp test_gui_lvgl.cpp)
  target_link_libraries(vic_tests_lvgl PRIVATE vic::vic vic_lvgl)
  set_target_properties(vic_tests_lvgl PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(vic_tests_lvgl PRIVATE
      /W4 /permissive- /utf-8 /EHsc /std:c++14 /Zc:__cplusplus
      $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:/WX>
    )
  else()
    target_compile_options(vic_tests_lvgl PRIVATE
      -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
      $<$<BOOL:${VIC_WARNINGS_AS_ERRORS}>:-Werror>
    )
  endif()
  add_test(NAME vic.gui_lvgl COMMAND vic_tests_lvgl --filter gui_lvgl_)
endif()

# micro benchmark (not a test)
add_executable(vic_bench bench.cpp)
target_link_libraries(vic_bench PRIVATE vic::vic)
set_target_properties(vic_bench PROPERTIES CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
if(MSVC)
  target_compile_options(vic_bench PRIVATE /W4 /permissive- /utf-8 /EHsc /std:c++14)
else()
  target_compile_options(vic_bench PRIVATE -Wall -Wextra)
endif()
