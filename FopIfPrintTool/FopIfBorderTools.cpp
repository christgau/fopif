#include "stdafx.h"

#include "FopIfBorderTools.h"
#include "FopIfCommon.h"
#include "WebColors.h"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <stdexcept>
#include <cwctype>

constexpr std::wstring_view FOP_RULE_STYLE_SOLID = _T("solid");
constexpr std::wstring_view FOP_RULE_STYLE_DOTTED = _T("dotted");
constexpr std::wstring_view FOP_RULE_STYLE_DASHED = _T("dashed");
constexpr std::wstring_view FOP_RULE_STYLE_DOUBLE = _T("double");
constexpr std::wstring_view FOP_RULE_STYLE_GROOVE = _T("groove");
constexpr std::wstring_view FOP_RULE_STYLE_RIDGE = _T("ridge");

constexpr std::wstring_view FOP_COLLAPSE_INNER = _T("collapse-inner");
constexpr std::wstring_view FOP_COLLAPSE_OUTER = _T("collapse-outer");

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
		if (s.starts_with(FOP_HEX_COLOR_PREFIX) && s.length() == 7) {
			BYTE r = std::stol(s.substr(1, 2), nullptr, 16);
			BYTE g = std::stol(s.substr(3, 2), nullptr, 16);
			BYTE b = std::stol(s.substr(5, 2), nullptr, 16);

			return RGB(r, g, b);
		} else {
			std::wstring ls = s;
			std::transform(ls.begin(), ls.end(), ls.begin(),
				[](auto c) { return std::towlower(c); });

			const auto color = web_colors.find(ls);
			if (color != web_colors.end()) {
				return color->second;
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
		s.erase(std::remove_if(s.begin(), s.end(), [](auto x) {
			return x == _T('(') || x == _T(')') || std::iswspace(x); }), s.end());

		/* split string into tokens */
		int i = 0;
		for (const auto token : std::views::split(s, std::wstring_view(_T(","))))
		{
			std::wstring param(token.begin(), token.end());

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