///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2026, PALANDesign Hannover, Germany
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
// \brief Image widget, renders the arrays of a program (raw pixels and XPM3 images) and image files
// All images are decoded by vicpic (lib/vicpic.h), the widget has no image buffer.
//
// Arrays are rendered by every image widget, their two decoders exist once for all widgets:
//
// vic::widget::image img(_head);
// img.render_xpm({ 10, 10 }, xpm_arrow);                                   // XPM3 image, an array of strings
// img.render_raw({ 30, 10 }, 16U, 16U, vic::color::format_RGB565, pixels); // raw pixels
//
// Image files (JPEG, PNG, BMP, GIF, ICO and XPM, as far as they are switched on in vic_cfg.h) are rendered by
// a decoder object which has the RAM buffer and detects the format. It is given to the widget and may be
// shared by all image widgets, it decodes one image at a time:
//
// static std::uint8_t ram[8192];
// vicpic::any decoder(ram, sizeof(ram));
// vic::widget::image photo(_head, decoder);
// photo.render_image({ 10, 10, 170, 130 }, file, sizeof(file));            // complete file, fitted into the box
//
// photo.render_stream({ 10, 10, 170, 130 }, vicpic::stretch);              // file which comes in packets,
// photo.write(packet, len);                                                // it is presented when it is done
//
// The render functions draw once at the position they get, the widget keeps nothing of the image.
// In a layout (layout.h) the box of the part is the box of render_image() or render_stream(). place() gives the
// widget its place without drawing, show(false) hides it: a hidden widget draws nothing:
//
// vic::layout::place(page, COVER, photo);                                  // hidden, if the part is not shown
// photo.render_image(page.rect(COVER), file, sizeof(file));                // fitted into the box of the part
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _VIC_WIDGET_IMAGE_H_
#define _VIC_WIDGET_IMAGE_H_

#include <string.h>   // strlen
#include "widget.h"
#include "../lib/vicpic.h"


// colors of an XPM array, their table takes 8 byte per color once for all image widgets
// An array with more colors is not rendered, the value is rounded up to a power of two
#ifndef VIC_WIDGET_IMAGE_XPM_COLORS
#define VIC_WIDGET_IMAGE_XPM_COLORS   16U
#endif


namespace vic {
namespace widget {


class image : public base
{
  // output of the decoders: the pixels are set by a drawing context, the image is presented when it is done
  // nothing is drawn while the widget is hidden, and nothing of an image which was begun at another place
  class output_type : public ::vicpic::output
  {
    dc*         dc_;
    const base* widget_;    // widget which is drawn
    bool        on_;        // false: the image was begun before the widget got its place, its rest is not drawn
    bool        picture_;   // the pixels are a picture, else an icon which is drawn like text

  public:
    output_type()
      : dc_(nullptr)
      , widget_(nullptr)
      , on_(true)
      , picture_(false)
    { }

    inline void set_target(dc& _dc, const base& widget, bool picture)
    {
      dc_      = &_dc;
      widget_  = &widget;
      picture_ = picture;
    }

    inline void enable(bool on)
    {
      on_ = on;
    }

    virtual void pixel(std::int16_t x, std::int16_t y, ::vicpic::color_type c) override
    {
      if (on_ && widget_->visible()) {
        // only around the pixel, other output may be drawn between the packets of a stream
        dc_->picture_mode(picture_);
        dc_->pixel_set({ x, y }, c);
        dc_->picture_mode(false);
      }
    }

    virtual void done(::vicpic::result_type) override
    {
      if (on_ && widget_->visible()) {
        dc_->present();
      }
    }
  };

  // decoders of the arrays of a program (raw pixels and XPM), they draw to the widget which renders
  typedef struct tag_array_decoder_type {
    output_type     output;
#ifdef VICPIC_SUPPORT_RAW
    ::vicpic::raw   raw;
#endif
#ifdef VICPIC_SUPPORT_XPM
    std::uint32_t   xpm_colors[2U * VIC_WIDGET_IMAGE_XPM_COLORS];
    ::vicpic::xpm   xpm;
#endif

    tag_array_decoder_type()
      : output()
#ifdef VICPIC_SUPPORT_RAW
      , raw(output)
#endif
#ifdef VICPIC_SUPPORT_XPM
      , xpm(output, xpm_colors, sizeof(xpm_colors))
#endif
    { }
  } array_decoder_type;

  dc              dc_;            // drawing context
  std::uint16_t   width_;         // width of the image, of the box of an image file, of the place
  std::uint16_t   height_;        // height of the image, of the box of an image file, of the place
  vertex_type     origin_;        // top-left corner
  output_type     file_output_;   // output of the decoder of the image files
  ::vicpic::any*  file_decoder_;  // decoder of the image files, nullptr for none


  /**
   * Get the decoders of the arrays, there is one instance for all image widgets
   * \param picture True for a picture, false for an icon (L1 and XPM) which is drawn like text
   * \return Decoders, their output draws to this widget
   */
  array_decoder_type& array_decoder(bool picture)
  {
    static array_decoder_type instance;
    instance.output.set_target(dc_, *this, picture);
    return instance;
  }


  /**
   * Set the rect of the image
   * \param origin Origin (left/top)
   * \param width Width
   * \param height Height
   * \return Rect as box of a decoder
   */
  ::vicpic::rect_type set_rect(vertex_type origin, std::uint16_t width, std::uint16_t height)
  {
    origin_ = origin;
    width_  = width;
    height_ = height;
    const ::vicpic::rect_type r = { origin.x, origin.y, static_cast<std::int16_t>(origin.x + width), static_cast<std::int16_t>(origin.y + height) };
    return r;
  }

#ifdef VICPIC_SUPPORT_XPM
  /**
   * Get the next value of the values of an XPM image
   * \param header Values, set behind the value
   * \return Value
   */
  static std::uint16_t xpm_number(const char*& header)
  {
    std::uint16_t v = 0U;
    for (; *header == ' '; ++header) { }
    for (; (*header >= '0') && (*header <= '9'); ++header) {
      v = static_cast<std::uint16_t>(v * 10U + static_cast<std::uint16_t>(*header - '0'));
    }
    return v;
  }
#endif

public:
  /**
   * ctor
   * \param head Reference to the head driver
   */
  image(drv& head)
    : base(head)
    , dc_(head)
    , width_(0U)
    , height_(0U)
    , origin_({ 0, 0 })
    , file_output_()
    , file_decoder_(nullptr)
  {
    file_output_.set_target(dc_, *this, true);
  }


  /**
   * ctor
   * \param head Reference to the head driver
   * \param decoder Decoder of the image files, it may be shared by all image widgets and decodes one image at a time
   */
  image(drv& head, ::vicpic::any& decoder)
    : base(head)
    , dc_(head)
    , width_(0U)
    , height_(0U)
    , origin_({ 0, 0 })
    , file_output_()
    , file_decoder_(&decoder)
  {
    file_output_.set_target(dc_, *this, true);
  }


  /**
   * Init - unused
   */
  virtual void init() final
  { }


  /**
   * Give the widget its place, e.g. the box of a layout part (layout.h). Nothing is drawn: the render functions draw,
   * render_image() and render_stream() take the same box.
   * An image file which is not complete (render_stream()) is ended: its rest is not drawn
   * \param rect The new place of the widget
   */
  void place(const rect_type& rect)
  {
    (void)set_rect({ rect.left, rect.top }, static_cast<std::uint16_t>(rect.right  > rect.left ? rect.right  - rect.left : 0),
                                           static_cast<std::uint16_t>(rect.bottom > rect.top  ? rect.bottom - rect.top  : 0));
    file_output_.enable(false);
  }


  /**
   * Set the foreground color for monochrome (L1) images
   * \param color Foreground color, default is gray
   */
  void set_color(color::value_type color)
  {
    dc_.set_color(color);
  }

#ifdef VICPIC_SUPPORT_RAW
  /**
   * Render an array of raw pixels
   * \param origin Origin (left/top) where the image is rendered
   * \param width Width of the image
   * \param height Height of the image
   * \param format Pixel format, L1 (XBM like, LSB first, rows are byte aligned), RGB332, RGB555, RGB565, RGB888 (B G R) and ARGB8888 (B G R A) are supported
   * \param data Pixels in the given format, the least significant byte first, so there are no alignment requirements
   */
  void render_raw(vertex_type origin, std::uint16_t width, std::uint16_t height, color::format_type format, const std::uint8_t* data)
  {
    const ::vicpic::rect_type box  = set_rect(origin, width, height);
    std::size_t               size = static_cast<std::size_t>(width) * height;
    ::vicpic::raw::pixel_type type;
    switch (format) {
      case color::format_L1       : type = ::vicpic::raw::L1;        size = static_cast<std::size_t>((width + 7U) / 8U) * height;  break;
      case color::format_RGB332   : type = ::vicpic::raw::RGB332;    break;
      case color::format_RGB555   : type = ::vicpic::raw::RGB555;    size *= 2U;  break;
      case color::format_RGB565   : type = ::vicpic::raw::RGB565;    size *= 2U;  break;
      case color::format_RGB888   : type = ::vicpic::raw::RGB888;    size *= 3U;  break;
      case color::format_ARGB8888 : type = ::vicpic::raw::ARGB8888;  size *= 4U;  break;
      default :
        // unsupported format
        return;
    }
    array_decoder_type& dec = array_decoder(format != color::format_L1);
    dec.raw.set(width, height, type, dc_.get_color());
    dec.raw.begin(box, ::vicpic::original);
    (void)dec.raw.write(data, size);
  }
#endif

#ifdef VICPIC_SUPPORT_XPM
  /**
   * Render an image in the XPM3 format
   * \param origin Origin (left/top) where the image is rendered
   * \param xpm3_image Image as array of strings, like { "4 2 2 1", "a c #FF0000", "  c None", "aa  ", " aa " }
   */
  void render_xpm(vertex_type origin, const char* xpm3_image[])
  {
    // the values are width, height, colors and chars per pixel, then every color and every row has a string
    const char*               header  = xpm3_image[0];
    const std::uint16_t       width   = xpm_number(header);
    const std::uint16_t       height  = xpm_number(header);
    const std::uint32_t       strings = 1U + xpm_number(header) + height;
    const ::vicpic::rect_type box     = set_rect(origin, width, height);
    array_decoder_type&       dec     = array_decoder(false);
    dec.xpm.begin(box, ::vicpic::original);
    // the decoder takes the text of an XPM file: the strings in quotes
    for (std::uint32_t i = 0U; (i < strings) && (dec.xpm.result() == ::vicpic::need_data); ++i) {
      static const std::uint8_t QUOTE = '"';
      (void)dec.xpm.write(&QUOTE, 1U);
      (void)dec.xpm.write(reinterpret_cast<const std::uint8_t*>(xpm3_image[i]), strlen(xpm3_image[i]));
      (void)dec.xpm.write(&QUOTE, 1U);
    }
  }
#endif

  /**
   * Render an image file of any format which is complete in the memory, the format is detected by its first bytes
   * \param box Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box
   * \param data Image file
   * \param len Length of the image file in bytes
   * \param scale Scale mode: vicpic::original, fit, fit_width, fit_height or stretch. The image is centered in the box
   * \return vicpic::complete if the image is rendered, else the reason why it is not: vicpic::need_data (the file is not
   *         complete), unsupported (also an unknown format and one which is switched off), corrupt or limit_ram (the RAM
   *         buffer of the decoder is too small, or the widget has no decoder)
   */
  ::vicpic::result_type render_image(const rect_type& box, const std::uint8_t* data, std::size_t len, ::vicpic::scale_type scale = ::vicpic::fit)
  {
    render_stream(box, scale);
    const ::vicpic::result_type result = write(data, len);
    if ((result == ::vicpic::need_data) && visible()) {
      // the file is not complete, it is presented as far as it is drawn
      dc_.present();
    }
    return result;
  }


  /**
   * Begin an image file of any format which comes as a stream of byte packets
   * The packets are written by write(), the image is presented when it is done.
   * A decoder which is shared decodes one image at a time: this ends the image which another widget has begun
   * \param box Box into which the image is rendered, right and bottom are outside. Nothing is drawn outside of the box
   * \param scale Scale mode: vicpic::original, fit, fit_width, fit_height or stretch. The image is centered in the box
   */
  void render_stream(const rect_type& box, ::vicpic::scale_type scale = ::vicpic::fit)
  {
    const ::vicpic::rect_type target = set_rect({ box.left, box.top }, static_cast<std::uint16_t>(box.right  > box.left ? box.right  - box.left : 0),
                                                                    static_cast<std::uint16_t>(box.bottom > box.top  ? box.bottom - box.top  : 0));
    file_output_.enable(true);
    if (file_decoder_) {
      file_decoder_->begin(file_output_, target, scale);
    }
  }


  /**
   * Write the next packet of the image file which is begun by render_stream()
   * \param data Packet
   * \param len Length of the packet in bytes, any length
   * \return vicpic::need_data if the image is not complete, vicpic::complete if it is rendered, else the reason why
   *         it is not, see render_image()
   */
  ::vicpic::result_type write(const std::uint8_t* data, std::size_t len)
  {
    return file_decoder_ ? file_decoder_->write(data, len) : ::vicpic::limit_ram;
  }


  /**
   * Get the decoder of the image files
   * \return Decoder with result(), info(), format() and ram_needed() of its image, nullptr if the widget has none
   */
  inline ::vicpic::any* decoder()
  {
    return file_decoder_;
  }


protected:

  /**
   * Check if the given point is inside the control
   * \param vertex Vertex to check
   * \return true if point is inside the control
   */
  virtual bool is_inside(vertex_type vertex) const final
  { return (vertex.x >= origin_.x && vertex.x < origin_.x + width_) &&
           (vertex.y >= origin_.y && vertex.y < origin_.y + height_);
  }
};


} // namespace widget
} // namespace vic

#endif  // _VIC_WIDGET_IMAGE_H_
