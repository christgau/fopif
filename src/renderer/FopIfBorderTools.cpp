#include "stdafx.h"

#include "FopIfBorderTools.h"
#include "FopIfCommon.h"
#include "WebColors.h"

#include <algorithm>
#include <ranges>
#include <string_view>
#include <stdexcept>
#include <cwctype>

namespace fopif {

	constexpr std::wstring_view RULE_STYLE_SOLID = _T("solid");
	constexpr std::wstring_view RULE_STYLE_DOTTED = _T("dotted");
	constexpr std::wstring_view RULE_STYLE_DASHED = _T("dashed");
	constexpr std::wstring_view RULE_STYLE_DOUBLE = _T("double");
	constexpr std::wstring_view RULE_STYLE_GROOVE = _T("groove");
	constexpr std::wstring_view RULE_STYLE_RIDGE = _T("ridge");

	constexpr std::wstring_view COLLAPSE_INNER = _T("collapse-inner");
	constexpr std::wstring_view COLLAPSE_OUTER = _T("collapse-outer");

	/* convert a atring to line style (case-insensitive) */
	lineStyle_t stringToLineStyle(const std::wstring styleStr)
	{
		std::wstring normalizedStyle = styleStr;
		std::transform(normalizedStyle.begin(), normalizedStyle.end(), normalizedStyle.begin(),
			[](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });

		if (normalizedStyle == fopif::RULE_STYLE_SOLID) {
			return LT_SOLID;
		}
		else if (normalizedStyle == fopif::RULE_STYLE_DOTTED) {
			return LT_DOTTED;
		}
		else if (normalizedStyle == fopif::RULE_STYLE_DASHED) {
			return LT_DASHED;
		}
		else if (normalizedStyle == fopif::RULE_STYLE_DOUBLE) {
			return LT_DOUBLE;
		}
		else if (normalizedStyle == fopif::RULE_STYLE_GROOVE) {
			return LT_GROOVE;
		}
		else if (normalizedStyle == fopif::RULE_STYLE_RIDGE) {
			return LT_RIDGE;
		}

		throw std::invalid_argument("invalid line style");
	}


	/** convert color spec like #24fe2a to a COLORREF value needed by WinAPI */
	COLORREF colorStringToColorRef(const std::wstring s)
	{
		if (s.starts_with(FOP_HEX_COLOR_PREFIX) && s.length() == 7) {
			const BYTE r = static_cast<BYTE>(std::stol(s.substr(1, 2), nullptr, 16));
			const BYTE g = static_cast<BYTE>(std::stol(s.substr(3, 2), nullptr, 16));
			const BYTE b = static_cast<BYTE>(std::stol(s.substr(5, 2), nullptr, 16));

			return RGB(r, g, b);
		} else {
			std::wstring ls = s;
			std::transform(ls.begin(), ls.end(), ls.begin(),
				[](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });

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
		borderProps_t retval = {
			.style = fopif::LT_NONE,
			.color = 0,
			.width = 0,
			.part = fopif::BP_NONE,
			.collapse = fopif::BC_NONE
		};

		std::wstring s = styleStr;
		std::transform(s.begin(), s.end(), s.begin(),
			[](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });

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
				retval.width = std::stoi(param);
			}
			else if (i == 3) {
				if (param == fopif::COLLAPSE_OUTER) {
					retval.collapse = BC_OUTER;
				}
				else if (param == fopif::COLLAPSE_INNER) {
					retval.collapse = BC_INNER;
				}
			}

			i++;
		}

		return retval;
	}
};