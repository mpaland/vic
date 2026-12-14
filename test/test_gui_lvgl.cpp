///////////////////////////////////////////////////////////////////////////////
// \brief Tests for gui/lvgl.h: LVGL renders on a memory head, every rendered
// area is one blit(), a refresh ends with one present()
// Built only with -DVIC_LVGL_DIR=<LVGL 9 checkout> (test/CMakeLists.txt)
///////////////////////////////////////////////////////////////////////////////

#include "vic_test.h"
#include "head/memory.h"
#include "gui/lvgl.h"

namespace {

typedef vic::head::memory<48, 32> head_type;

const vic::color::value_type red   = vic::color::argb(255U, 0U, 0U);
const vic::color::value_type blue  = vic::color::argb(0U, 0U, 255U);
const vic::color::value_type green = vic::color::argb(0U, 255U, 0U);


// a red screen with a blue 16 x 20 box at 8 / 4, LVGL's theme styles removed
lv_obj_t* screen_with_box(lv_display_t* disp)
{
  lv_obj_t* scr = lv_display_get_screen_active(disp);
  lv_obj_remove_style_all(scr);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(scr, lv_color_hex(0xFF0000U), 0);

  lv_obj_t* box = lv_obj_create(scr);
  lv_obj_remove_style_all(box);
  lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(box, lv_color_hex(0x0000FFU), 0);
  lv_obj_set_pos(box, 8, 4);
  lv_obj_set_size(box, 16, 20);
  return box;
}

} // namespace


TEST_CASE(gui_lvgl_display)
{
  lv_init();
  {
    head_type head;
    std::uint32_t buf[48U * 8U];
    vic::gui::lvgl gui(head, buf, sizeof(buf));

    CHECK_EQ(lv_display_get_horizontal_resolution(gui.display()), 48);
    CHECK_EQ(lv_display_get_vertical_resolution(gui.display()), 32);
    CHECK(lv_display_get_color_format(gui.display()) == LV_COLOR_FORMAT_XRGB8888);
    CHECK(lv_display_get_default() == gui.display());
  }
  // the dtor deletes the display
  CHECK(lv_display_get_default() == nullptr);
  lv_deinit();
}


TEST_CASE(gui_lvgl_full_refresh)
{
  lv_init();
  {
    head_type head;
    std::uint32_t buf[48U * 8U];   // 8 lines: a full refresh is 4 areas
    vic::gui::lvgl gui(head, buf, sizeof(buf));
    screen_with_box(gui.display());
    lv_refr_now(gui.display());

    CHECK_EQ(head.pixel({ 0, 0 }), red);
    CHECK_EQ(head.pixel({ 47, 31 }), red);
    CHECK_EQ(head.pixel({ 7, 4 }), red);
    CHECK_EQ(head.pixel({ 8, 4 }), blue);
    CHECK_EQ(head.pixel({ 23, 23 }), blue);
    CHECK_EQ(head.pixel({ 24, 23 }), red);
    CHECK_EQ(head.pixel({ 23, 24 }), red);

    // every pixel once, in 4 blits, one present
    CHECK_EQ(head.blit_count(), 4U);
    CHECK_EQ(head.blit_pixels(), 48U * 32U);
    CHECK_EQ(head.pixel_set_count(), 0U);
    CHECK_EQ(head.present_count(), 1U);
  }
  lv_deinit();
}


TEST_CASE(gui_lvgl_partial_area)
{
  lv_init();
  {
    head_type head;
    std::uint32_t buf[48U * 32U];
    vic::gui::lvgl gui(head, buf, sizeof(buf));
    lv_obj_t* box = screen_with_box(gui.display());
    lv_refr_now(gui.display());
    head.reset_counters();

    // only the box is rendered again: a 16 pixel wide area, its stride is not the screen width
    lv_obj_set_style_bg_color(box, lv_color_hex(0x00FF00U), 0);
    lv_refr_now(gui.display());

    CHECK_EQ(head.pixel({ 8, 4 }), green);
    CHECK_EQ(head.pixel({ 23, 23 }), green);
    CHECK_EQ(head.pixel({ 15, 12 }), green);
    CHECK_EQ(head.pixel({ 7, 4 }), red);
    CHECK_EQ(head.pixel({ 24, 23 }), red);
    CHECK_EQ(head.blit_count(), 1U);
    CHECK_EQ(head.blit_pixels(), 16U * 20U);
    CHECK_EQ(head.present_count(), 1U);
  }
  lv_deinit();
}


TEST_CASE(gui_lvgl_shader)
{
  lv_init();
  {
    // a shader at the adapter's context works on every LVGL pixel: the offset moves the screen
    head_type head;
    std::uint32_t buf[48U * 32U];
    vic::gui::lvgl gui(head, buf, sizeof(buf));
    vic::shader::offset offset({ 2, 1 });
    gui.context().shader_register(&offset);
    screen_with_box(gui.display());
    lv_refr_now(gui.display());

    CHECK_EQ(head.pixel({ 9, 4 }), red);
    CHECK_EQ(head.pixel({ 10, 5 }), blue);
    CHECK_EQ(head.pixel({ 25, 24 }), blue);
    CHECK_EQ(head.pixel({ 26, 24 }), red);
    CHECK_EQ(head.blit_count(), 0U);    // through the shader pipe, pixel by pixel
    CHECK_EQ(head.present_count(), 1U);
    gui.context().shader_remove(&offset);
  }
  lv_deinit();
}
