# vic demos
# The graphic demos use the Windows head (head/Windows.h) on Windows and the X11 head
# (head/X11.h, needs libx11-dev) on Linux, with -DVIC_DEMO_SDL=ON the SDL head (head/SDL.h,
# needs SDL3, e.g. libsdl3-dev) on any platform. Every demo is one .cpp file in this folder
# which implements demo(), the head and main() are provided by windows/main.cpp,
# linux/main.cpp resp. sdl/main.cpp

# head demos: one small portable program per head (heads/<head>.cpp with its own main()),
# the io layer heads/io_trace.cpp has no hardware behind it and dumps the command / data
# stream to stdout; it is the template for a real io layer
set(VIC_HEAD_DEMOS AMOLED BA6x Digole EPD_1IN69E HD44780 ILI9325 IT8951 JD79667 MAX7219 MIPI_DCS PCD8544 SSD1306 SSD1322 SSD1327 SSD1331 SSD1351
                   SSD1680 ST7565 ST7920 STPxxP05 UC8151 seven_segment dummy framebuffer RGB565 memory multihead burnin_guard)

foreach(demo ${VIC_HEAD_DEMOS})
  add_executable(vic_head_${demo} heads/${demo}.cpp heads/io_trace.cpp)
  target_link_libraries(vic_head_${demo} PRIVATE vic::vic)
  set_target_properties(vic_head_${demo} PROPERTIES
    CXX_STANDARD          14
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS        OFF
  )
  if(MSVC)
    target_compile_options(vic_head_${demo} PRIVATE /W4 /permissive- /utf-8 /EHsc)
  else()
    target_compile_options(vic_head_${demo} PRIVATE -Wall -Wextra)
  endif()
endforeach()

if(VIC_DEMO_SDL)
  find_package(SDL3 REQUIRED CONFIG)
  set(VIC_DEMO_MAIN sdl/main.cpp)
  set(VIC_DEMO_LIBS SDL3::SDL3)
elseif(WIN32)
  set(VIC_DEMO_MAIN windows/main.cpp)
  set(VIC_DEMO_LIBS user32 gdi32)
else()
  find_package(X11)
  if(NOT X11_FOUND)
    message(STATUS "vic demos need Windows, X11 (libx11-dev) or -DVIC_DEMO_SDL=ON, skipped")
    return()
  endif()
  set(VIC_DEMO_MAIN linux/main.cpp)
  set(VIC_DEMO_LIBS X11::X11)
endif()

set(VIC_DEMOS demo_sprite demo_clock demo_aa demo_font demo_vecfont demo_gauges demo_widget demo_input demo_keyboard demo_focus demo_fill demo_slideshow demo_layout demo_burnin)

foreach(demo ${VIC_DEMOS})
  add_executable(vic_${demo} ${VIC_DEMO_MAIN} ${demo}.cpp)
  target_link_libraries(vic_${demo} PRIVATE vic::vic ${VIC_DEMO_LIBS})
  target_include_directories(vic_${demo} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  if(WIN32)
    target_compile_definitions(vic_${demo} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
  endif()
  if(demo STREQUAL "demo_layout")
    # the layout demo shows the screens of boards up to 800 x 480 pixels 1 : 1, with a line of text below
    target_compile_definitions(vic_${demo} PRIVATE VIC_DEMO_WIDTH=800 VIC_DEMO_HEIGHT=824 VIC_DEMO_ZOOM=1U)
  endif()
  if(VIC_DEMO_SDL AND WIN32 AND TARGET SDL3::SDL3-shared)
    # the demo runs from the build folder: copy SDL3.dll next to it
    add_custom_command(TARGET vic_${demo} POST_BUILD
                       COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:SDL3::SDL3-shared> $<TARGET_FILE_DIR:vic_${demo}>)
  endif()
  set_target_properties(vic_${demo} PROPERTIES
    CXX_STANDARD          14
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS        OFF
  )
  if(MSVC)
    target_compile_options(vic_${demo} PRIVATE /W4 /permissive- /utf-8 /EHsc)
  else()
    target_compile_options(vic_${demo} PRIVATE -Wall -Wextra)
  endif()
endforeach()
