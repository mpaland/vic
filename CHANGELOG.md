# Changelog

## [3.1.0](https://github.com/mpaland/vic/compare/v3.0.0...v3.1.0) (2027-01-01)


### Features

* **drv:** Added blit_palette(), pixels as numbers of colors, native in the MIPI DCS head, with test and docs ([3f2454b](https://github.com/mpaland/vic/commit/3f2454b65c3a77679f9a2cd821ac9ebeaca107d4))
* **drv:** Added set_offset(), the screen offset (hardware scrolling), to all heads which support it, with test and docs ([efe3fa8](https://github.com/mpaland/vic/commit/efe3fa820a345c5ae711c16201ac18c9bd7e073d))
* **head:** Added support for the GC9107 to the MIPI DCS head, with test and docs ([5027dab](https://github.com/mpaland/vic/commit/5027dab3f76bdc8e32b46008018ea45ff9fdf2bf))
* **head:** Added support for the NV3007 to the MIPI DCS head, with test and docs ([8ca8281](https://github.com/mpaland/vic/commit/8ca82818859bfb553d23eaa8fe03509ad37dae73))
* **head:** Added support for the SH1107 and the 90 / 270 degree orientations to the SSD1306 head, with test and docs ([a81fd5a](https://github.com/mpaland/vic/commit/a81fd5a7da9f20f9b7a07c1e516c1f319908fb7b))
* **head:** Added support for the SSD1683 and SSD1677 to the SSD1680 head, with test and docs ([e29b8d2](https://github.com/mpaland/vic/commit/e29b8d2adf36bc05eb68b8cb46f493fbbf9f2da6))
* **head:** Added the AMOLED head, CO5300 / SH8601 / RM67162 / RM690B0 with QSPI, with test and docs ([141bdfe](https://github.com/mpaland/vic/commit/141bdfec945770431f1da9b520de180d4431e945))
* **head:** Added the burnin_guard head, burn-in protection for OLEDs with pixel shift, dimming in stages and wear map, with test, demo and docs ([a574442](https://github.com/mpaland/vic/commit/a574442942c2e910170d77c4b64785cd80a53cc2))
* **head:** Added the close button to the Windows heads, it (or Alt+F4) ends the program, with docs ([d19c8e3](https://github.com/mpaland/vic/commit/d19c8e3c2c79aea93131e4fdbfb2de7a88acc030))
* **head:** Added the SSD1327 head, 128 x 128 OLED with 16 gray levels, with test and docs ([6239eca](https://github.com/mpaland/vic/commit/6239eca5ee3b136cbe5788164b77b6b523989607))
* **head:** Added the UC8151 head, UC8151 / UC8176 / UC8179 / UC8253 e-paper, with test and docs ([ee894aa](https://github.com/mpaland/vic/commit/ee894aa13f55f4e111a7c9472c0f45cd88884fb1))
* **vicpic:** Added smooth scaling up, an enlarged image is mixed from its four neighbour pixels through the existing smooth path, with test and docs ([753fe73](https://github.com/mpaland/vic/commit/753fe733f9c8e862fea7019b9bbde94ce13ef305))


### Bug Fixes

* **head:** A command ends the memory write of the MIPI DCS and SSD1351 heads, the next pixel was lost ([76ad9dd](https://github.com/mpaland/vic/commit/76ad9dd1adcbdc6ad2adb1c4a4d451b4e8c6b5fc))


### Documentation

* **font:** Corrected the flash sizes of the fonts, added the missing demos to the readme ([5fea290](https://github.com/mpaland/vic/commit/5fea29076fbc2c2b86f2e1cdaefbf2a3f2d48bcf))

## [3.0.0](https://github.com/mpaland/vic/compare/v2.7.0...v3.0.0) (2026-12-28)


### ⚠ BREAKING CHANGES

* **widget:** Merged the image button into the button, the icon and the active look are optional
* **widget:** Replaced the bitmap widget by the image widget with a shared decoder

### Features

* **cfg:** Added the optional vic_config.h with the settings of the application ([e7abcd6](https://github.com/mpaland/vic/commit/e7abcd6472f2a44cde9fa2f3cbb397b59205d5f3))
* **demo:** Added the marquee page to the widget demo and re-recorded the video ([e521954](https://github.com/mpaland/vic/commit/e521954c690a7ef42351a7e71babe13018e63738))
* **head:** Added the EPD_1IN69E head, 1.69" 400 x 400 six color e-paper ([e3d8187](https://github.com/mpaland/vic/commit/e3d8187e5f13b62e199532fd9275ecbb4f804bfb))
* **head:** The e-paper heads swap black and white, picture_mode() keeps the colors of a picture ([6583f5b](https://github.com/mpaland/vic/commit/6583f5ba7fe10c9874a499a20363dbc368ee7f1f))
* **layout:** Added the layout engine layout.h, place() and show() of the widgets, the canvas widget and the layout demo ([b3123ee](https://github.com/mpaland/vic/commit/b3123ee875160b45359573e47ee8008c9b9d9045))
* **lib:** Added the GIF decoder to vicpic, switched off by default ([2ee107c](https://github.com/mpaland/vic/commit/2ee107cf170952c63ddf1d66eb09c5c507c42e51))
* **lib:** Added the raw decoder, the any decoder and the smooth scaling down to vicpic ([228a6dd](https://github.com/mpaland/vic/commit/228a6dda7857774480719c39568d0eb164bbfa57))
* **lib:** Smooth scaling down of vicpic averages JPEG files and takes the exact area of a target pixel ([7f40be5](https://github.com/mpaland/vic/commit/7f40be5a247650dfd6bd08017728fc110a2a4d49))
* **widget:** Added the marquee widget, a text which runs through a cell, with test and docs ([a9c3cdb](https://github.com/mpaland/vic/commit/a9c3cdbe3b954f780f00ffb736e6dedc5ecd9dfd))
* **widget:** Added the signal strength widget ([e2e97a2](https://github.com/mpaland/vic/commit/e2e97a27b298c97c09c2772713dd22e4a62c7465))
* **widget:** Merged the image button into the button, the icon and the active look are optional ([b0da25b](https://github.com/mpaland/vic/commit/b0da25bc54083efa1c8df7e2f304fd00c482318c))
* **widget:** Replaced the bitmap widget by the image widget with a shared decoder ([ebd158c](https://github.com/mpaland/vic/commit/ebd158c910f92648c2d48d9cbb4316b17df7a61d))
* **widget:** The QR code widget draws in the picture mode, dark on light on an e-paper too ([8166162](https://github.com/mpaland/vic/commit/8166162a89408b12198405d44cc9de19582732f6))


### Bug Fixes

* **head:** Explicit casts for the conversion warnings of g++ with the sanitizers ([ffec941](https://github.com/mpaland/vic/commit/ffec9414b86d66aff1000fd828857341c07a5eed))


### Performance

* **head:** Faster solid fills of the heads, blit checks only the visible pixels for opacity ([303f5cf](https://github.com/mpaland/vic/commit/303f5cfa2e88698a160d057c0cf812208fb53fcb))


### Refactoring

* **widget:** Removed set_image(), set_xpm() and set_raw() of the image widget ([31d74fd](https://github.com/mpaland/vic/commit/31d74fdf29742e3358ecdb8e08fce5f59a46663a))


### Documentation

* **site:** Added a LED matrix on the screen as example of a custom head ([6f53597](https://github.com/mpaland/vic/commit/6f5359725c0b59d9157f653dcd9ca016a8364a30))
* **site:** Widget count, layout engine and image widget in the overview pages and the readme ([2428544](https://github.com/mpaland/vic/commit/242854448bc4efa5b68cb0f812440cd023c80245))

## [2.7.0](https://github.com/mpaland/vic/compare/v2.6.0...v2.7.0) (2026-12-20)


### Features

* **demo:** Added the image slide show demo and a JPEG photo to the widget demo ([2c45e95](https://github.com/mpaland/vic/commit/2c45e95538792e05e261fb058162e1d8ee3f1777))
* **head:** Added the RGB565 scan-out frame buffer head ([82ba140](https://github.com/mpaland/vic/commit/82ba140c43e3c7b888b9dfcbc0ed1645e4c1dd40))
* **lib:** Added vicpic, the streaming image decoders for JPEG, PNG, BMP, ICO and XPM ([2116615](https://github.com/mpaland/vic/commit/2116615ed28c5ccd8e7bb040fde7f9cbb3bd12af))
* **widget:** Added image files to the bitmap widget, decoded by vicpic and switched off by default ([285548b](https://github.com/mpaland/vic/commit/285548b57b72945b5d26ff87161b5dbb30062729))
* **widget:** Added the modal text input ([f29e0f4](https://github.com/mpaland/vic/commit/f29e0f41273019380e26c77fe96b2ea40356b254))


### Bug Fixes

* **head:** Fixed the member initializer order warning of the Windows head ([96ef5f7](https://github.com/mpaland/vic/commit/96ef5f7cfeaaf4017e1c74553230d9fbcc7acfb2))


### Documentation

* Added the image decoders to the readme, the site and the comparison ([5ff510d](https://github.com/mpaland/vic/commit/5ff510df7ed53124f72c06e240319477ddc553e7))
* **site:** Fixed the scalable font count and added the message box to the widget list ([1e0845b](https://github.com/mpaland/vic/commit/1e0845bd726a143bd6f7450fddb9370e84e22d38))

## [2.6.0](https://github.com/mpaland/vic/compare/v2.5.0...v2.6.0) (2026-12-14)


### Features

* **demo:** Added a chart page to the widget demo ([2196420](https://github.com/mpaland/vic/commit/2196420bf1975cf86184a9080c0f146ff712459f))
* **demo:** Added a date and time picker out of rollers as tenth page of the widget demo ([e3a30c3](https://github.com/mpaland/vic/commit/e3a30c3fdc5a36ef5ecd4c80c8cc5c81802f1131))
* **demo:** Added a focus demo, a 128 x 64 monochrome display operated by two buttons ([b5c8e9f](https://github.com/mpaland/vic/commit/b5c8e9fcaa531520bf2fb6a5f81043b2cab8fede))
* **demo:** Added a keyboard page with a text field and a QR code to the widget demo ([a04aed3](https://github.com/mpaland/vic/commit/a04aed389fa35af050d0ee86560243c24649b54e))
* **demo:** Added a QR code page to the widget demo ([559d115](https://github.com/mpaland/vic/commit/559d1152d61d386484115c5966b9451198d6ba4b))
* **demo:** Added knob input and menu demos ([f512559](https://github.com/mpaland/vic/commit/f512559b60ab05f6fdef3c73448712f16121cab1))
* **demo:** Added message boxes to the focus demo and page 12 to the widget demo ([14f4653](https://github.com/mpaland/vic/commit/14f4653afbf7fb5dcc4e156cfc3498031d5f9529))
* **demo:** Added the keyboard demo, PIN and name entry with on-screen keyboards ([01edc28](https://github.com/mpaland/vic/commit/01edc28a606c01331be2fa53108c3f22708b98f8))
* **font:** Added the monospaced Montserrat_fixed_14_aa4 font, fontgen --fixed option, with test and docs ([2b7ee23](https://github.com/mpaland/vic/commit/2b7ee23ea4c0ce5726b36a4645edb62cfc42f504))
* **font:** Sharpened the glyphs, solid umlaut dots and Latin-1 LCD fonts ([f3380f5](https://github.com/mpaland/vic/commit/f3380f526e4108ebb669713767f68a0b37f996cc))
* **gui:** Added the LVGL adapter ([3cd90d5](https://github.com/mpaland/vic/commit/3cd90d5505c138a6cb85d73f28aa63686032a01c))
* **head:** Added the SDL head ([e287428](https://github.com/mpaland/vic/commit/e287428eabacfc5fc2f10448c1d7373ae8b883d8))
* **site:** The vic column of the comparison table on a dark green ([6dfd0cd](https://github.com/mpaland/vic/commit/6dfd0cd84f79cf19e940b58aa84788d7915c5896))
* **util:** Added utf8_encode, the counterpart of utf8_decode, with test ([683f6f2](https://github.com/mpaland/vic/commit/683f6f2395d1fd2e8ba0ba8b8175103e52b865a9))
* **widget:** Added a focus for displays operated by buttons, base::focus() with event_next and event_prev, focus support in button, imagebutton, checkbox, toggle, slider and spinbox, with test ([8bc9e6d](https://github.com/mpaland/vic/commit/8bc9e6d48ea1c873ecf6dd45963e243220f8d2f3))
* **widget:** Added centered dots as edit field mask ([c6eae44](https://github.com/mpaland/vic/commit/c6eae440e150fe723beb59823b49ef908c829fde))
* **widget:** Added color_text_pressed and the key focus to the keyboard, for monochrome displays and button operation, with test ([c3ca7d1](https://github.com/mpaland/vic/commit/c3ca7d195ed9bad54bf14e3bee4159aea412d004))
* **widget:** Added half unit keys, shift of 1.5 units ([7868834](https://github.com/mpaland/vic/commit/7868834f2cb1b01dad013dd77970b483eed53609))
* **widget:** Added the chart widget, line, area, bar, point and xy series, with test ([504cbc4](https://github.com/mpaland/vic/commit/504cbc445bc644839be11ae81b065aebfe27c6d0))
* **widget:** Added the editor widget ([8e81cb2](https://github.com/mpaland/vic/commit/8e81cb2cbf3b707380dfd449ba34e7b322d937ee))
* **widget:** Added the keyboard widget, an on-screen keyboard with numeric, decimal, hex, QWERTY, QWERTZ and symbol layouts, with test ([6b65bb7](https://github.com/mpaland/vic/commit/6b65bb7b62281d5d79c0878391da33b20aadc396))
* **widget:** Added the list widget ([70f0987](https://github.com/mpaland/vic/commit/70f0987e58a602dc85a963baf40aa81abff072cb))
* **widget:** Added the menu widget ([8042507](https://github.com/mpaland/vic/commit/804250798e25ec148d6b333ae64ce3d566cdeaa8))
* **widget:** Added the message box widget ([a2453ed](https://github.com/mpaland/vic/commit/a2453ed06649df6f42d5c1101a82e9bf58618395))
* **widget:** Added the qrcode widget, QR code model 2 encoder with versions 1 to 40, all ECC levels and numeric, alphanumeric and byte mode, with test ([b62ee4a](https://github.com/mpaland/vic/commit/b62ee4ade0de0a6379551b52cb8c72d6cf3bae49))
* **widget:** Added the roller widget, a value wheel with options, numeric ranges and a source, wrap and fade, with test ([bbd9a9b](https://github.com/mpaland/vic/commit/bbd9a9b291c926c5aa5d9d50803f27e9756df76e))
* **widget:** Added the textinput widget, a single line edit field with cursor and mask, with test ([ba373ec](https://github.com/mpaland/vic/commit/ba373ecc3a2758410c7dce5c75cd7aa31f225343))
* **widget:** Moved the list marks to the right ([e86c8cc](https://github.com/mpaland/vic/commit/e86c8cc0451c6955b627b55e711bd097740e32d6))
* **widget:** The chart series width is the point radius, a line with points shows dots ([1a75d99](https://github.com/mpaland/vic/commit/1a75d994a01fc491aacf117595b0723f5dd0dc3a))
* **widget:** The message box returns its button rects ([9e37b55](https://github.com/mpaland/vic/commit/9e37b55008001aa84a9c52af6ad3843f6332e47a))


### Bug Fixes

* **demo:** The focus demo links on Linux, the X11 main has no knob ([a00a24d](https://github.com/mpaland/vic/commit/a00a24d35827223ceb1d23735f73d3fc44da4494))
* **site:** Wide tables scroll in their own box ([791f103](https://github.com/mpaland/vic/commit/791f103c0e1341f6f5843d605d0a57c281a8279e))


### Refactoring

* **widget:** Renamed textinput to editfield ([4d68111](https://github.com/mpaland/vic/commit/4d68111b3b3d9219ca513a04392189258702201f))


### Documentation

* Added emWin to the comparison table ([042ce6c](https://github.com/mpaland/vic/commit/042ce6cf898650d573eb6b6774b798e2a0676eb4))
* Added SVG rendering to the comparison table ([9f9ceea](https://github.com/mpaland/vic/commit/9f9ceeae20c890d6e5ac522f622f8e1311b8fb6d))
* Added the message box to the readme and the site ([6118382](https://github.com/mpaland/vic/commit/6118382b80d6671758d3ef3eb86b40db2d02e605))
* Added the SDL head to the readme and the site ([bd7e41a](https://github.com/mpaland/vic/commit/bd7e41abeb6ea199c77a57a323a9c9c20f95c7b4))
* Re-recorded the widget demo with the message box page ([58f592d](https://github.com/mpaland/vic/commit/58f592d92d42fa823f86453f1c1c48ea14956bf6))
* **site:** Linked the LVGL adapter page from the introduction ([698a88d](https://github.com/mpaland/vic/commit/698a88def5f1c553c640e3cd4704b80e36b76a0b))
* Updated the comparison to Adafruit GFX 2.0 and U8g2 2.37 ([7ecb190](https://github.com/mpaland/vic/commit/7ecb1906f60daeb2d02fdf7facf21f393c8ae780))
* **widget:** Added editor, list and menu docs ([75ec43d](https://github.com/mpaland/vic/commit/75ec43d919fbc07ebe6b5262c7b551d41767d2b9))
* **widget:** Added the chart page screenshot to the readme ([abf36c1](https://github.com/mpaland/vic/commit/abf36c10736874687315ac1547799d24959a3c7b))
* **widget:** Added the chart widget to the readme and the website ([49fff22](https://github.com/mpaland/vic/commit/49fff224c637b9167eb97ccc48502d4cd6685d58))
* **widget:** Added the focus and the monochrome keyboard to the readme and the website ([8ad04d0](https://github.com/mpaland/vic/commit/8ad04d083edcdac5b7373ebb24c3ee30957a8038))
* **widget:** Added the qrcode widget to the readme and the website ([bdf711c](https://github.com/mpaland/vic/commit/bdf711ced99ad38545cebf27993089329d467e78))
* **widget:** Added the roller page screenshot to the readme ([c387287](https://github.com/mpaland/vic/commit/c387287962aa6a526a0b3fdcc70fef78fbe09082))
* **widget:** Added the roller widget to the readme and the website ([13ad467](https://github.com/mpaland/vic/commit/13ad4671e240637751bcf3e83e09beed7b7c50d6))
* **widget:** Added the textinput and keyboard widgets to the readme and the website ([cb96fcf](https://github.com/mpaland/vic/commit/cb96fcf4083f8d76069dafac5b03e111b5377e78))
* **widget:** Every widget page shows a screenshot rendered from its example code ([c2693eb](https://github.com/mpaland/vic/commit/c2693eb9778870bd493cc9a09090279691f9553d))
* **widget:** Re-recorded the widget demo gif with all eleven pages ([d45c4ad](https://github.com/mpaland/vic/commit/d45c4ad949c61735c8847de736dd9d28a755d5d5))
* **widget:** Re-recorded the widget demo gif with the QR code and keyboard pages ([c6121fc](https://github.com/mpaland/vic/commit/c6121fc49117332ffc0516b30e9ec358c927e10c))
* **widget:** Updated the keyboard screenshot and the widget gif ([928f95a](https://github.com/mpaland/vic/commit/928f95ad22608c00783372cb32131d36e3f9100b))
* **widget:** Updated the widget count, demos and fonts in the readme and the website ([15f13e9](https://github.com/mpaland/vic/commit/15f13e9a30eff14d7a7e5f185ab3f624e90497b0))

## [2.5.0](https://github.com/mpaland/vic/compare/v2.4.0...v2.5.0) (2026-12-02)


### Features

* **demo:** Added a page with Bootstrap Icons rendered by the svg widget to the widget demo ([94604c3](https://github.com/mpaland/vic/commit/94604c35ab83e22ff2b839814253136d6f2a5b6d))
* **demo:** Added a weather station page with multicolor Twemoji icons to the widget demo ([48cdc63](https://github.com/mpaland/vic/commit/48cdc632f4e141e6c8532857ed49aa5341a9f06f))
* **mipi_dcs:** Added support for the ILI9342C/E controller ([ffa34f0](https://github.com/mpaland/vic/commit/ffa34f0997e3056f1149c5e9b4f33fe9af9f6c07))
* **widget:** Added the svg widget with the SVGIN renderer in its micro profile, with test ([5907132](https://github.com/mpaland/vic/commit/59071325536957a4b8753609c6916ac68ffc94a1))


### Bug Fixes

* **txr:** Use adaptive pixel intensity to enhance thin lines ([dfd930b](https://github.com/mpaland/vic/commit/dfd930b955489b0b86442258641043ebc16ec08f))


### Refactoring

* **widget:** Marked the paint function of the svg widget output inline ([a2d3351](https://github.com/mpaland/vic/commit/a2d3351b29e1ab0196b3fe67c5734b0f21510a0b))


### Documentation

* **widget:** Added the multicolor icons of the svg widget to the readme and the website ([bc24379](https://github.com/mpaland/vic/commit/bc2437962d0b29c122e752e09c76b8b5faa4039e))
* **widget:** Added the svg widget to the readme and the website ([267965f](https://github.com/mpaland/vic/commit/267965f8d8ba8f69cf0887bb4f0b53ec8e60a990))

## [2.4.0](https://github.com/mpaland/vic/compare/v2.3.0...v2.4.0) (2026-11-29)


### Features

* **demo:** Added the DSEG segment fonts to the vector font demo ([a03fc2f](https://github.com/mpaland/vic/commit/a03fc2ffea4438edc2830c38f379840311ef8302))
* **demo:** Added the Orbitron font to the vector font demo ([09b6fa1](https://github.com/mpaland/vic/commit/09b6fa15bcdb22b4abada520142cb60fabfad72e))
* **font:** Added the DSEG7 and DSEG14 segment fonts, vector and bitmap, with test and docs ([e22012c](https://github.com/mpaland/vic/commit/e22012cd29eb8603d2e7a1169fb75ca2c4fb835a))
* **font:** Added the Orbitron font, vector and bitmap, with test and docs ([6ba03a7](https://github.com/mpaland/vic/commit/6ba03a78115a421496f0192e14c1621391d158e3))
* **head:** Added blit_raw() for the framebuffer transfer of RGB565 blocks to the MIPI DCS head, with test and docs ([c332d06](https://github.com/mpaland/vic/commit/c332d06a177d83a67172cb061db498b237d76257))
* **head:** Added blit_raw() to the SSD1351 and SSD1331 heads for the RGB565 framebuffer transfer, with test and docs ([db34afd](https://github.com/mpaland/vic/commit/db34afd1367e1506a0ddc5a055a10af0501f4bb9))


### Bug Fixes

* **demo:** Added the missing braces around the gradient pixel vertices ([d350190](https://github.com/mpaland/vic/commit/d35019045bbf8aa7413d016fe8e4d575c8bf2eb3))

## [2.3.0](https://github.com/mpaland/vic/compare/v2.2.0...v2.3.0) (2026-11-23)


### Features

* **head:** Added a color filter mode to the IT8951 head for Kaleido panels, with test and docs ([d7b14ef](https://github.com/mpaland/vic/commit/d7b14ef34c42339f228f31ddbfb409bf596094e1))
* **head:** Added the IT8951 e-paper controller head ([d87cf8c](https://github.com/mpaland/vic/commit/d87cf8ce55b0f04e0e61ce105bca624287c1a259))
* **head:** Added the JD79667 four color e-paper head ([add6a26](https://github.com/mpaland/vic/commit/add6a26d56a438e6c020ae241c32d636fffbb0f5))
* **sprite:** Added canvas_sheet_xy, array restore buffer for sheet ([517f78a](https://github.com/mpaland/vic/commit/517f78ad8d4fe3ab7332fb8f542a622791a1ac53))
* **sprite:** Added hide() to switch a sprite off and restore its background ([4bda7e1](https://github.com/mpaland/vic/commit/4bda7e198046b2a06ef7df456d9e91cabf7fd4d4))
* **widget:** Added a segment mode to the arc for knob rings, with test, demo and docs ([ed76428](https://github.com/mpaland/vic/commit/ed76428d676df3db49c3bf387cf264a032b9ddac))
* **widget:** Added the battery widget ([ac5263f](https://github.com/mpaland/vic/commit/ac5263fa76d64a1507c901b219e162e0aa9cb303))
* **widget:** Added the vumeter widget ([ca6fb1e](https://github.com/mpaland/vic/commit/ca6fb1ed2c1f2fae569af03d3c54c71a3e793994))


### Bug Fixes

* **demo:** Removed the unused wave function ([1c8d2b3](https://github.com/mpaland/vic/commit/1c8d2b377404aacd79a15dd438853b8c2ac3820f))
* **HD44780:** Relaxed timing paramter ([bf6340e](https://github.com/mpaland/vic/commit/bf6340e117bdc77f7bb39b7c4be00753b775b779))
* **shader:** Fixed the uninitialized warning of the gradient distances ([08dd2b5](https://github.com/mpaland/vic/commit/08dd2b5d223a79e7c4206010494b14eda65072ce))
* **shader:** Limited the gradient weighting to the array size for the GCC uninitialized warning ([4664bb9](https://github.com/mpaland/vic/commit/4664bb9a45e7e29380d70d44c9f800369ad3faf4))


### Performance

* **demo:** Used canvas_sheet_xy in the sprite demo ([03fc7a1](https://github.com/mpaland/vic/commit/03fc7a17cc9ce3a2264b455e05d25cdc8c55484a))
* **head:** Added native horizontal and vertical lines to the JD79667 head ([22897b0](https://github.com/mpaland/vic/commit/22897b0cfb950d68645945e51dad4e5c5c7b8f6d))
* **head:** Added native horizontal and vertical lines to the SSD1306 head ([86d0eb8](https://github.com/mpaland/vic/commit/86d0eb8b043b3bed125fedb2503802f4debb1582))
* **head:** Added native horizontal and vertical lines to the SSD1322 head ([3c79fad](https://github.com/mpaland/vic/commit/3c79fad9baa223f4bd92e7e267d55b6f4ba9b9b5))
* **head:** Added native horizontal and vertical lines to the SSD1680 head ([cfbc39c](https://github.com/mpaland/vic/commit/cfbc39c42c04f648102ba845396a2d1532adcc43))
* **head:** Added native horizontal and vertical lines to the ST7565 head ([74bc3be](https://github.com/mpaland/vic/commit/74bc3be8da0c5f35e55932bf9e65cf35005d6018))
* **head:** Added native horizontal and vertical lines to the ST7920 head ([463b3f2](https://github.com/mpaland/vic/commit/463b3f27140a040c0a96565a2495fde51ef6f6b8))
* **head:** Added native vertical lines and boxes to the ILI9325 head ([640e5b2](https://github.com/mpaland/vic/commit/640e5b22a0d79edf35958b703828e2581c7f15f2))
* **head:** Forward lines, boxes and pixel blocks of the multihead to the native head functions ([7e6ce6d](https://github.com/mpaland/vic/commit/7e6ce6de90bc11d97e55a63f4e922ad07cc9c874))
* **widget:** The battery draws only the changed part of the level ([ead2656](https://github.com/mpaland/vic/commit/ead2656e1c0c9f22a1c05fdf264817af4f407740))


### Documentation

* **head:** Added the IT8951 programming summary, readme and site docs ([f60ce71](https://github.com/mpaland/vic/commit/f60ce71f71c5a37b81624ddabaf429e0d2a08a39))
* **head:** Added the JD79667 native line functions ([a5105e6](https://github.com/mpaland/vic/commit/a5105e6e91dc348534d29d5c0b4079b17a3c71d4))
* **head:** Added the JD79667 programming summary ([68a6622](https://github.com/mpaland/vic/commit/68a6622386768b25e72612850707d12a450bc9ce))
* **head:** Added the native draw functions of the multihead, ILI9325, SSD1322, ST7920 and ST7565 heads ([2825487](https://github.com/mpaland/vic/commit/28254874deae6098acd96d872190e15820209fcd))
* **head:** Added the SSD1306 native line functions ([dbbeda3](https://github.com/mpaland/vic/commit/dbbeda30de6ca8c3b9acba379936f208fca6bf3a))
* **head:** Added the SSD1680 native line functions ([e96bc36](https://github.com/mpaland/vic/commit/e96bc36505a6c87374bd017c2fb8f48bb8e5eabd))
* **readme:** Added a comparison table with LVGL, LovyanGFX, TFT_eSPI, Adafruit GFX and U8g2 to the readme and the site ([e87c241](https://github.com/mpaland/vic/commit/e87c241e4d68c64f55d7b0033ec8b07178d116c4))
* **readme:** Added canvas_sheet_xy ([b655644](https://github.com/mpaland/vic/commit/b6556441293cd3714cc4af07adf9a0e0c8651e96))
* **readme:** Added the docs badge ([1194264](https://github.com/mpaland/vic/commit/119426464d0e11db1910c0fa45eb085cd1ce068e))
* **readme:** Added the JD79667 head ([0ddbfa6](https://github.com/mpaland/vic/commit/0ddbfa65fc07628fb0f20f53b4b4e221c227ea39))
* **site:** Added canvas_sheet_xy and the sprite type comparison ([758301c](https://github.com/mpaland/vic/commit/758301c1238595419c94cc40f8e069a1d9717c3b))
* **site:** Added the GitHub Pages website ([124eed0](https://github.com/mpaland/vic/commit/124eed0878029c3635e6a34e690e191a7856929c))
* **site:** Added the JD79667 head ([30d5708](https://github.com/mpaland/vic/commit/30d5708264e5f4b811b6465e6144bc3b4ecc9ded))
* **site:** Added the JD79667 native line functions ([b502291](https://github.com/mpaland/vic/commit/b502291c096681b4ed975c8c7ae9efd7ea01e6b3))
* **site:** Added the SSD1306 native line functions ([3c03186](https://github.com/mpaland/vic/commit/3c03186ae4e4a3e7ce6861a58bfbbb9727c2646f))
* **site:** Added the SSD1680 native line functions ([862dbae](https://github.com/mpaland/vic/commit/862dbae95e26d0b44d51816220649124e8d89511))
* **site:** Moved the available heads to the top of the heads page ([dbbef6c](https://github.com/mpaland/vic/commit/dbbef6c5b3c634b4fabf2811002d7fadb2626480))
* **site:** Redesigned the landing page with an animated pipeline hero ([61a0397](https://github.com/mpaland/vic/commit/61a03977f46b0336bff0d3e96d66156232e1657f))
* **widget:** Added the vumeter and battery widgets to the demo, the readme and the site ([b7d9645](https://github.com/mpaland/vic/commit/b7d9645b6fe5c79e325d50a2c4942fc1c5cf7694))
* **widget:** Recorded the widget demo with the fourth page, battery delta drawing ([dc61840](https://github.com/mpaland/vic/commit/dc61840fae37382069955f4f440d4c2908f815db))

## [2.2.0](https://github.com/mpaland/vic/compare/v2.1.0...v2.2.0) (2026-11-10)


### Features

* **cmake:** Added install rules and the package config ([73b7cb7](https://github.com/mpaland/vic/commit/73b7cb777dec468be3f6a13c1125cd00681d6b42))
* **gpr:** Added the pen width for lines and outlines ([23be7aa](https://github.com/mpaland/vic/commit/23be7aa96d7fb52e62ae7388325c4a2597dcb6a6))
* **pio:** Added a PlatformIO manifest ([14cfbc7](https://github.com/mpaland/vic/commit/14cfbc7210b9fc41ee329a6a6cc28283195be93b))


### Bug Fixes

* **gpr:** Anti aliased rounded rectangle had four half covered pixels between arcs and lines ([7cc136c](https://github.com/mpaland/vic/commit/7cc136c8c845e91f6c3d56e1a701d18efb02573e))


### Documentation

* **readme:** Added the CodeQL badge, removed the issues badge ([331ac82](https://github.com/mpaland/vic/commit/331ac824abdc99fc2e8b729c08d619ca4c3dce24))
* **readme:** Corrected the angle direction of the gpr section ([a13dd94](https://github.com/mpaland/vic/commit/a13dd94bec3fb7fbfc2c14352782e4ef8f9da591))

## [2.1.0](https://github.com/mpaland/vic/compare/v2.0.0...v2.1.0) (2026-11-10)


### Features

* **head:** Added the X11 head for Linux ([2119fd9](https://github.com/mpaland/vic/commit/2119fd9e8af79e716d7e55700b793619f12e6650))


### Bug Fixes

* **gpr:** Fixed fill() on heads with reduced color depth, spans via line_horz() ([4d3b9c3](https://github.com/mpaland/vic/commit/4d3b9c34e713343149fa269542c9e978156036f9))
* **gpr:** Fixed fill() with color changing shaders like gradient ([2fd0b4b](https://github.com/mpaland/vic/commit/2fd0b4b1ca34f79ac55310bdcb9e08ed2ade58d7))
* **head:** Fixed the head discrepancies found in the datasheet review ([8acf585](https://github.com/mpaland/vic/commit/8acf585b82135b5d66813211c6619f76cf2f01d6))
* **txr:** Added missing cast ([921539c](https://github.com/mpaland/vic/commit/921539cdd7ca3fddc79532e3fe4d66210d645500))


### Performance

* **gpr:** Anti aliased circles and sectors only test the pixels of the ring ([f67a4ee](https://github.com/mpaland/vic/commit/f67a4ee9798c44eca8422fe2b8251445fe2a9823))
* **gpr:** Anti aliased convex shapes only test the ends of a row ([3dfeecd](https://github.com/mpaland/vic/commit/3dfeecd52193ac7c947fc51d51a02bfd86b9ee93))
* **gpr:** Solid triangle computes the span of a row instead of searching it ([4b54086](https://github.com/mpaland/vic/commit/4b54086f2e5a6713d22a456af8aab2cf928a767a))


### Refactoring

* **gpr:** Removed the ring predicate, it's a sector with equal radii ([6ff1856](https://github.com/mpaland/vic/commit/6ff18561b4f3ede9512881773e76905ad72278ca))


### Documentation

* **head:** Added datasheet summaries, removed the PDFs from git ([5360813](https://github.com/mpaland/vic/commit/53608132b426bf09ad0e6c09fdc9093233173494))
* **sprite:** Update sprite header documentation ([a0ff6d7](https://github.com/mpaland/vic/commit/a0ff6d7a5a4a94bc7c86e20c6143489e2d6481f0))

## [2.0.0](https://github.com/mpaland/vic/compare/v1.2.0...v2.0.0) (2026-11-06)


### ⚠ BREAKING CHANGES

* **font:** Added support for scaling vector fonts

### Features

* **font:** Added support for scaling vector fonts ([b9e9ca7](https://github.com/mpaland/vic/commit/b9e9ca7af0960c669bf162e2d1c59ab2ea766489))
* **font:** Added the Google Doto (LED) vector font ([f7681d3](https://github.com/mpaland/vic/commit/f7681d34aa89c927302dde7c40260636180bfe4f))

## [1.2.0](https://github.com/mpaland/vic/compare/v1.1.0...v1.2.0) (2026-10-29)


### Features

* **font:** Added Michroma font ([a23ee32](https://github.com/mpaland/vic/commit/a23ee32ac1e52c0cde07a1fd878491a3cb1ffa9d))


### Bug Fixes

* **framebuffer:** Added missing display_xxx() functions ([c4997bf](https://github.com/mpaland/vic/commit/c4997bfd6ea9e916a398d795ca16d54f41095e67))
* **test,demo:** Use the Michroma font ([8197b38](https://github.com/mpaland/vic/commit/8197b38b6e6766083d2c49e3eca935babbafccef))
