#pragma once

#define FOP_IF_NAMESPACE_URI "http://xmlgraphics.apache.org/fop/intermediate"
#define FOP_XLINK_NAMESPACE_URI "http://www.w3.org/1999/xlink"

#define FOP_IF_ELEMENT_DOCUMENT "document"
#define FOP_IF_ELEMENT_HEADER "header"
#define FOP_IF_ELEMENT_TRAILER "trailer"
#define FOP_IF_ELEMENT_PAGE_SEQUENCE "page-sequence"
#define FOP_IF_ELEMENT_PAGE "page"
#define FOP_IF_ELEMENT_PAGE_HEADER "page-header"
#define FOP_IF_ELEMENT_PAGE_TRAILER "page-trailer"
#define FOP_IF_ELEMENT_PAGE_CONTENT "content"

#define FOP_IF_ELEMENT_VIEWPORT "viewport"
#define FOP_IF_ELEMENT_GROUP "g"
#define FOP_IF_ELEMENT_IMAGE "image"
#define FOP_IF_ELEMENT_CLIP_RECT "clip-rect"
#define FOP_IF_ELEMENT_RECT "rect"
#define FOP_IF_ELEMENT_LINE "line"
#define FOP_IF_ELEMENT_BORDER_RECT "border-rect"
#define FOP_IF_ELEMENT_FONT "font"
#define FOP_IF_ELEMENT_TEXT "text"

#define FOP_SIZE_ATTR_WIDTH "width"
#define FOP_SIZE_ATTR_HEIGHT "height"

#define FOP_POS_ATTR_X "x"
#define FOP_POS_ATTR_Y "y"

#define FOP_VIEWPORT_ATTR_TRANSFORM "transform"

#define FOP_FONT_ATTR_SIZE "size"
#define FOP_FONT_ATTR_WEIGHT "weight"
#define FOP_FONT_ATTR_STYLE "style"
#define FOP_FONT_ATTR_FAMILY "family"
#define FOP_FONT_ATTR_VARIANT "variant"
#define FOP_FONT_ATTR_COLOR "color"

#define FOP_FONT_STYLE_NORMAL "normal"
#define FOP_FONT_STYLE_ITALIC "italic"
#define FOP_FONT_STYLE_OBLIQUE "oblique"
#define FOP_FONT_STYLE_BACKSLANT "backslant"

#define FOP_HEX_COLOR_PREFIX "#"

#define FOP_TEXT_WORD_SPACING "word-spacing"
#define FOP_TEXT_LETTER_SPACING "letter-spacing"

#define FOP_LINE_X1 "x1"
#define FOP_LINE_Y1 "y1"
#define FOP_LINE_X2 "x2"
#define FOP_LINE_Y2 "y2"
#define FOP_LINE_STROKE_WIDTH "stroke-width"
#define FOP_LINE_COLOR "color"
#define FOP_LINE_STYLE "style"

#define FOP_BORDER_RECT_START "left"
#define FOP_BORDER_RECT_END "right"
#define FOP_BORDER_RECT_BEFORE "top"
#define FOP_BORDER_RECT_AFTER "bottom"

#define FOP_FILL_ATTR "fill"
#define FOP_CLIPRECT_ATTR "clip-rect"


#define CHAR_NBSPACE 0x00A0
#define CHAR_SPACE 0x0020

#define MILLIPOINT_TO_HUNDRED_MM		72.0 * 2.54
#define MILLIPOINT_TO_HUNDERDTH_INCH	(72)

#define XLINK_HREF "href"

#define ROUND(x)    ((unsigned) ((x) + .5))
