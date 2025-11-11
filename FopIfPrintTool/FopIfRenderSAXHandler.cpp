#include "StdAfx.h"

#include "FopIfCommon.h"
#include "FopIfBorderTools.h"
#include "FopIfImageRenderer.h"
#include "FopIfRenderSAXHandler.h"

#include <string>
#include <stdexcept>
#include <filesystem>
#include <ranges>

constexpr double NO_WORD_SPACING = 0.0;
constexpr double NO_LETTER_SPACING = 0.0;


FopIfRenderSAXHandler::FopIfRenderSAXHandler(void):
	renderDC(0),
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
	imgBasePath(nullptr)
{

}

FopIfRenderSAXHandler::~FopIfRenderSAXHandler(void)
{
}

void FopIfRenderSAXHandler::addCharsToTextBuffer(std::wstring s)
{
	if (!textProcessing)
		return;

	textBuffer.append(s);
}

HRESULT STDMETHODCALLTYPE FopIfRenderSAXHandler::characters(const wchar_t __RPC_FAR* pwchChars, int cchChars)
{
	if (!textProcessing)
		return S_OK;

	std::wstring chars(pwchChars, cchChars);
	addCharsToTextBuffer(chars);
	return S_OK;
}

void FopIfRenderSAXHandler::drawBorderRectLine(RECT r, fopif::borderProps_t props)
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

void FopIfRenderSAXHandler::drawLine(RECT r, fopif::lineStyle_t style, int width, COLORREF color)
{
	LOGPEN penSpec = { .lopnStyle = PS_SOLID, .lopnWidth = { width, 0 }, .lopnColor = color };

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

			const double length = sqrt(dx*dx*1.0 + dy*dy*1.0);
			
			/* get offsets that are perpendicular to line orientation */
			const int offsetX = (int) ((dy * 1.0 / length) * penSpec.lopnWidth.x);
			const int offsetY = (int) ((dx * 1.0 / length) * penSpec.lopnWidth.x);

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

HRESULT STDMETHODCALLTYPE FopIfRenderSAXHandler::endElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName)
{
	if (wcscmp(pwchNamespaceUri, FOP_IF_NAMESPACE_URI.data()) == 0)
	{
		/* always process page starts and font setups */
		if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_PAGE.data()) == 0)
			processPageEnd();

		/* process these element ends only when processing a page */
		if (hasToRenderCurrentPage())  
		{
			if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_TEXT.data()) == 0)
				processTextEnd();
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_VIEWPORT.data()) == 0)
				processViewportEnd();
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_GROUP.data()) == 0)
				processViewportEnd();
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_CLIP_RECT.data()) == 0)
				processClipRectEnd();
		}
	}

	return S_OK;
}

void FopIfRenderSAXHandler::extractDualNumericParams(const std::wstring s, long& p1, long& p2)
{
	const size_t start = s.find_first_of('(');
	const size_t end = s.find_last_of(')');
	const size_t delim = s.find_last_of(',');

	if (start == std::wstring::npos || end == std::wstring::npos || delim == std::wstring::npos)
		throw std::invalid_argument("String does not contain dual numeric parameters");

	p1 = std::stol(s.substr(start + 1, delim - start - 1));
	p2 = std::stol(s.substr(delim + 1, end - delim - 1));
}

POINT FopIfRenderSAXHandler::getFopPoint(ISAXAttributes *attrs)
{
	int size;

	if (!SUCCEEDED(attrs->getLength(&size)))
		throw std::runtime_error("Could not get attribute length");

	POINT retval = { 0, 0 };
	for (size_t i = 0; i < size; i++)
	{
		int ignored;
		const wchar_t* uri, * localName, * qName, * value;

		if (!SUCCEEDED(attrs->getName(i, &uri, &ignored, &localName, &ignored, &qName, &ignored)))
			throw std::runtime_error("Could not get attribute name");

		if (wcscmp(uri, FOP_IF_NAMESPACE_URI.data()) == 0) {
			if (!SUCCEEDED(attrs->getValue(i, &value, &ignored)))
				throw std::runtime_error("Could not get attribute value");

			if (wcscmp(localName, FOP_POS_ATTR_X.data()) == 0)
				retval.x = wcstol(value, NULL, 10);
			else if (wcscmp(localName, FOP_POS_ATTR_Y.data()) == 0)
				/* NOTE: negation is intentionally here */
				retval.y = -wcstol(value, NULL, 10);
		}
	}

	return retval;
}

POINT FopIfRenderSAXHandler::getFopPoint(ISAXAttributes *attrs, int scaleBy)
{
	POINT retval = getFopPoint(attrs);

	retval.x = static_cast<long>(retval.x * 1.0f / scaleBy);
	retval.y = static_cast<long>(retval.y * 1.0f / scaleBy);

	return retval;
}

RECT FopIfRenderSAXHandler::getFopIfRect(ISAXAttributes *attrs)
{
	int size;

	if (!SUCCEEDED(attrs->getLength(&size)))
		throw std::runtime_error("Could not get attribute length");

	RECT retval = { 0, 0, 0, 0 };
	for (int i = 0; i < size; i++)
	{
		const wchar_t* uri, * localName, * qName, * value;
		int ignored;

		if (!SUCCEEDED(attrs->getName(i, &uri, &ignored, &localName, &ignored, &qName, &ignored)))
			throw std::runtime_error("Could not get attribute name");

		if (!SUCCEEDED(attrs->getValue(i, &value, &ignored)))
			throw std::runtime_error("Could not get attribute value");

		if (wcscmp(FOP_POS_ATTR_X.data(), localName) == 0)
			retval.left = wcstol(value, nullptr, 10);
		else if (wcscmp(FOP_POS_ATTR_Y.data(), localName) == 0)
			retval.top = wcstol(value, nullptr, 10);
		else if (wcscmp(FOP_SIZE_ATTR_WIDTH.data(), localName) == 0)
			retval.right = wcstol(value, nullptr, 10);
		else if (wcscmp(FOP_SIZE_ATTR_HEIGHT.data(), localName) == 0)
			retval.bottom = wcstol(value, nullptr, 10);
	}

	retval.right += retval.left;
	retval.bottom += retval.top;

	retval.top *= -1;
	retval.bottom *= -1;

	return retval;
}


RECT FopIfRenderSAXHandler::getFopIfRect(ISAXAttributes *attrs, int scaleBy)
{
	RECT retval = this->getFopIfRect(attrs);

	retval.bottom /= scaleBy;
	retval.left /= scaleBy;
	retval.top /= scaleBy;
	retval.right /= scaleBy;

	return retval;
}

bool FopIfRenderSAXHandler::hasToRenderCurrentPage() noexcept
{
	return (currentPage == renderPageNumber || renderPageNumber == FopIfRenderSAXHandler::ALLPAGES);
}

HRESULT STDMETHODCALLTYPE FopIfRenderSAXHandler::ignorableWhitespace(const wchar_t __RPC_FAR* pwchChars, int cchChars)
{
	addCharsToTextBuffer(std::wstring(pwchChars, cchChars));
	return S_OK;
}

void FopIfRenderSAXHandler::processBorderRectStart(ISAXAttributes *attrs)
{
	const RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	fopif::borderProps_t props;
	const wchar_t* value;
	int ignored;

	/* think: optimize for simple cases (just draw lines or whole rectangle)
	 * but also take paths with changing pens into account */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_BORDER_RECT_START.data(), (int)FOP_BORDER_RECT_START.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_START;
		drawBorderRectLine(r, props);
	}

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_BORDER_RECT_END.data(), (int)FOP_BORDER_RECT_END.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_END;
		drawBorderRectLine(r, props);
	}

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_BORDER_RECT_AFTER.data(), (int)FOP_BORDER_RECT_AFTER.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_AFTER;
		drawBorderRectLine(r, props);
	}
	
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_BORDER_RECT_BEFORE.data(), (int)FOP_BORDER_RECT_BEFORE.size(),
		&value, &ignored))) {
		props = fopif::stringToBorderProps(value);
		props.part = fopif::BP_BEFORE;
		drawBorderRectLine(r, props);
	}
}

void FopIfRenderSAXHandler::processClipRectStart(ISAXAttributes *attrs)
{
	setCliprect(getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH));
}

void FopIfRenderSAXHandler::processClipRectEnd()
{
	restoreCliprect();
}

void FopIfRenderSAXHandler::processFontStart(ISAXAttributes *attrs)
{
	LOGFONT newFontSpec = currentFontSpec;
	const wchar_t* value;
	int ignored;

	/* set font size */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int) FOP_IF_NAMESPACE_URI.size(),
		FOP_FONT_ATTR_SIZE.data(), (int) FOP_FONT_ATTR_SIZE.size(),
		&value, &ignored))) {
		newFontSpec.lfHeight = -wcstol(value, NULL, 10) / MILLIPOINT_TO_HUNDERDTH_INCH;
	}

	/* set font family (face name) */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int) FOP_IF_NAMESPACE_URI.size(),
		FOP_FONT_ATTR_FAMILY.data(), (int) FOP_FONT_ATTR_FAMILY.size(),
		&value, &ignored))) {
		wcsncpy_s(newFontSpec.lfFaceName, 32, fontMapper.getFontfaceAlias(value).c_str(), _TRUNCATE);
	}

	/* set style (oblique, italic, backslant (not supported)) */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int) FOP_IF_NAMESPACE_URI.size(),
		FOP_FONT_ATTR_STYLE.data(), (int) FOP_FONT_ATTR_STYLE.size(),
		&value, &ignored))) {

		if (wcscmp(value, FOP_FONT_STYLE_NORMAL.data()) == 0) {
			newFontSpec.lfWeight = FW_NORMAL;
			newFontSpec.lfItalic = FALSE;
			newFontSpec.lfStrikeOut = FALSE;
		}

		if (wcscmp(value, FOP_FONT_STYLE_ITALIC.data())) {
			newFontSpec.lfItalic = TRUE;
		}

		if (wcscmp(value, FOP_FONT_STYLE_OBLIQUE.data())) {
			newFontSpec.lfWeight = FW_BOLD;
		}
	}

	/* set font weight */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int) FOP_IF_NAMESPACE_URI.size(),
		FOP_FONT_ATTR_WEIGHT.data(), (int) FOP_FONT_ATTR_WEIGHT.size(),
		&value, &ignored))) {
		newFontSpec.lfWeight = wcstol(value, NULL, 10);
	}

	/* set color */
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int) FOP_IF_NAMESPACE_URI.size(),
		FOP_FONT_ATTR_COLOR.data(), (int) FOP_FONT_ATTR_COLOR.size(),
		&value, &ignored))) {
		SetTextColor(renderDC, fopif::colorStringToColorRef(value));
	}

	/* change and update the font if changes where made */
	if (memcmp(&currentFontSpec, &newFontSpec, sizeof(LOGFONT))) {
		currentFontSpec = newFontSpec;
		updateFont();
	}
}


void FopIfRenderSAXHandler::processImageStart(ISAXAttributes *attrs)
{
	const wchar_t* value;
	int ignored;

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_XLINK_NAMESPACE_URI.data(), (int)FOP_XLINK_NAMESPACE_URI.size(),
		XLINK_HREF.data(), (int)XLINK_HREF.size(), &value, &ignored)))
	{
		std::filesystem::path filename(value);
		if (filename.is_relative()) {
			filename = this->imgBasePath / filename;
			filename = std::filesystem::canonical(filename);
		}

		filename.make_preferred();
		FopIfImageRenderer::drawImage(filename, renderDC,
			getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH));
	}
}

void FopIfRenderSAXHandler::processImageEnd()
{

}

void FopIfRenderSAXHandler::processLineStart(ISAXAttributes *attrs)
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


void FopIfRenderSAXHandler::processRectStart(ISAXAttributes* attrs)
{
	RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	COLORREF color = fopif::stringToLineStyle(getStringAttributeValue(attrs, FOP_FILL_ATTR.data()));
	HBRUSH brush = CreateSolidBrush(color);
	if (!brush)
		throw std::runtime_error("Could not create brush for rectangle fill");

	FillRect(renderDC, &r, brush);
	DeleteObject(brush);
}


void FopIfRenderSAXHandler::processPageEnd()
{
	/* when printing all pages to printer DC, start a new page */
	if (isPrinting())
	{
		EndPage(renderDC);
		if (savedDC != 0)
			RestoreDC(renderDC, savedDC);
	}

	currentPage++;
}


void FopIfRenderSAXHandler::processPageStart(ISAXAttributes *attrs)
{
	if (currentPage != renderPageNumber && renderPageNumber != FopIfRenderSAXHandler::ALLPAGES) 
		return;

	/* when printing all pages to printer DC, start a new page   */
	if (isPrinting())
	{
		savedDC = SaveDC(renderDC);
		StartPage(renderDC);
	}

	/* perform initial operations on the page */
	SetMapMode(renderDC, MM_HIENGLISH);
	SetTextAlign(renderDC, TA_BASELINE);
	SetBkMode(renderDC, TRANSPARENT);
	SetTextColor(renderDC, RGB(0, 0, 0));
	updateFont();
}


void FopIfRenderSAXHandler::processTextEnd()
{
	if (textProcessing) 
	{
		/* use fast textout if possible */
		if (textWordSpacing == NO_WORD_SPACING && textLetterSpacing == NO_LETTER_SPACING)
		{
			TextOut(renderDC, textPos.x, textPos.y, textBuffer.data(), textBuffer.length());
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
	}
}


void FopIfRenderSAXHandler::processTextStart(ISAXAttributes *attrs)
{
	this->textProcessing = true;
	textPos = getFopPoint(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);

	const wchar_t* value;
	int ignored;

	textWordSpacing = NO_WORD_SPACING;
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_TEXT_WORD_SPACING.data(), (int)FOP_TEXT_WORD_SPACING.size(),
		&value, &ignored))) {
		textWordSpacing = wcstol(value, NULL, 10) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	}

	textLetterSpacing = NO_WORD_SPACING;
	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		FOP_TEXT_LETTER_SPACING.data(), (int)FOP_TEXT_LETTER_SPACING.size(),
		&value, &ignored))) {
		textLetterSpacing = wcstol(value, NULL, 10) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	}
}

void FopIfRenderSAXHandler::processViewportStart(ISAXAttributes *attrs)
{
	std::wstring attr = getStringAttributeValue(attrs, FOP_VIEWPORT_ATTR_TRANSFORM.data());
	bool viewPortChanged = false;

	if (attr.empty()) {
		for (const auto token_subrange : std::views::split(attr, " ")) {
			/* keep the current view port origin in any case */
			const std::wstring token(token_subrange.begin(), token_subrange.end());

			POINT pt;
			GetViewportOrgEx(renderDC, &pt);
			viewportOrgs.push(pt);

			if (token.starts_with(_T("translate"))) {
				long x, y;
				extractDualNumericParams(token, x, y);
				pt.x = static_cast<long>(x * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
				pt.y = static_cast<long>(-y * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
				LPtoDP(renderDC, &pt, 1);
				SetViewportOrgEx(renderDC, pt.x, pt.y, NULL);
				viewPortChanged = true;
			}
		}
	}

	viewportSetOrgs.push(viewPortChanged);

	std::wstring clipRectAttr = getStringAttributeValue(attrs, FOP_CLIPRECT_ATTR.data());
	if (!clipRectAttr.empty()) {
		auto coord_range = clipRectAttr | std::views::split(std::wstring_view(_T(" ")));

		const bool full_rect = std::ranges::distance(coord_range) == 4;
		viewportSetClipRect.push(full_rect);

		if (full_rect)	{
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

			setCliprect(r);
		}
	} else
		viewportSetClipRect.push(false);
}


void FopIfRenderSAXHandler::processViewportEnd()
{
	/* restore the old viewport origin */
	const bool restoreOrg = viewportSetOrgs.top();
	viewportSetOrgs.pop();

	if (restoreOrg) {
		const POINT oldOrg = viewportOrgs.top();
		viewportOrgs.pop();
		SetViewportOrgEx(renderDC, oldOrg.x, oldOrg.y, NULL);
	}

	const bool b_restoreCliprect = viewportSetClipRect.top();
	viewportSetClipRect.pop();

	if (b_restoreCliprect) 
		restoreCliprect();
}

void FopIfRenderSAXHandler::restoreCliprect()
{
	if (clipRects.empty())
		return;

	const RECT r = clipRects.top();

	if (IsRectEmpty(&r))
		SelectClipRgn(renderDC, NULL);
	else {
		HRGN rgn = CreateRectRgnIndirect(&r);
		if (rgn != NULL) 
		{
			SelectClipRgn(renderDC, rgn);
			DeleteObject(rgn);
		} else
			SelectClipRgn(renderDC, NULL);
	}

	clipRects.pop();
}

void FopIfRenderSAXHandler::setImageBasePath(std::filesystem::path basepath)
{	
	imgBasePath = basepath.make_preferred();
}

void FopIfRenderSAXHandler::setCliprect(RECT rect)
{
	RECT r;

	/* save the old cliprect */
	if (GetClipBox(renderDC, &r) != ERROR)
		clipRects.push(r);
	else
		clipRects.push({ 0, 0, 0, 0 });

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
}


HRESULT STDMETHODCALLTYPE FopIfRenderSAXHandler::startElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
	ISAXAttributes __RPC_FAR* pAttributes)
{
	if (wcscmp(pwchNamespaceUri, FOP_IF_NAMESPACE_URI.data()) == 0)
	{
		/* always process page starts and font setups */
		if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_PAGE.data()) == 0)
			processPageStart(pAttributes);
		else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_FONT.data()) == 0)
			processFontStart(pAttributes);

		/* process other nodes only when processing a current page (or all pages) */
		if (hasToRenderCurrentPage())
		{
			if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_TEXT.data()) == 0)
				processTextStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_LINE.data()) == 0)
				processLineStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_RECT.data()) == 0)
				processRectStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_VIEWPORT.data()) == 0)
				processViewportStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_BORDER_RECT.data()) == 0)
				processBorderRectStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_IMAGE.data()) == 0)
				processImageStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_CLIP_RECT.data()) == 0)
				processClipRectStart(pAttributes);
			else if (wcscmp(pwchLocalName, FOP_IF_ELEMENT_GROUP.data()) == 0)
				processViewportStart(pAttributes);
		}
	}

	return S_OK;
}

long FopIfRenderSAXHandler::getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName)
{
	const wchar_t* value;
	int ignored;

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		attrName.data(), (int)attrName.size(),
		&value, &ignored))) {
		return wcstol(value, NULL, 10);
	}

	throw std::invalid_argument("Attribute not found: " + std::string(attrName.begin(), attrName.end()));
}

std::wstring FopIfRenderSAXHandler::getStringAttributeValue(ISAXAttributes* attrs, const std::wstring attrName,
	bool allowMissing)
{
	const wchar_t* value;
	int ignored;

	if (SUCCEEDED(attrs->getValueFromName(
		FOP_IF_NAMESPACE_URI.data(), (int)FOP_IF_NAMESPACE_URI.size(),
		attrName.data(), (int)attrName.size(),
		&value, &ignored))) {
		return std::wstring(value);
	}

	if (!allowMissing)
		throw std::invalid_argument("Attribute not found: " + std::string(attrName.begin(), attrName.end()));

	return std::wstring();
}

void FopIfRenderSAXHandler::updateFont()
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