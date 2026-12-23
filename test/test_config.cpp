///////////////////////////////////////////////////////////////////////////////
// \brief Tests for the settings of an application: vic_cfg.h includes config/vic_config.h,
// VIC_INCLUDE_CONFIG_H is defined for this test program only
///////////////////////////////////////////////////////////////////////////////

// a vic header first, as in an application: the settings are found without an include of their own
#include "widget/image.h"
#include "widget/svg.h"
#include "head/memory.h"

#include "vic_test.h"
#include "helpers.h"

using namespace vic;


TEST_CASE(config_set)
{
  CHECK_EQ(VIC_GPR_FILL_STACK_SIZE, 128);

#if defined(SVG_PROFILE_ICON) && !defined(SVG_PROFILE_MICRO)
  CHECK(true);
#else
  CHECK_MSG(false, "SVG profile of vic_config.h not taken");
#endif

#ifdef VICPIC_SUPPORT_SMOOTH
  CHECK(true);
#else
  CHECK_MSG(false, "smooth scaling of vic_config.h not taken");
#endif
}


TEST_CASE(config_default)
{
  // not in vic_config.h: the defaults of vic_cfg.h
  CHECK_EQ(VIC_TXR_VECTOR_MAX_WIDTH, 128);

#if defined(VICPIC_SUPPORT_JPEG) || defined(VICPIC_SUPPORT_BMP) || defined(VICPIC_SUPPORT_GIF)
  CHECK_MSG(false, "decoder on which vic_config.h doesn't switch on");
#else
  CHECK(true);
#endif
}


TEST_CASE(config_png)
{
  // PNG file, 2 x 1 pixel: red and a half transparent red
  static const std::uint8_t PNG[] = {
    0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU, 0x00U, 0x00U, 0x00U, 0x0DU, 0x49U, 0x48U, 0x44U, 0x52U, 0x00U, 0x00U, 0x00U, 0x02U,
    0x00U, 0x00U, 0x00U, 0x01U, 0x08U, 0x06U, 0x00U, 0x00U, 0x00U, 0xF4U, 0x22U, 0x7FU, 0x8AU, 0x00U, 0x00U, 0x00U, 0x0FU, 0x49U, 0x44U, 0x41U,
    0x54U, 0x78U, 0xDAU, 0x63U, 0xF8U, 0xCFU, 0xC0U, 0xF0U, 0x1FU, 0x88U, 0x1BU, 0x00U, 0x11U, 0x78U, 0x03U, 0x7EU, 0xF5U, 0x70U, 0x95U, 0x30U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x49U, 0x45U, 0x4EU, 0x44U, 0xAEU, 0x42U, 0x60U, 0x82U
  };

  head::memory<8U, 4U> h;
  dc d(h);
  std::uint8_t  ram[4096];
  vicpic::any   decoder(ram, sizeof(ram));
  widget::image img(h, decoder);
  CHECK(img.render_image({ 0, 0, 2, 1 }, PNG, sizeof(PNG)) == vicpic::complete);
  CHECK_EQ(h.pixel({ 0, 0 }), color::red);

  // the decoder of BMP is not in the program
  static const std::uint8_t BMP[] = { 0x42U, 0x4DU, 0x46U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U };
  CHECK(img.render_image({ 0, 0, 2, 1 }, BMP, sizeof(BMP)) == vicpic::unsupported);
}
