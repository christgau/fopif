#include "stdafx.h"

#include "FopIfBorderTools.h"
#include "FopIfCommon.h"
#include "WebColors.h"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <stdexcept>

constexpr std::wstring_view FOP_RULE_STYLE_SOLID = "solid";
constexpr std::wstring_view FOP_RULE_STYLE_DOTTED = "dotted";
constexpr std::wstring_view FOP_RULE_STYLE_DASHED = "dashed";
constexpr std::wstring_view FOP_RULE_STYLE_DOUBLE = "double";
constexpr std::wstring_view FOP_RULE_STYLE_GROOVE = "groove";
constexpr std::wstring_view FOP_RULE_STYLE_RIDGE = "ridge";

constexpr std::wstring_view FOP_COLLAPSE_INNER = "collapse-inner";
constexpr std::wstring_view FOP_COLLAPSE_OUTER = "collapse-outer";

namespace fopif {

	/* convert a atring to line style (case-insensitive) */
	lineStyle_t stringToLineStyle(const std::wstring styleStr)
	{
		if (styleStr == FOP_RULE_STYLE_SOLID) {
			return LT_SOLID;
		}
		else if (styleStr == FOP_RULE_STYLE_DOTTED) {
			return LT_DOTTED;
		}
		else if (styleStr == FOP_RULE_STYLE_DASHED) {
			return LT_DASHED;
		}
		else if (styleStr == FOP_RULE_STYLE_DOUBLE) {
			return LT_DOUBLE;
		}
		else if (styleStr == FOP_RULE_STYLE_GROOVE) {
			return LT_GROOVE;
		}
		else if (styleStr == FOP_RULE_STYLE_RIDGE) {
			return LT_RIDGE;
		}

		throw std::invalid_argument("invalid line style");
	}


	/** convert color spec like #24fe2a to a COLORREF value needed by WinAPI */
	COLORREF colorStringToColorRef(const std::wstring s)
	{
		std::wstring spec = s;
		std::transform(s.begin(), s.end(), s.begin(), std::tolower);

		if (s.starts_with(FOP_HEX_COLOR_PREFIX) && s.length() == 7) {
			BYTE r = std::stol(s.substr(1, 2), nullptr, 16);
			BYTE g = std::stol(s.substr(3, 2), nullptr, 16);
			BYTE b = std::stol(s.substr(5, 2), nullptr, 16);

			return RGB(r, g, b);
		}
		else {
			const auto color = web_colors.find(s);
			if (color != web_colors.end()) {
				return fopif::web_colors.find(s)->second;
			}
		}

		throw std::invalid_argument("invalid color");
	}


	/* convert a string into a border line specification */
	borderProps_t stringToBorderProps(const std::wstring styleStr)
	{
		borderProps_t retval;

		std::wstring s = styleStr;
		std::transform(s.begin(), s.end(), s.begin(), std::tolower);

		/* remove brackets and whitespace */
		s.erase(std::remove(s.begin(), s.end(), [](auto x) { return x == '(' || x == ')' || std::isspace(x); }), s.end());

		/* split string into tokens */
		int i = 0;
		for (const auto token : std::views::split(s, ","))
		{
			std::wstring_view v(token);
			std::wstring param{v};

			if (i == 0) {
				retval.style = stringToLineStyle(param);
			}
			else if (i == 1) {
				retval.color = colorStringToColorRef(param);
			}
			else if (i == 2) {
				retval.width = std::stol(param, nullptr, 10);
			}
			else if (i == 3) {
				if (param == FOP_COLLAPSE_OUTER) {
					retval.collapse = BC_OUTER;
				}
				else if (param == FOP_COLLAPSE_INNER) {
					retval.collapse = BC_INNER;
				}
			}

			i++;
		}

		return retval;
	}
};