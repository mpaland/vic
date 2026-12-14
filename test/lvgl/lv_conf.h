///////////////////////////////////////////////////////////////////////////////
// \brief LVGL configuration of the LVGL adapter test (test_gui_lvgl.cpp)
// Only what differs from LVGL's defaults (lv_conf_template.h of LVGL lists them all).
// Included by C and C++ files: macros only.
///////////////////////////////////////////////////////////////////////////////

#ifndef LV_CONF_H    // the name LVGL checks (lv_conf_internal.h)
#define LV_CONF_H

// LV_COLOR_FORMAT_DEFAULT stays LVGL's default: the adapter sets XRGB8888 for its display

// LVGL's own allocator on a static pool, no OS
#define LV_MEM_SIZE                   (64U * 1024U)
#define LV_USE_OS                     LV_OS_NONE

// no examples, no demos
#define LV_BUILD_EXAMPLES             0

#endif  // LV_CONF_H
