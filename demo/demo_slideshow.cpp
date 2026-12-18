///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2025-2026, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// This file is part of the vic library.
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// \brief Image slide show demo
// The bitmap widget shows JPEG and PNG files, which are decoded by vicpic
// (lib/vicpic.h). The files come in packets of 256 byte, like over a serial line
// or out of a file system, and every packet is drawn as far as it goes: there is
// no buffer for the file and none for the image. All decoders share one RAM
// buffer of 8 KB, the status bar shows how much of it an image takes.
// Every slide shows another scale mode:
// - aurora:     a JPEG in its original size
// - kingfisher: a JPEG of 640 x 360 pixel fitted into the image area, the decoder
//               renders it directly in half size
// - lighthouse: an upright JPEG, fitted and centered
// - cliff:      a wide JPEG fitted to the width, fitted to the height (the sides
//               are clipped) and stretched
// - bus:        a small JPEG, scaled up to the double size
// - chania:     an interlaced PNG with an alpha channel over a color gradient, it
//               comes pass by pass and its shadow is blended
// - index:      all files as thumbnails, the decoder renders the JPEGs directly
//               in 1/4 and 1/8 of their size
// The photos are free of copyright restrictions (CC0 or public domain), they are
// taken from Wikimedia Commons, see images/images.h
//
// Link this file together with windows/main.cpp (see demo/CMakeLists.txt)
//
///////////////////////////////////////////////////////////////////////////////

#include <cstdint>
#include <cstdio>

// the image decoders are switched off in vic_cfg.h by default, a project switches them on there
#include "vic_cfg.h"
#undef VICPIC_DISABLE_SUPPORT_JPEG
#undef VICPIC_DISABLE_SUPPORT_PNG

#include "dc.h"
#include "tc.h"
#include "widget/bitmap.h"
#include "widget/label.h"

// fonts
#include "font/LCD_6x8.h"
#include "font/Montserrat_12_aa2.h"

// image files
#include "images/images.h"


// the head is created in main.cpp
extern vic::drv& get_singlehead(void);

// output head
static vic::drv& head()
{
  return get_singlehead();
}


namespace {

// screen layout (the head is 320 x 200 pixel): the image area and the status bar below
const std::int16_t    SCREEN_W    = 320;
const std::int16_t    IMAGE_H     = 180;
const vic::rect_type  IMAGE_BOX   = { 0, 0, SCREEN_W, IMAGE_H };
const std::size_t     PACKET_SIZE = 256U;       // bytes of a packet
const std::uint32_t   HOLD_MS     = 2500U;      // time a slide is shown

// thumbnails of the index: 3 x 2 cells of 80 x 45 pixel
const std::int16_t    THUMB_W     = 80;
const std::int16_t    THUMB_H     = 45;

// colors
const vic::color::value_type COL_BAR   = vic::color::argb(0x10U, 0x10U, 0x18U);
const vic::color::value_type COL_NAME  = vic::color::white;
const vic::color::value_type COL_INFO  = vic::color::argb(0xA0U, 0xA0U, 0xB0U);

// fonts
vic::font::LCD_6x8           font_lcd;
vic::font::Montserrat_12_aa2 font_12;

// RAM buffer of the decoders, only one of them is active at a time
std::uint8_t decoder_ram[8U * 1024U];


// F I L E S

typedef enum tag_format_type {
  format_jpeg = 0,
  format_png
} format_type;

typedef struct tag_file_type {
  const char*         name;       // file name
  const std::uint8_t* data;       // file
  std::size_t         size;       // size of the file in byte
  format_type         format;     // format, selects the decoder
} file_type;

const file_type FILES[] = {
  { "aurora.jpg",     image_aurora,     sizeof(image_aurora),     format_jpeg },
  { "kingfisher.jpg", image_kingfisher, sizeof(image_kingfisher), format_jpeg },
  { "lighthouse.jpg", image_lighthouse, sizeof(image_lighthouse), format_jpeg },
  { "cliff.jpg",      image_cliff,      sizeof(image_cliff),      format_jpeg },
  { "bus.jpg",        image_bus,        sizeof(image_bus),        format_jpeg },
  { "chania.png",     image_chania,     sizeof(image_chania),     format_png  }
};
const std::size_t FILE_COUNT = sizeof(FILES) / sizeof(FILES[0]);


// S L I D E S

// background of a slide
typedef enum tag_background_type {
  background_keep = 0,      // the image covers the slide before
  background_black,
  background_gradient
} background_type;

typedef struct tag_slide_type {
  std::size_t         file;       // index of the file
  vicpic::scale_type  scale;      // scale mode
  const char*         text;       // scale mode as text
  bool                stream;     // true if the file comes in packets, false if it is rendered at once
  background_type     background; // background of the image area
} slide_type;

const slide_type SLIDES[] = {
  { 0U, vicpic::original,   "original size",                   true,  background_keep     },
  { 1U, vicpic::fit,        "fit, decoded in half size",       true,  background_keep     },
  { 2U, vicpic::fit,        "fit, decoded in half size",       true,  background_black    },
  { 3U, vicpic::fit_width,  "fit_width, decoded in half size", true,  background_black    },
  { 3U, vicpic::fit_height, "fit_height, the sides are clipped", false, background_keep },
  { 3U, vicpic::stretch,    "stretch",                         false, background_keep     },
  { 4U, vicpic::fit,        "fit, scaled up to double size",   true,  background_keep     },
  { 5U, vicpic::original,   "interlaced, alpha blended",       true,  background_gradient }
};
const std::size_t SLIDE_COUNT = sizeof(SLIDES) / sizeof(SLIDES[0]);


/**
 * The slide show: the image area with the bitmap widget and the status bar
 */
class slideshow
{
  vic::dc               dc_;        // drawing context of the backgrounds
  vic::tc               tc_;        // text context of the thumbnail names
  vic::widget::bitmap   image_;     // the image
  vic::widget::label    name_;      // file name
  vic::widget::label    info_;      // size of the image and of the file, RAM of the decoder
  vic::widget::label    mode_;      // scale mode
  vicpic::jpeg          jpeg_;      // the decoders, they render to the output of the image widget
  vicpic::png           png_;

public:
  slideshow()
    : dc_(head())
    , tc_(dc_)
    , image_(head())
    , name_(head(), label_cfg(4, 183, 110U, 14U, font_12, vic::widget::label::align_left, COL_NAME))
    , info_(head(), label_cfg(116, 182, 200U, 8U, font_lcd, vic::widget::label::align_right, COL_INFO))
    , mode_(head(), label_cfg(116, 190, 200U, 8U, font_lcd, vic::widget::label::align_right, COL_INFO))
    , jpeg_(image_.output(), decoder_ram, sizeof(decoder_ram))
    , png_(image_.output(), decoder_ram, sizeof(decoder_ram))
  {
    dc_.cls(COL_BAR);
    name_.init();
    info_.init();
    mode_.init();
    tc_.set_font(font_lcd);
    tc_.set_color(COL_INFO);
  }


  /**
   * Show a slide
   * \param slide The slide
   */
  void show(const slide_type& slide)
  {
    const file_type& file    = FILES[slide.file];
    vicpic::decoder& decoder = get_decoder(file);

    name_.set_text(file.name);
    info_.set_text("");
    mode_.set_text(slide.text);
    background(slide.background);

    if (slide.stream) {
      // the file comes in packets: the decoder draws every packet as far as it goes, the widget presents the image when it is complete
      image_.render_stream(IMAGE_BOX, decoder, slide.scale);
      for (std::size_t pos = 0U; (pos < file.size) && (decoder.result() == vicpic::need_data); ) {
        const std::size_t len = (file.size - pos < PACKET_SIZE) ? file.size - pos : PACKET_SIZE;
        (void)decoder.write(&file.data[pos], len);
        pos += len;
      }
    }
    else {
      // the file is complete in the memory
      (void)image_.render_image(IMAGE_BOX, decoder, file.data, file.size, slide.scale);
    }

    if (decoder.result() == vicpic::complete) {
      char text[48];
      std::snprintf(text, sizeof(text), "%u x %u, %u.%u KB, RAM %u.%u KB", static_cast<unsigned int>(decoder.info().width),
                    static_cast<unsigned int>(decoder.info().height), kb(file.size), kb_tenth(file.size),
                    kb(decoder.ram_needed()), kb_tenth(decoder.ram_needed()));
      info_.set_text(text);
    }
    else {
      info_.set_text((decoder.result() == vicpic::limit_ram) ? "RAM buffer too small" : "file not supported");
    }
    vic::io::delay(HOLD_MS);
  }


  /**
   * Show all files as thumbnails
   */
  void index()
  {
    std::size_t size = 0U;
    name_.set_text("index");
    info_.set_text("");
    mode_.set_text("JPEG decoded in 1/4 and 1/8 size");
    background(background_black);

    for (std::size_t i = 0U; i < FILE_COUNT; ++i) {
      const file_type&   file = FILES[i];
      const std::int16_t x    = static_cast<std::int16_t>(20 + static_cast<std::int16_t>(i % 3U) * (THUMB_W + 20));
      const std::int16_t y    = static_cast<std::int16_t>(22 + static_cast<std::int16_t>(i / 3U) * (THUMB_H + 36));
      (void)image_.render_image({ x, y, static_cast<std::int16_t>(x + THUMB_W), static_cast<std::int16_t>(y + THUMB_H) },
                                get_decoder(file), file.data, file.size);
      // file name without its extension, centered below the thumbnail
      char name[16];
      std::size_t len = 0U;
      for (; (file.name[len] != '.') && (file.name[len] != 0) && (len < sizeof(name) - 1U); ++len) {
        name[len] = file.name[len];
      }
      name[len] = 0;
      tc_.out({ static_cast<std::int16_t>(x + (THUMB_W - static_cast<std::int16_t>(len) * 6) / 2), static_cast<std::int16_t>(y + THUMB_H + 5) },
              reinterpret_cast<const std::uint8_t*>(name));
      size += file.size;
    }

    char text[48];
    std::snprintf(text, sizeof(text), "%u files, %u.%u KB", static_cast<unsigned int>(FILE_COUNT), kb(size), kb_tenth(size));
    info_.set_text(text);
    vic::io::delay(2U * HOLD_MS);
  }


private:

  // decoder of the format of a file
  vicpic::decoder& get_decoder(const file_type& file)
  {
    if (file.format == format_png) {
      return png_;
    }
    return jpeg_;
  }


  // draw the background of the image area
  void background(background_type type)
  {
    if (type == background_keep) {
      return;
    }
    dc_.present_lock();
    for (std::int16_t y = 0; y < IMAGE_H; ++y) {
      // black, or a gradient from blue to red
      const std::uint8_t pos = static_cast<std::uint8_t>(y * 255 / (IMAGE_H - 1));
      dc_.set_color((type == background_black) ? vic::color::black
                                               : vic::color::mix(vic::color::argb(0xC0U, 0x30U, 0x50U), vic::color::argb(0x20U, 0x30U, 0x90U), pos));
      dc_.box({ 0, y, SCREEN_W, static_cast<std::int16_t>(y + 1) });
    }
    dc_.present_lock(false);
  }


  // size in KB, rounded to a tenth: the integer part and the tenth
  static unsigned int kb(std::size_t size)
  {
    return static_cast<unsigned int>((size * 10U + 512U) / 1024U / 10U);
  }

  static unsigned int kb_tenth(std::size_t size)
  {
    return static_cast<unsigned int>((size * 10U + 512U) / 1024U % 10U);
  }


  // configuration of a label of the status bar
  static vic::widget::label::config_type label_cfg(std::int16_t x, std::int16_t y, std::uint16_t w, std::uint16_t h, const vic::font::font_type& font,
                                                   vic::widget::label::align_type align, vic::color::value_type color)
  {
    const vic::widget::label::config_type cfg = { { x, y }, w, h, &font, align, color, COL_BAR, vic::color::none };
    return cfg;
  }
};

} // namespace


/**
 * The demo
 */
void demo()
{
  head().init();

  static slideshow show;
  for (;;) {
    for (std::size_t i = 0U; i < SLIDE_COUNT; ++i) {
      show.show(SLIDES[i]);
    }
    show.index();
  }
}
