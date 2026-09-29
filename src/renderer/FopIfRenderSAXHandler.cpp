#include "StdAfx.h"

#include "FopIfCommon.h"
#include "FopIfBorderTools.h"
#include "FopIfRenderSAXHandler.h"

#include <algorithm>
#include <string>
#include <stdexcept>
#include <filesystem>
#include <ranges>

constexpr double NO_WORD_SPACING = 0.0;
constexpr double NO_LETTER_SPACING = 0.0;

namespace fopif {

RenderSAXHandler::RenderSAXHandler(void):
	renderDC(0),
	refCount(1),
	textBuffer(_T("")),
	textProcessing(false),
	currentPage(0),
	currentFont(0),
	/* setting the default font (a helvetica imititate) */
	currentFontSpec{
		.lfHeight = 166,
		.lfWidth = 0,
		.lfEscapement = 0,
		.lfOrientation = 0,
		.lfWeight = FW_NORMAL,
		.lfItalic = FALSE,
		.lfUnderline = FALSE,
		.lfStrikeOut = 0,
		.lfCharSet = DEFAULT_CHARSET,
		.lfOutPrecision = OUT_DEFAULT_PRECIS,
		.lfClipPrecision = OUT_TT_ONLY_PRECIS, //CLIP_DEFAULT_PRECIS,
		.lfQuality = CLEARTYPE_QUALITY, //ANTIALIASED_QUALITY; //PROOF_QUALITY; //DEFAULT_QUALITY;,
		.lfPitchAndFamily = DEFAULT_PITCH, // | FF_SWISS,
		.lfFaceName = { _T("Helvetica") }
		},
	imgBasePath(_T("")),
	imageRenderer()
{

}

RenderSAXHandler::~RenderSAXHandler(void)
{
	releaseFont();
}

void RenderSAXHandler::releaseFont() noexcept
{
	if (currentFont != nullptr)
	{
		if (renderDC != nullptr) {
			const HGDIOBJ oldFont = SelectObject(renderDC, GetStockObject(SYSTEM_FONT));
			if (oldFont == nullptr || oldFont == HGDI_ERROR)
				return;
		}

		DeleteObject(currentFont);
		currentFont = nullptr;
	}
}

void RenderSAXHandler::addCharsToTextBuffer(std::wstring s)
{
	if (!textProcessing)
		return;

	textBuffer.append(s);
}

HRESULT STDMETHODCALLTYPE RenderSAXHandler::characters(const wchar_t __RPC_FAR* pwchChars, int cchChars)
{
	try {
		if (!textProcessing)
			return S_OK;

	    std::wstring chars(pwchChars, cchChars);
		addCharsToTextBuffer(chars);

		return S_OK;
	} catch (...) {
		return E_FAIL;
	}
}

void RenderSAXHandler::drawBorderRectLine(RECT r, fopif::borderProps_t props) noexcept
{
	const int width = (int) ((props.width * 1.0) / (MILLIPOINT_TO_HUNDERDTH_INCH * 1.0));

	/* set line position */
	if (props.part == fopif::BP_START) {
		r.left += width / 2;
		r.right = r.left;
		r.bottom--;
	} else if (props.part == fopif::BP_END) {
		r.right -= width / 2;
		r.left = r.right;
		r.bottom--;
	} else if (props.part == fopif::BP_BEFORE) {
		r.top -= width / 2;
		r.bottom = r.top;
	} else if (props.part == fopif::BP_AFTER) {
		r.bottom += width / 2;
		r.top = r.bottom;
	}

	drawLine(r, props.style, width, props.color);
}

void RenderSAXHandler::drawLine(RECT r, fopif::lineStyle_t style, const int width, const COLORREF color) noexcept
{
	LOGPEN penSpec = { .lopnStyle = PS_SOLID, .lopnWidth = { .x = width, .y = 0 }, .lopnColor = color };

	if (style == fopif::LT_SOLID)
		penSpec.lopnStyle = PS_SOLID;
	else if (style == fopif::LT_DOTTED)
		penSpec.lopnStyle = PS_DOT;
	else if (style == fopif::LT_DASHED)
		penSpec.lopnStyle = PS_DASH;
	else if (style == fopif::LT_DOUBLE) {
		penSpec.lopnStyle = PS_SOLID;
		penSpec.lopnWidth.x /= 3;
	}

	/* create pen and perform draw operations */
	const LOGBRUSH brush = { BS_SOLID, penSpec.lopnColor, 0 };
	const HPEN pen = ExtCreatePen(PS_GEOMETRIC | penSpec.lopnStyle | PS_ENDCAP_FLAT,
		penSpec.lopnWidth.x, &brush, 0, NULL);

	if (pen != NULL) {
		HGDIOBJ oldPen = SelectObject(renderDC, pen);

		if (style == fopif::LT_SOLID || style == fopif::LT_DOTTED || style == fopif::LT_DASHED) {
			MoveToEx(renderDC, r.left, r.top, NULL);
			LineTo(renderDC, r.right, r.bottom);
		} else if (style == fopif::LT_DOUBLE) {

			/* some vector arithmetics */
			const int dx = r.left - r.right;
			const int dy = r.top - r.bottom;
			if (dx + dy == 0) {
				SelectObject(renderDC, oldPen);
				DeleteObject(pen);
				return;
			}

			const double length = sqrt(dx*dx*1.0 + dy*dy*1.0);

			/* get offsets that are perpendicular to line orientation */
			const int offsetX = static_cast<int>(((dy * 1.0 / length) * penSpec.lopnWidth.x));
			const int offsetY = static_cast<int>(((dx * 1.0 / length) * penSpec.lopnWidth.x));

			/* draw the double line */
			MoveToEx(renderDC, r.left - offsetX, r.top - offsetY, NULL);
			LineTo(renderDC, r.right - offsetX, r.bottom - offsetY);

			MoveToEx(renderDC, r.left + offsetX, r.top + offsetY, NULL);
			LineTo(renderDC, r.right + offsetX, r.bottom + offsetY);

		} else {
			/* default draw operations if nothing else is handled */
			MoveToEx(renderDC, r.left, r.top, NULL);
			LineTo(renderDC, r.right, r.bottom);
		}

		SelectObject(renderDC, oldPen);
		DeleteObject(pen);
	}
}

HRESULT STDMETHODCALLTYPE RenderSAXHandler::endElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName)
{
	try {
		if (saxStringEquals(pwchNamespaceUri, cchNamespaceUri, FOP_IF_NAMESPACE_URI))
		{
			/* process these element ends only when processing a page */
			if (hasToRenderCurrentPage())
			{
				if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_TEXT))
					processTextEnd();
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_VIEWPORT))
					processViewportEnd();
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_GROUP))
					processViewportEnd();
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_CLIP_RECT))
					processClipRectEnd();
			}

			/* always process page ends */
			if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_PAGE))
				processPageEnd();
		}

		return S_OK;
	} catch (...) {
		return E_FAIL;
	}
}

void RenderSAXHandler::extractDualNumericParams(const std::wstring s, long& p1, long& p2, const bool secondIsOptional)
{
	const size_t start = s.find_first_of('(');
	const size_t end = s.find_last_of(')');
	const size_t delim = s.find_last_of(',');

	if (start == std::wstring::npos || end == std::wstring::npos)
		throw std::invalid_argument("String does not contain dual numeric parameters");

	if (delim == std::wstring::npos) {
		if (secondIsOptional == false) {
			throw std::invalid_argument("String does not contain second numeric parameter");
		}

		p1 = std::stol(s.substr(start + 1, end - start - 1));
		return;
	}

	p1 = std::stol(s.substr(start + 1, delim - start - 1));
	p2 = std::stol(s.substr(delim + 1, end - delim - 1));
}

POINT RenderSAXHandler::getFopPoint(ISAXAttributes *attrs)
{
	int size;

	if (FAILED(attrs->getLength(&size)))
		throw std::runtime_error("Could not get attribute length");

	POINT retval = { 0, 0 };
	for (int i = 0; i < size; i++)
	{
		int ncUri, ncLocalName, ignored;
		const wchar_t* uri, * localName, * qName, * value;

		if (FAILED(attrs->getName(i, &uri, &ncUri, &localName, &ncLocalName, &qName, &ignored)))
			throw std::runtime_error("Could not get attribute name");

		int nch_value;
		if (FAILED(attrs->getValue(i, &value, &nch_value)))
			throw std::runtime_error("Could not get attribute value");

		if (saxStringEquals(localName, ncLocalName, FOP_POS_ATTR_X))
			retval.x = std::stol(std::wstring(value, nch_value));
		else if (saxStringEquals(localName, ncLocalName, FOP_POS_ATTR_Y))
			/* NOTE: negation is intentionally here */
			retval.y = -std::stol(std::wstring(value, nch_value));
	}

	return retval;
}

POINT RenderSAXHandler::getFopPoint(ISAXAttributes *attrs, int scaleBy)
{
	POINT retval = getFopPoint(attrs);

	retval.x = static_cast<long>(retval.x * 1.0f / scaleBy);
	retval.y = static_cast<long>(retval.y * 1.0f / scaleBy);

	return retval;
}

RECT RenderSAXHandler::getFopIfRect(ISAXAttributes *attrs)
{
	int size;

	if (FAILED(attrs->getLength(&size)))
		throw std::runtime_error("Could not get attribute length");

	RECT retval = { 0, 0, 0, 0 };
	for (int i = 0; i < size; i++)
	{
		const wchar_t* uri, * localName, * qName, * value;
		int nch_name, nch_value, ignored;

		if (FAILED(attrs->getName(i, &uri, &ignored, &localName, &nch_name, &qName, &ignored)))
			throw std::runtime_error("Could not get attribute name");

		if (FAILED(attrs->getValue(i, &value, &nch_value)))
			throw std::runtime_error("Could not get attribute value");

		if (saxStringEquals(localName, nch_name, FOP_POS_ATTR_X))
			retval.left = std::stol(std::wstring(value, nch_value));
		else if (saxStringEquals(localName, nch_name, FOP_POS_ATTR_Y))
			retval.top = std::stol(std::wstring(value, nch_value));
		else if (saxStringEquals(localName, nch_name, FOP_SIZE_ATTR_WIDTH))
			retval.right = std::stol(std::wstring(value, nch_value));
		else if (saxStringEquals(localName, nch_name, FOP_SIZE_ATTR_HEIGHT))
			retval.bottom = std::stol(std::wstring(value, nch_value));
	}

	retval.right += retval.left;
	retval.bottom += retval.top;

	retval.top *= -1;
	retval.bottom *= -1;

	return retval;
}


RECT RenderSAXHandler::getFopIfRect(ISAXAttributes *attrs, int scaleBy)
{
	RECT retval = this->getFopIfRect(attrs);

	retval.bottom /= scaleBy;
	retval.left /= scaleBy;
	retval.top /= scaleBy;
	retval.right /= scaleBy;

	return retval;
}

bool RenderSAXHandler::hasToRenderCurrentPage() noexcept
{
	return (currentPage >= renderPageRange.first && currentPage <= renderPageRange.second);
}

HRESULT STDMETHODCALLTYPE RenderSAXHandler::ignorableWhitespace(const wchar_t __RPC_FAR* pwchChars, int cchChars)
{
	try {
		addCharsToTextBuffer(std::wstring(pwchChars, cchChars));
		return S_OK;
	} catch (...) {
		return E_FAIL;
	}
}

void RenderSAXHandler::processBorderRectStart(ISAXAttributes *attrs)
{
	const RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	fopif::borderProps_t props;
	const wchar_t* value;
	int ignored;

	/* think: optimize for simple cases (just draw lines or whole rectangle)
	 * but also take paths with changing pens into account */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_BORDER_RECT_START.data(), (int)FOP_BORDER_RECT_START.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_START;
		drawBorderRectLine(r, props);
	}

	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_BORDER_RECT_END.data(), (int)FOP_BORDER_RECT_END.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_END;
		drawBorderRectLine(r, props);
	}

	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_BORDER_RECT_AFTER.data(), (int)FOP_BORDER_RECT_AFTER.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_AFTER;
		drawBorderRectLine(r, props);
	}

	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_BORDER_RECT_BEFORE.data(), (int)FOP_BORDER_RECT_BEFORE.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_BEFORE;
		drawBorderRectLine(r, props);
	}
}

void RenderSAXHandler::processClipRectStart(ISAXAttributes *attrs)
{
	setCliprect(getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH), nullptr);
}

void RenderSAXHandler::processClipRectEnd()
{
	if (viewChanges.empty())
		throw std::runtime_error("Unexpected clip-rect end element.");

	const viewChange change = viewChanges.top();
	viewChanges.pop();

	restoreCliprect(change.cliprect);
}

void RenderSAXHandler::processContentStart() noexcept
{
	textBuffer.clear();
}

void RenderSAXHandler::processFontStart(ISAXAttributes *attrs)
{
	LOGFONT newFontSpec = currentFontSpec;
	const wchar_t* value;
	int nch;

	/* set font size */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_FONT_ATTR_SIZE.data(), (int) FOP_FONT_ATTR_SIZE.size(),
		&value, &nch))) {
		newFontSpec.lfHeight = -std::stol(std::wstring(value, nch)) / MILLIPOINT_TO_HUNDERDTH_INCH;
	}

	/* set font family (face name) */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_FONT_ATTR_FAMILY.data(), (int) FOP_FONT_ATTR_FAMILY.size(),
		&value, &nch))) {
		wcsncpy_s(newFontSpec.lfFaceName, std::min<rsize_t>(32, nch), fontMapper.getFontfaceAlias(value).c_str(), _TRUNCATE);
	}

	/* set style (oblique, italic, backslant (not supported)) */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_FONT_ATTR_STYLE.data(), (int) FOP_FONT_ATTR_STYLE.size(),
		&value, &nch))) {

		if (saxStringEquals(value, nch, FOP_FONT_STYLE_NORMAL)) {
			newFontSpec.lfWeight = FW_NORMAL;
			newFontSpec.lfItalic = FALSE;
			newFontSpec.lfStrikeOut = FALSE;
		}

		if (saxStringEquals(value, nch, FOP_FONT_STYLE_ITALIC)) {
			newFontSpec.lfItalic = TRUE;
		}

		if (saxStringEquals(value, nch, FOP_FONT_STYLE_OBLIQUE)) {
			newFontSpec.lfWeight = FW_BOLD;
		}
	}

	/* set font weight */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_FONT_ATTR_WEIGHT.data(), (int) FOP_FONT_ATTR_WEIGHT.size(),
		&value, &nch))) {
		newFontSpec.lfWeight = std::stol(std::wstring(value, nch));
	}

	/* set color */
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_FONT_ATTR_COLOR.data(), (int) FOP_FONT_ATTR_COLOR.size(),
		&value, &nch))) {
		SetTextColor(renderDC, fopif::colorStringToColorRef(std::wstring(value, nch)));
	}

	/* change and update the font if changes where made */
	if (memcmp(&currentFontSpec, &newFontSpec, sizeof(LOGFONT))) {
		currentFontSpec = newFontSpec;
		updateFont();
	}
}


void RenderSAXHandler::processImageStart(ISAXAttributes *attrs)
{
	const wchar_t* value;
	int nch;

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_XLINK_NAMESPACE_URI.data(), (int)FOP_XLINK_NAMESPACE_URI.size(),
		XLINK_HREF.data(), (int)XLINK_HREF.size(), &value, &nch)))
	{
		// This is Windows-specific since file path on Windows a path
		// starting with "/" does not represent an absolute path
		// (at least from ::path perspective).
		const size_t offset = nch >= 8 && std::wstring_view(value, 8) == _T("file:///") ? 8 : 0;
		std::filesystem::path filename(std::wstring(value + offset, nch - offset));
		if (filename.is_relative()) {
			filename = this->imgBasePath / filename;
			filename = std::filesystem::canonical(filename);
		}

		filename.make_preferred();
		const RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
		imageRenderer.drawImage(filename, renderDC,	getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH));
	}
}

void RenderSAXHandler::processImageEnd() noexcept
{

}

void RenderSAXHandler::processLineStart(ISAXAttributes *attrs)
{
	RECT r;

	r.left = getIntAttributeValue(attrs, FOP_LINE_X1.data());
	r.top = -getIntAttributeValue(attrs, FOP_LINE_Y1.data());
	r.right = getIntAttributeValue(attrs, FOP_LINE_X2.data());
	r.bottom = -getIntAttributeValue(attrs, FOP_LINE_Y2.data());

	int lineWidth = getIntAttributeValue(attrs, FOP_LINE_STROKE_WIDTH.data());
	const COLORREF color = fopif::colorStringToColorRef(getStringAttributeValue(attrs, FOP_LINE_COLOR.data()));

	/* convert extends to device units */
	r.left = static_cast<long>(r.left * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.top = static_cast<long>(r.top * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.right = static_cast<long>(r.right * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.bottom = static_cast<long>(r.bottom * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	lineWidth = static_cast<long>(lineWidth * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);

	/* set correct style */
	const fopif::lineStyle_t style = fopif::stringToLineStyle(getStringAttributeValue(attrs, FOP_LINE_STYLE.data()));

	drawLine(r, style, lineWidth, color);
}


void RenderSAXHandler::processRectStart(ISAXAttributes* attrs)
{
	const RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	const COLORREF color = fopif::colorStringToColorRef(getStringAttributeValue(attrs, FOP_FILL_ATTR.data()));
	HBRUSH brush = CreateSolidBrush(color);
	if (!brush)
		throw std::runtime_error("Could not create brush for rectangle fill");

	FillRect(renderDC, &r, brush);
	DeleteObject(brush);
}


void RenderSAXHandler::processPageEnd()
{
	currentPage++;
	if (!hasToRenderCurrentPage())
		return;

	/* when printing all pages to printer DC, start a new page */
	if (isPrinting())
	{
		EndPage(renderDC);
		if (savedDC != 0)
			RestoreDC(renderDC, savedDC);
	}
}


void RenderSAXHandler::processPageStart(ISAXAttributes *attrs)
{
	if (!hasToRenderCurrentPage())
		return;

	/* when printing to printer DC, start a new page and move origin to bottom left  (see below)*/
	if (isPrinting()) {
		savedDC = SaveDC(renderDC);
		StartPage(renderDC);
	}

	currentPageSize.x = getIntAttributeValue(attrs, FOP_SIZE_ATTR_WIDTH.data());
	currentPageSize.y = getIntAttributeValue(attrs, FOP_SIZE_ATTR_HEIGHT.data());

	/* perform initial operations on the page */
	if (!SetMapMode(renderDC, MM_HIENGLISH))
		throw std::runtime_error("Could not set map mode to MM_HIENGLISH");
	if (SetTextAlign(renderDC, TA_BASELINE) == GDI_ERROR)
		throw std::runtime_error("Could not set text align to TA_BASELINE");

	SetBkMode(renderDC, TRANSPARENT);
	SetTextColor(renderDC, RGB(0, 0, 0));
	updateFont();

	if (isPrinting()) {
		// Move origin (in device units) down to lower left of page
		const int pxSizeY = GetDeviceCaps(renderDC, PHYSICALHEIGHT);
		if (!SetViewportOrgEx(renderDC, 0, pxSizeY, NULL)) {
			throw std::runtime_error("Could not set viewport origin for new page!");
		}
	}
}


void RenderSAXHandler::processTextEnd()
{
	if (textProcessing)
	{
		/* use fast textout if possible */
		if (textWordSpacing == NO_WORD_SPACING && textLetterSpacing == NO_LETTER_SPACING)
		{
			TextOut(renderDC, textPos.x, textPos.y, textBuffer.data(), static_cast<int>(textBuffer.length()));
		}
		else {

			double x = textPos.x * 1.0;
			SIZE textSize;

			/* "non-trivial" output method. code insprired by IFRenderer.java */
			for (const wchar_t &letter: this->textBuffer)
			{
				std::wstring s(1, letter);
				TextOut(renderDC, ROUND(x), textPos.y, s.data(), 1);
				GetTextExtentPoint32(renderDC, s.data(), 1, &textSize);

				/* trivial letter spacing */
				x += textSize.cx + textLetterSpacing;

				/* word spacing */
				if (letter == CHAR_SPACE || letter == CHAR_NBSPACE)
					x += textWordSpacing;

				/* TODO: add support for dx-Array */
			}
		}

		textProcessing = false;
		textBuffer.clear();
	}
}


void RenderSAXHandler::processTextStart(ISAXAttributes *attrs)
{
	this->textProcessing = true;
	textPos = getFopPoint(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);

	const wchar_t* value;
	int nch;

	textWordSpacing = NO_WORD_SPACING;
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_TEXT_WORD_SPACING.data(), (int)FOP_TEXT_WORD_SPACING.size(),
		&value, &nch))) {
		textWordSpacing = std::stol(std::wstring(value, nch)) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	}

	textLetterSpacing = NO_WORD_SPACING;
	if (SUCCEEDED(attrs->getValueFromName(
		nullptr, 0,
		FOP_TEXT_LETTER_SPACING.data(), (int)FOP_TEXT_LETTER_SPACING.size(),
		&value, &nch))) {
		textLetterSpacing = std::stol(std::wstring(value, nch)) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	}
}

void RenderSAXHandler::processViewportStart(ISAXAttributes *attrs)
{
	std::wstring attr = getStringAttributeValue(attrs, FOP_VIEWPORT_ATTR_TRANSFORM.data(), true);
	viewChange_t change{ .setOrigin = false, .origin{0, 0}, .setClipRect = false, .cliprect{0, 0, 0, 0}};

	if (!attr.empty()) {
		for (const auto token_subrange : std::views::split(attr, " ")) {
			/* keep the current view port origin in any case */
			const std::wstring token(token_subrange.begin(), token_subrange.end());

			if (token.starts_with(_T("translate"))) {
				POINT pt;
				GetViewportOrgEx(renderDC, &pt);
				change.origin = pt;

				long x = 0, y = 0;
				extractDualNumericParams(token, x, y, true);
				pt.x = static_cast<long>(x * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
				pt.y = static_cast<long>(-y * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);

				if (viewChanges.empty()) {
					// Move origin into upper left corner of the page (plus the translation)
					// for viewports at the top level
					pt.y += currentPageSize.y / MILLIPOINT_TO_HUNDERDTH_INCH;
				}

				LPtoDP(renderDC, &pt, 1);

				SetViewportOrgEx(renderDC, pt.x, pt.y, NULL);
				change.setOrigin = true;
			}
		}
	}

	std::wstring clipRectAttr = getStringAttributeValue(attrs, FOP_CLIPRECT_ATTR.data(), true);
	if (!clipRectAttr.empty()) {
		auto coord_range = clipRectAttr | std::views::split(std::wstring_view(_T(" ")));

		change.setClipRect = std::ranges::distance(coord_range) == 4;
		if (change.setClipRect)	{
			RECT r;

			std::vector<std::wstring> coords;
			for (const auto i : coord_range) {
				coords.push_back(std::wstring(i.begin(), i.end()));
			}

			r.left = std::stol(coords.at(0));
			r.top = std::stol(coords.at(1));
			r.right = std::stol(coords.at(2));
			r.bottom = std::stol(coords.at(3));

			r.left = static_cast<long>(r.left * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.top = static_cast<long>(-r.top * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.right = static_cast<long>(r.right * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.bottom = static_cast<long>(-r.bottom * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);

			setCliprect(r, &change);
		}
	}

	viewChanges.push(change);
}


void RenderSAXHandler::processViewportEnd()
{
	if (viewChanges.empty())
		throw std::runtime_error("Unexpected viewport end element.");

	const viewChange_t change = viewChanges.top();

	/* restore the old viewport origin */
	if (change.setOrigin) {
		SetViewportOrgEx(renderDC, change.origin.x, change.origin.y, NULL);
	}

	if (change.setClipRect) {
		restoreCliprect(change.cliprect);
	}

	viewChanges.pop();
}

void RenderSAXHandler::restoreCliprect(const RECT rect)
{
	if (IsRectEmpty(&rect))
		SelectClipRgn(renderDC, NULL);
	else {
		HRGN rgn = CreateRectRgnIndirect(&rect);
		if (rgn != NULL)
		{
			SelectClipRgn(renderDC, rgn);
			DeleteObject(rgn);
		} else
			SelectClipRgn(renderDC, NULL);
	}
}

void RenderSAXHandler::setImageBasePath(std::filesystem::path basepath)
{
	imgBasePath = basepath.make_preferred();
}

void RenderSAXHandler::setCliprect(RECT rect, viewChange_t* viewPortChange)
{
	viewChange change{ .setOrigin = false, .origin{0, 0}, .setClipRect = false, .cliprect{0, 0, 0, 0} };

	/* save the old cliprect */
	change.setClipRect = true;
	GetClipBox(renderDC, &change.cliprect);

	/* convert logical coordinates of the rect  */
	POINT a;
	a.x = rect.left; a.y = rect.top; LPtoDP(renderDC, &a, 1); rect.left = a.x; rect.top = a.y;
	a.x = rect.right; a.y = rect.bottom; LPtoDP(renderDC, &a, 1); rect.right = a.x; rect.bottom = a.y;

	/* select the new clipping rect/region */
	HRGN rgn = CreateRectRgnIndirect(&rect);
	if (rgn != NULL)
	{
		//HBRUSH red = CreateSolidBrush(RGB(255, 0, 0));
		SelectClipRgn(renderDC, rgn);
		/*
		FillRect(renderDC, &r, red);
		FrameRect(renderDC, &r, red);

		FillRgn(renderDC, rgn, (HBRUSH) GetStockObject(BLACK_BRUSH));
		FrameRgn(renderDC, rgn, red, 2, 2);
		FillRect(renderDC, &rect, (HBRUSH) GetStockObject(GRAY_BRUSH));
		*/
		DeleteObject(rgn);
	} else
		OutputDebugString(_T("Could not set clip rgn"));

	// fuse with viewPort change if the latter is provided
	if (viewPortChange != nullptr) {
		viewPortChange->setClipRect = change.setClipRect;
		viewPortChange->cliprect = change.cliprect;
	} else {
		viewChanges.push(change);
	}
}


HRESULT STDMETHODCALLTYPE RenderSAXHandler::startElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
	ISAXAttributes __RPC_FAR* pAttributes)
{
	try {
		if (saxStringEquals(pwchNamespaceUri, cchNamespaceUri, FOP_IF_NAMESPACE_URI))
		{
			/* always process page starts and font setups */
			if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_PAGE))
				processPageStart(pAttributes);
			else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_FONT))
				processFontStart(pAttributes);

			/* process other nodes only when processing a current page (or all pages) */
			if (hasToRenderCurrentPage())
			{
				if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_CONTENT))
					processContentStart();
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_TEXT))
					processTextStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_LINE))
					processLineStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_RECT))
					processRectStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_VIEWPORT))
					processViewportStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_BORDER_RECT))
					processBorderRectStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_IMAGE))
					processImageStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_CLIP_RECT))
					processClipRectStart(pAttributes);
				else if (saxStringEquals(pwchLocalName, cchLocalName, FOP_IF_ELEMENT_GROUP))
					processViewportStart(pAttributes);
			}
		}

		return S_OK;
	} catch (...) {
		return E_FAIL;
	}
}

long RenderSAXHandler::getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName)
{
	const wchar_t* value;
	int nch;

	if (SUCCEEDED(attrs->getValueFromName(nullptr, 0, attrName.data(), (int) attrName.size(), &value, &nch))) {
		return std::stol(std::wstring(value, nch));
	}

	throw std::invalid_argument("Attribute not found: " + std::string(attrName.begin(), attrName.end()));
}

bool RenderSAXHandler::getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName, long& value)
{
	const wchar_t* strValue;
	int nch;

	if (SUCCEEDED(attrs->getValueFromName(nullptr, 0, attrName.data(), (int) attrName.size(), &strValue, &nch))) {
		value = std::stol(std::wstring(strValue, nch));
		return true;
	}
	return false;
}

std::wstring RenderSAXHandler::getStringAttributeValue(ISAXAttributes* attrs, const std::wstring attrName,
	bool allowMissing)
{
	const wchar_t* value;
	int nch;

	if (SUCCEEDED(attrs->getValueFromName(nullptr, 0, attrName.data(), (int) attrName.size(), &value, &nch))) {
		return std::wstring(value, nch);
	}

	if (!allowMissing) {
		throw std::invalid_argument("Attribute not found: " + std::string(attrName.begin(), attrName.end()));
	}

	return std::wstring();
}

void RenderSAXHandler::updateFont()
{
	HFONT newFont = CreateFontIndirect(&currentFontSpec);

	if (!newFont)
		throw std::runtime_error("Could not create font object");

	SelectObject(renderDC, newFont);
	if (currentFont) {
		DeleteObject(currentFont);
	}

	currentFont = newFont;
}

}