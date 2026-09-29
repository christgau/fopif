#pragma once

#include <string>
#include <string_view>
#include <cstddef>
#include <stdint.h>

#include "stdafx.h"

namespace fopif {
	inline bool saxStringEquals(const wchar_t* value, int length, std::wstring_view expected) noexcept
	{
		return (value != nullptr) && (length >= 0) &&
			(std::wstring_view(value, static_cast<std::size_t>(length)) == expected);
	}

	typedef struct {
		// Name of the page, usually the "page number"
		std::wstring name;
		// Name of the page master for that page
		std::wstring page_master;
		size_t index;
		// Dimensions of the page (converted fro millipoint to 1/100 Millimeter
		uint32_t width;
		uint32_t height;
	} PageInfo;
}

constexpr std::wstring_view FOP_IF_NAMESPACE_URI = _T("http://xmlgraphics.apache.org/fop/intermediate");
constexpr std::wstring_view FOP_XLINK_NAMESPACE_URI = _T("http://www.w3.org/1999/xlink");

constexpr std::wstring_view FOP_IF_ELEMENT_DOCUMENT = _T("document");
constexpr std::wstring_view FOP_IF_ELEMENT_HEADER = _T("header");
constexpr std::wstring_view FOP_IF_ELEMENT_TRAILER = _T("trailer");
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_SEQUENCE = _T("page-sequence");
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE = _T("page");
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_HEADER = _T("page-header");
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_TRAILER = _T("page-trailer");
constexpr std::wstring_view FOP_IF_ELEMENT_PAGE_CONTENT = _T("content");

constexpr std::wstring_view FOP_IF_ELEMENT_VIEWPORT = _T("viewport");
constexpr std::wstring_view FOP_IF_ELEMENT_GROUP = _T("g");
constexpr std::wstring_view FOP_IF_ELEMENT_IMAGE = _T("image");
constexpr std::wstring_view FOP_IF_ELEMENT_CLIP_RECT = _T("clip-rect");
constexpr std::wstring_view FOP_IF_ELEMENT_RECT = _T("rect");
constexpr std::wstring_view FOP_IF_ELEMENT_LINE = _T("line");
constexpr std::wstring_view FOP_IF_ELEMENT_BORDER_RECT = _T("border-rect");
constexpr std::wstring_view FOP_IF_ELEMENT_FONT = _T("font");
constexpr std::wstring_view FOP_IF_ELEMENT_TEXT = _T("text");
constexpr std::wstring_view FOP_IF_ELEMENT_CONTENT = _T("content");

constexpr std::wstring_view FOP_SIZE_ATTR_HEIGHT = _T("height");
constexpr std::wstring_view FOP_SIZE_ATTR_WIDTH = _T("width");

constexpr std::wstring_view FOP_POS_ATTR_X = _T("x");
constexpr std::wstring_view FOP_POS_ATTR_Y = _T("y");

constexpr std::wstring_view FOP_VIEWPORT_ATTR_TRANSFORM = _T("transform");

constexpr std::wstring_view FOP_FONT_ATTR_SIZE = _T("size");
constexpr std::wstring_view FOP_FONT_ATTR_WEIGHT = _T("weight");
constexpr std::wstring_view FOP_FONT_ATTR_STYLE = _T("style");
constexpr std::wstring_view FOP_FONT_ATTR_FAMILY = _T("family");
constexpr std::wstring_view FOP_FONT_ATTR_VARIANT = _T("variant");
constexpr std::wstring_view FOP_FONT_ATTR_COLOR = _T("color");

constexpr std::wstring_view FOP_FONT_STYLE_NORMAL = _T("normal");
constexpr std::wstring_view FOP_FONT_STYLE_ITALIC = _T("italic");
constexpr std::wstring_view FOP_FONT_STYLE_OBLIQUE = _T("oblique");
constexpr std::wstring_view FOP_FONT_STYLE_BACKSLANT = _T("backslant");

constexpr std::wstring_view FOP_HEX_COLOR_PREFIX = _T("#");

constexpr std::wstring_view FOP_TEXT_WORD_SPACING = _T("word-spacing");
constexpr std::wstring_view FOP_TEXT_LETTER_SPACING = _T("letter-spacing");

constexpr std::wstring_view FOP_LINE_X1 = _T("x1");
constexpr std::wstring_view FOP_LINE_Y1 = _T("y1");
constexpr std::wstring_view FOP_LINE_X2 = _T("x2");
constexpr std::wstring_view FOP_LINE_Y2 = _T("y2");
constexpr std::wstring_view FOP_LINE_STROKE_WIDTH = _T("stroke-width");
constexpr std::wstring_view FOP_LINE_COLOR = _T("color");
constexpr std::wstring_view FOP_LINE_STYLE = _T("style");

constexpr std::wstring_view FOP_BORDER_RECT_END = _T("right");
constexpr std::wstring_view FOP_BORDER_RECT_BEFORE = _T("top");
constexpr std::wstring_view FOP_BORDER_RECT_AFTER = _T("bottom");
constexpr std::wstring_view FOP_BORDER_RECT_START = _T("left");

constexpr std::wstring_view FOP_FILL_ATTR = _T("fill");
constexpr std::wstring_view FOP_CLIPRECT_ATTR = _T("clip-rect");

constexpr wchar_t CHAR_NBSPACE = 0x00A0;
constexpr wchar_t CHAR_SPACE = 0x0020;

constexpr int MILLIPOINT_TO_HUNDERDTH_INCH = 72;

constexpr std::wstring_view XLINK_HREF = _T("href");

#define ROUND(x)    ((unsigned) ((x) + .5))