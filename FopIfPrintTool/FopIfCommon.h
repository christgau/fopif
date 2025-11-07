#pragma once

#include <string_view>
#include <stdint.h>

#include "stdafx.h"

constexpr std::wstring_view FOP_IF_NAMESPACE_URI = "http://xmlgraphics.apache.org/fop/intermediate";
constexpr std::wstring_view FOP_XLINK_NAMESPACE_URI = "http://www.w3.org/1999/xlink";

constexpr std::wstring_view FOP_IF_ELEMENT_DOCUMENT = "document";
constexpr std::wstring_view FOP_IF_ELEMENT_HEADER = "header";
constexpr std::wstring_view FOP_IF_ELEMENT_TRAILER = "trailer";
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_SEQUENCE = "page-sequence";
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE = "page";
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_HEADER = "page-header";
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_TRAILER = "page-trailer";
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_CONTENT = "content";

constexpr std::wstring_view FOP_IF_ELEMENT_VIEWPORT = "viewport";
constexpr std::wstring_view FOP_IF_ELEMENT_GROUP = "g";
constexpr std::wstring_view FOP_IF_ELEMENT_IMAGE = "image";
constexpr std::wstring_view FOP_IF_ELEMENT_CLIP_RECT = "clip-rect";
constexpr std::wstring_view FOP_IF_ELEMENT_RECT = "rect";
constexpr std::wstring_view FOP_IF_ELEMENT_LINE = "line";
constexpr std::wstring_view FOP_IF_ELEMENT_BORDER_RECT = "border-rect";
constexpr std::wstring_view FOP_IF_ELEMENT_FONT = "font";
constexpr std::wstring_view FOP_IF_ELEMENT_TEXT = "text";

constexpr std::wstring_view FOP_SIZE_ATTR_WIDTH = "width";
constexpr std::wstring_view FOP_SIZE_ATTR_HEIGHT = "height";

constexpr std::wstring_view FOP_POS_ATTR_X = "x";
constexpr std::wstring_view FOP_POS_ATTR_Y = "y";

constexpr std::wstring_view FOP_VIEWPORT_ATTR_TRANSFORM = "transform";

constexpr std::wstring_view FOP_FONT_ATTR_SIZE = "size";
constexpr std::wstring_view FOP_FONT_ATTR_WEIGHT = "weight";
constexpr std::wstring_view FOP_FONT_ATTR_STYLE = "style";
constexpr std::wstring_view FOP_FONT_ATTR_FAMILY = "family";
constexpr std::wstring_view FOP_FONT_ATTR_VARIANT = "variant";
constexpr std::wstring_view FOP_FONT_ATTR_COLOR = "color";

constexpr std::wstring_view FOP_FONT_STYLE_NORMAL = "normal";
constexpr std::wstring_view FOP_FONT_STYLE_ITALIC = "italic";
constexpr std::wstring_view FOP_FONT_STYLE_OBLIQUE = "oblique";
constexpr std::wstring_view FOP_FONT_STYLE_BACKSLANT = "backslant";

constexpr std::wstring_view FOP_HEX_COLOR_PREFIX = "#";

constexpr std::wstring_view FOP_TEXT_WORD_SPACING = "word-spacing";
constexpr std::wstring_view FOP_TEXT_LETTER_SPACING = "letter-spacing";

constexpr std::wstring_view FOP_LINE_X1 = "x1";
constexpr std::wstring_view FOP_LINE_Y1 = "y1";
constexpr std::wstring_view FOP_LINE_X2 = "x2";
constexpr std::wstring_view FOP_LINE_Y2 = "y2";
constexpr std::wstring_view FOP_LINE_STROKE_WIDTH = "stroke-width";
constexpr std::wstring_view FOP_LINE_COLOR = "color";
constexpr std::wstring_view FOP_LINE_STYLE = "style";

constexpr std::wstring_view FOP_BORDER_RECT_START = "left";
constexpr std::wstring_view FOP_BORDER_RECT_END = "right";
constexpr std::wstring_view FOP_BORDER_RECT_BEFORE = "top";
constexpr std::wstring_view FOP_BORDER_RECT_AFTER = "bottom";

constexpr std::wstring_view FOP_FILL_ATTR = "fill";
constexpr std::wstring_view FOP_CLIPRECT_ATTR = "clip-rect";

constexpr wchar_t CHAR_NBSPACE = 0x00A0;
constexpr wchar_t CHAR_SPACE = 0x0020;

constexpr double MILLIPOINT_TO_HUNDRED_MM = 72.0 * 2.54;
constexpr uint32_t MILLIPOINT_TO_HUNDERDTH_INCH = 72;

constexpr std::wstring_view XLINK_HREF = "href";

#define ROUND(x)    ((unsigned) ((x) + .5))