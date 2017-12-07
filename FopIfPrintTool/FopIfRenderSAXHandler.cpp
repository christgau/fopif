#include "StdAfx.h"

#include "FopIfRenderSAXHandler.h"
#include "FopIfCommon.h"
#include "FopIfBorderTools.h"
#include "FopIfImageRenderer.h"

#include <math.h>
#include <string>
#include <strsafe.h>
#include "xercesc/sax2/Attributes.hpp"
#include "xercesc/util/BaseRefVectorOf.hpp"
#include "xercesc/framework/XMLBuffer.hpp"

#define DEFAULT_FONT_FACE "Helvetica"

#define NO_WORD_SPACING 0.0
#define NO_LETTER_SPACING 0.0

using xercesc::XMLString;
using xercesc::XMLBuffer;
using xercesc::XMLPlatformUtils;
using xercesc::BaseRefVectorOf;

using namespace fop_if;


FopIfRenderSAXHandler::FopIfRenderSAXHandler(void)
{
	renderDC = NULL;
	textBuffer = NULL;
	textProcessing = false;

	currentPage = 1;

	/* setting the default font (a helvetica imititate) */
	currentFontSpec.lfHeight =  166; /* = 12pt */
	currentFontSpec.lfWidth = 0;
	currentFontSpec.lfEscapement = 0;
	currentFontSpec.lfOrientation = 0;
	currentFontSpec.lfWeight = FW_NORMAL;
	currentFontSpec.lfItalic = FALSE;
	currentFontSpec.lfUnderline = FALSE;
	currentFontSpec.lfStrikeOut = 0;
	currentFontSpec.lfCharSet = DEFAULT_CHARSET;
	currentFontSpec.lfOutPrecision = OUT_DEFAULT_PRECIS;
	currentFontSpec.lfClipPrecision = OUT_TT_ONLY_PRECIS; //CLIP_DEFAULT_PRECIS;
	currentFontSpec.lfQuality = CLEARTYPE_QUALITY; //ANTIALIASED_QUALITY; //PROOF_QUALITY; //DEFAULT_QUALITY; 
	currentFontSpec.lfPitchAndFamily = DEFAULT_PITCH; // | FF_SWISS;
	wcscpy_s(currentFontSpec.lfFaceName, 32, _T(DEFAULT_FONT_FACE));

	currentFont = NULL;
	imgBasePath = NULL;

	//setImageBasePath(L"g:\\Projects\\Sports\\Rowing\\Aquarius\\Version3\\Bin\\Reporting\\");
}

FopIfRenderSAXHandler::~FopIfRenderSAXHandler(void)
{
	if (imgBasePath)
		free(imgBasePath);
}

void FopIfRenderSAXHandler::addCharsToTextBuffer(const XMLCh *const chars)
{
	if (!textProcessing)
		return;

	if (textBuffer == NULL)
		textBuffer = XMLString::replicate(chars);
	else {
		XMLSize_t n = XMLString::stringLen(textBuffer) + XMLString::stringLen(chars) + 1;
		XMLCh* buf = (XMLCh*) XMLPlatformUtils::fgMemoryManager->allocate(sizeof(XMLCh) * n);
		memset(buf, 0, n);
		XMLString::catString(buf, textBuffer);
		XMLString::catString(buf, chars);
		XMLString::release(&textBuffer);
		textBuffer = buf;
	}
}

void FopIfRenderSAXHandler::characters(const XMLCh *const chars, const XMLSize_t length)
{
	addCharsToTextBuffer(chars);
}

void FopIfRenderSAXHandler::drawBorderRectLine(RECT r, borderProps_t props)
{
	int width = (int) ((props.width *1.0) / (MILLIPOINT_TO_HUNDERDTH_INCH * 1.0));

	/* set line position */
	if (props.part == BP_START) {
		r.left += width / 2;
		r.right = r.left;
		r.bottom--;
	} else if (props.part == BP_END) {
		r.right -= width / 2;
		r.left = r.right;
		r.bottom--;
	} else if (props.part == BP_BEFORE) {
		r.top -= width / 2;
		r.bottom = r.top;
	} else if (props.part == BP_AFTER) {
		r.bottom += width / 2;
		r.top = r.bottom;
	}

	drawLine(r, props.style, width, props.color);
}

void FopIfRenderSAXHandler::drawLine(RECT r, lineStyle_t style, int width, COLORREF color)
{
	LOGPEN penSpec;

	penSpec.lopnColor = color;
	penSpec.lopnStyle = PS_SOLID;
	penSpec.lopnWidth.x = width;

	if (style == LT_SOLID)
		penSpec.lopnStyle = PS_SOLID;
	else if (style == LT_DOTTED)
		penSpec.lopnStyle = PS_DOT;
	else if (style == LT_DASHED)
		penSpec.lopnStyle = PS_DASH;
	else if (style == LT_DOUBLE) {
		penSpec.lopnStyle = PS_SOLID;
		penSpec.lopnWidth.x /= 3;
	}

	/* create pen and perform draw operations */
	LOGBRUSH brush = { BS_SOLID, penSpec.lopnColor, 0 };
	HPEN pen = ExtCreatePen(PS_GEOMETRIC | penSpec.lopnStyle | PS_ENDCAP_FLAT, 
		penSpec.lopnWidth.x, &brush, 0, NULL);

	if (pen != NULL) {
		HGDIOBJ oldPen = SelectObject(renderDC, (HGDIOBJ) pen);

		if (style == LT_SOLID || style == LT_DOTTED || style == LT_DASHED) {
			MoveToEx(renderDC, r.left, r.top, NULL);
			LineTo(renderDC, r.right, r.bottom);
		} else if (style == LT_DOUBLE) {
			
			/* some vector arithmetics */
			int dx = r.left - r.right;
			int dy = r.top - r.bottom;

			double length = sqrt(dx*dx*1.0 + dy*dy*1.0);
			
			/* get offsets that are perpendicular to line orientation */
			int offsetX = (int) ((dy * 1.0 / length) * penSpec.lopnWidth.x);
			int offsetY = (int) ((dx * 1.0 / length) * penSpec.lopnWidth.x);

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

void FopIfRenderSAXHandler::endElement(const XMLCh *const uri, const XMLCh *const localname, 
	const XMLCh *const qname)
{
	char* name = XMLString::transcode(localname);
	char* ns_uri = XMLString::transcode(uri);
	
	if (strcmp(ns_uri, FOP_IF_NAMESPACE_URI) == 0) 
	{
		/* always process page starts and font setups */
		if (strcmp(name, FOP_IF_ELEMENT_PAGE) == 0) 
			processPageEnd();

		/* process these element ends only when processing a page */
		if (hasToRenderCurrentPage())  
		{
			if (strcmp(name, FOP_IF_ELEMENT_TEXT) == 0) 
				processTextEnd();
			else if (strcmp(name, FOP_IF_ELEMENT_VIEWPORT) == 0)
				processViewportEnd();
			else if (strcmp(name, FOP_IF_ELEMENT_GROUP) == 0)
				processViewportEnd();
			else if (strcmp(name, FOP_IF_ELEMENT_CLIP_RECT) == 0)
				processClipRectEnd();
		}
	}

	XMLString::release(&name);
	XMLString::release(&ns_uri);	

}


bool FopIfRenderSAXHandler::extractDualNumericParams(const XMLCh *const chars, int& p1, int& p2)
{
	char* buffer = XMLString::transcode(chars);
	std::string str(buffer);
	std::string param;

	size_t start = str.find_first_of('(');
	size_t end = str.find_last_of(')');
	size_t delim = str.find_last_of(',');

	XMLString::release(&buffer);

	if (start == str.npos && end == str.npos && delim == str.npos)
		return false;

	param = str.substr(start + 1, delim - start - 1);
	p1 = atoi(param.c_str());
	param = str.substr(delim + 1, end - delim - 1);
	p2 = atoi(param.c_str());

	return true;
}



POINT FopIfRenderSAXHandler::getFopPoint(const Attributes &attrs)
{
	POINT retval = { 0, 0 };

	for (size_t i = 0; i < attrs.getLength(); i++)
	{
		char* name = XMLString::transcode(attrs.getQName(i));
		char* value = XMLString::transcode(attrs.getValue(i));

		if (strcmp(FOP_POS_ATTR_X, name) == 0)
			retval.x = atoi(value);
		else if (strcmp(FOP_POS_ATTR_Y, name) == 0)
			retval.y = -atoi(value);

		XMLString::release(&value);
		XMLString::release(&name);
	}

	return retval;
}

POINT FopIfRenderSAXHandler::getFopPoint(const Attributes &attrs, int scaleBy)
{
	POINT retval = getFopPoint(attrs);

	retval.x = (int) (retval.x * 1.0f / scaleBy);
	retval.y = (int) (retval.y * 1.0f / scaleBy);

	return retval;
}



RECT FopIfRenderSAXHandler::getFopIfRect(const Attributes &attrs)
{
	RECT retval = { 0, 0, 0, 0 };

	for (size_t i = 0; i < attrs.getLength(); i++)
	{
		char* name = XMLString::transcode(attrs.getQName(i));
		char* value = XMLString::transcode(attrs.getValue(i));

		if (strcmp(FOP_POS_ATTR_X, name) == 0)
			retval.left = atoi(value);
		else if (strcmp(FOP_POS_ATTR_Y, name) == 0)
			retval.top = atoi(value);
		else if (strcmp(FOP_SIZE_ATTR_WIDTH, name) == 0)
			retval.right = atoi(value);
		else if (strcmp(FOP_SIZE_ATTR_HEIGHT, name) == 0)
			retval.bottom = atoi(value);

		XMLString::release(&value);
		XMLString::release(&name);
	}

	retval.right += retval.left;
	retval.bottom += retval.top;

	retval.top *= -1;
	retval.bottom *= -1;

	return retval;
}


RECT FopIfRenderSAXHandler::getFopIfRect(const Attributes &attrs, int scaleBy)
{
	RECT retval = this->getFopIfRect(attrs);

	retval.bottom /= scaleBy;
	retval.left /= scaleBy;
	retval.top /= scaleBy;
	retval.right /= scaleBy;

	return retval;
}

bool FopIfRenderSAXHandler::hasToRenderCurrentPage()
{
	return (currentPage == renderPageNumber || renderPageNumber == FopIfRenderSAXHandler::ALLPAGES);
}

void FopIfRenderSAXHandler::ignorableWhitespace(const XMLCh *const chars, const XMLSize_t length)
{
	addCharsToTextBuffer(chars);
}

void FopIfRenderSAXHandler::processBorderRectStart(const Attributes &attrs)
{
	RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	XMLSize_t index;
	borderProps_t props;

	/* think: optimize for simple cases (just draw lines or whole rectangle)
	 * but also take paths with changing pens into account */
	if (attrs.getIndex(_T(FOP_BORDER_RECT_START), index)) {
		props.part = BP_START;
		if (stringToBorderProps(attrs.getValue(index), props))
			drawBorderRectLine(r, props);
	} 
	
	if (attrs.getIndex(_T(FOP_BORDER_RECT_END), index)) {
		props.part = BP_END;
		if (stringToBorderProps(attrs.getValue(index), props))
			drawBorderRectLine(r, props);
	} 
	
	if (attrs.getIndex(_T(FOP_BORDER_RECT_AFTER), index)) {
		props.part = BP_AFTER;
		if (stringToBorderProps(attrs.getValue(index), props))
			drawBorderRectLine(r, props);
	} 
	
	if (attrs.getIndex(_T(FOP_BORDER_RECT_BEFORE), index)) {
		props.part = BP_BEFORE;
		if (stringToBorderProps(attrs.getValue(index), props))
			drawBorderRectLine(r, props);
	}
}

void FopIfRenderSAXHandler::processClipRectStart(const Attributes &attrs)
{
	RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	setCliprect(r);
}

void FopIfRenderSAXHandler::processClipRectEnd()
{
	restoreCliprect();
}

void FopIfRenderSAXHandler::processFontStart(const Attributes &attrs)
{
	XMLSize_t index;
	LOGFONT newFontSpec = currentFontSpec;

	/* set font size */
	if (attrs.getIndex(_T(FOP_FONT_ATTR_SIZE), index)) 
		newFontSpec.lfHeight = - XMLString::parseInt(attrs.getValue(index)) / 
			MILLIPOINT_TO_HUNDERDTH_INCH;

	/* set font family (face name) */
	if (attrs.getIndex(_T(FOP_FONT_ATTR_FAMILY), index)) 
	{
		string mappedfamily = fontMapper.getFontfaceAlias(attrs.getValue(index));
		mbstowcs_s(NULL, newFontSpec.lfFaceName, 32, mappedfamily.c_str(), _TRUNCATE);
	}

	/* set style (oblique, italic, backslant (not supported)) */
	if (attrs.getIndex(_T(FOP_FONT_ATTR_STYLE))) {

		if (XMLString::equals(attrs.getValue(index), _T(FOP_FONT_STYLE_NORMAL))) {
			newFontSpec.lfWeight = FW_NORMAL;
			newFontSpec.lfItalic = FALSE;
			newFontSpec.lfStrikeOut = FALSE;
		}

		if (XMLString::equals(attrs.getValue(index), _T(FOP_FONT_STYLE_ITALIC))) {
			newFontSpec.lfItalic = TRUE;
		}

		if (XMLString::equals(attrs.getValue(index), _T(FOP_FONT_STYLE_OBLIQUE))) {
			newFontSpec.lfWeight = FW_BOLD;
		}
	}

	/* set font weight */
	if (attrs.getIndex(_T(FOP_FONT_ATTR_WEIGHT), index)) 
		newFontSpec.lfWeight = XMLString::parseInt(attrs.getValue(index));

	/* set color */
	if (attrs.getIndex(_T(FOP_FONT_ATTR_COLOR), index)) {
		COLORREF color;
		if (colorStringToColorRef(attrs.getValue(index), color))
			SetTextColor(renderDC, color);
	}

	/* change and update the font if changes where made */
	if (memcmp(&currentFontSpec, &newFontSpec, sizeof(LOGFONT))) {
		currentFontSpec = newFontSpec;
		updateFont();
	}
}


void FopIfRenderSAXHandler::processImageStart(const Attributes &attrs)
{
	imageRect = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	XMLSize_t index;

	/* check if image is referenced or instream, then it is SVG */
	if (attrs.getIndex(TEXT(FOP_XLINK_NAMESPACE_URI), TEXT(XLINK_HREF), index)) 
	{
		if (XMLString::startsWith(attrs.getValue(index), L".") && imgBasePath) 
		{
			/* convert relative paths to absolute ones */			
			LPWSTR filename = (LPWSTR) calloc((MAX_PATH), sizeof(*filename));
			
			wcscat_s(filename, MAX_PATH, imgBasePath);
			wcscat_s(filename, MAX_PATH, attrs.getValue(index));

			FopIfImageRenderer::drawImage(filename, renderDC, &imageRect);
		} else 
		{
			/* use attribute value */
			XMLCh* filename = XMLString::replicate(attrs.getValue(index));
			FopIfImageRenderer::drawImage(filename, renderDC, &imageRect);
			XMLString::release(&filename);
		}
	}
}


void FopIfRenderSAXHandler::processImageEnd()
{

}


void FopIfRenderSAXHandler::processLineStart(const Attributes &attrs)
{
	int lineWidth;
	COLORREF color;
	RECT r;

	r.left = XMLString::parseInt(attrs.getValue(_T(FOP_LINE_X1)));
	r.top = -XMLString::parseInt(attrs.getValue(_T(FOP_LINE_Y1)));
	r.right = XMLString::parseInt(attrs.getValue(_T(FOP_LINE_X2)));
	r.bottom = -XMLString::parseInt(attrs.getValue(_T(FOP_LINE_Y2)));

	lineWidth = XMLString::parseInt(attrs.getValue(_T(FOP_LINE_STROKE_WIDTH)));

	if (!colorStringToColorRef(attrs.getValue(_T(FOP_LINE_COLOR)), color))
		return;

	/* convert extends to device units */
	r.left = (long) (r.left * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.top = (long) (r.top * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.right = (long) (r.right * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	r.bottom = (long) (r.bottom * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
	lineWidth = (int) (lineWidth * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);

	/* set correct style */
	lineStyle_t style;
	if (!stringToLineStyle(attrs.getValue(_T(FOP_LINE_STYLE)), style))
		return;

	drawLine(r, style, lineWidth, color);
}


void FopIfRenderSAXHandler::processRectStart(const Attributes &attrs)
{
	RECT r = getFopIfRect(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);
	COLORREF color;
	
	if (colorStringToColorRef(attrs.getValue(_T(FOP_FILL_ATTR)), color)) 
	{
		HBRUSH brush = CreateSolidBrush(color);
		if (brush) 
		{
			FillRect(renderDC, &r, brush);
			DeleteObject(brush);
		}
	}
}


void FopIfRenderSAXHandler::processPageEnd()
{
	/* when printing all pages to printer DC, start a new page   */
	if (isPrinting())
	{
		EndPage(renderDC);
		if (savedDC != 0)
			RestoreDC(renderDC, savedDC);
	}

	currentPage++;
}


void FopIfRenderSAXHandler::processPageStart(const Attributes &attrs)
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
/*	TextOut(renderDC, 100, 100, _T("This is a multiple line block that extends"), 42);
	TextOut(renderDC, 100, -400, _T("This is a multiple line block that extends"), 42);*/

/*	SelectObject(renderDC, CreateSolidBrush(RGB(currentPage * 32, 0, 0)));
	Ellipse(renderDC, -200, -200, 200, 200);*/
}


void FopIfRenderSAXHandler::processTextEnd()
{
	if (textProcessing) 
	{
		/* use fast textout if possible */
		int textLength = (int) XMLString::stringLen(textBuffer);

		if (textWordSpacing == NO_WORD_SPACING && textLetterSpacing == NO_LETTER_SPACING)
		{
#ifdef DEBUG
//			wchar_t buffer[80];	
//			swprintf(buffer, sizeof(buffer), L"TEXT %d. %d: %s\n", textPos.x, textPos.y, (wchar_t*) textBuffer);
//			OutputDebugString(buffer);
#endif
			TextOut(renderDC, textPos.x, textPos.y, textBuffer, textLength);
		}
		else {

			double x = textPos.x * 1.0;
			SIZE textSize;

			/* "non-trivial" output method. code insprired by IFRenderer.java */
			for (XMLCh* letter = textBuffer; *letter; letter++) 
			{
				TextOut(renderDC, ROUND(x), textPos.y, letter, 1);
				GetTextExtentPoint32(renderDC, letter, 1, &textSize);

				/* trivial letter spacing */
				x += textSize.cx + textLetterSpacing;

				/* word spacing */
				if (*letter == CHAR_SPACE || *letter == CHAR_NBSPACE) 
					x += textWordSpacing;
				
				/* TODO: add support for dx-Array */
			}
		}

		XMLString::release(&textBuffer);
		textProcessing = false;
	}
}


void FopIfRenderSAXHandler::processTextStart(const Attributes &attrs)
{
	textProcessing = true;
	textPos = getFopPoint(attrs, MILLIPOINT_TO_HUNDERDTH_INCH);

	XMLSize_t index;

	if (attrs.getIndex(_T(FOP_TEXT_WORD_SPACING), index)) 
		textWordSpacing = XMLString::parseInt(attrs.getValue(index)) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	else 
		textWordSpacing = NO_WORD_SPACING;

	if (attrs.getIndex(_T(FOP_TEXT_LETTER_SPACING), index))
		textLetterSpacing = XMLString::parseInt(attrs.getValue(index)) * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH;
	else 
		textLetterSpacing = NO_WORD_SPACING;
}



void FopIfRenderSAXHandler::processViewportStart(const Attributes &attrs)
{
	const XMLCh* attr = attrs.getValue(_T("transform"));
	bool viewPortChanged = false;

	if (attr != NULL)
	{
		XERCES_CPP_NAMESPACE::BaseRefVectorOf<XMLCh>* ops = XMLString::tokenizeString(attr);

		for (size_t i = 0; i < ops->size(); i++) 
		{
			XMLCh* op = ops->elementAt(i);
			int x, y;
			POINT pt;

			/* keep the current view port origin in any case */
			GetViewportOrgEx(renderDC, &pt);
			viewportOrgs.push(pt);

			if (XMLString::startsWith(op, _T("translate")) && extractDualNumericParams(op, x, y))
			{
				pt.x = (long) (x * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
				pt.y = (long) (-y * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
				LPtoDP(renderDC, &pt, 1);
				SetViewportOrgEx(renderDC, pt.x, pt.y, NULL);
				viewPortChanged = true;
			}
		}

		delete ops;
	}

	viewportSetOrgs.push(viewPortChanged);

	XMLSize_t index;
	if (attrs.getIndex(_T(FOP_CLIPRECT_ATTR), index))
	{
		XERCES_CPP_NAMESPACE::BaseRefVectorOf<XMLCh>* coords = XMLString::tokenizeString(attrs.getValue(index));
		viewportSetClipRect.push(coords->size() == 4);

		RECT r;
		if (coords->size() == 4)
		{
			r.left = XMLString::parseInt(coords->elementAt(0));
			r.top = XMLString::parseInt(coords->elementAt(1));
			r.right = XMLString::parseInt(coords->elementAt(2));
			r.bottom = XMLString::parseInt(coords->elementAt(3));

			r.left =  (long) (r.left * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.top = (long) (-r.top * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.right = (long) (r.right * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);
			r.bottom = (long) (-r.bottom * 1.0f / MILLIPOINT_TO_HUNDERDTH_INCH);

			setCliprect(r);
		}

		delete coords;
	} else
		viewportSetClipRect.push(false);
}


void FopIfRenderSAXHandler::processViewportEnd()
{
	/* restore the old viewport origin */
	bool restoreOrg = viewportSetOrgs.top();
	viewportSetOrgs.pop();

	if (restoreOrg) {
		POINT oldOrg = viewportOrgs.top();
		viewportOrgs.pop();
		SetViewportOrgEx(renderDC, oldOrg.x, oldOrg.y, NULL);
	}

	bool b_restoreCliprect = viewportSetClipRect.top();
	viewportSetClipRect.pop();

	if (b_restoreCliprect) 
		restoreCliprect();
}

void FopIfRenderSAXHandler::restoreCliprect()
{
	if (clipRects.empty())
		return;

	RECT r = clipRects.top();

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

void FopIfRenderSAXHandler::setImageBasePath(const LPWSTR base)
{	
	if (imgBasePath)
		free(imgBasePath);

	imgBasePath = _wcsdup(base);
}

void FopIfRenderSAXHandler::setCliprect(RECT rect)
{
	RECT r;
	RECT emptyRect = { 0, 0, 0, 0 };

	/* save the old cliprect */
	if (GetClipBox(renderDC, &r) != ERROR)
		clipRects.push(r);
	else
		clipRects.push(emptyRect);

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


void FopIfRenderSAXHandler::startElement(const XMLCh* const uri, const XMLCh* 
	const localname, const XMLCh* const qname, const Attributes& attrs)
{
	char* name = XMLString::transcode(localname);
	char* ns_uri = XMLString::transcode(uri);
	
	if (strcmp(ns_uri, FOP_IF_NAMESPACE_URI) == 0) 
	{
		/* always process page starts and font setups */
		if (strcmp(name, FOP_IF_ELEMENT_PAGE) == 0) 
			processPageStart(attrs);
		else if (strcmp(name, FOP_IF_ELEMENT_FONT) == 0) 
			processFontStart(attrs);

		/* process other nodes only when processing a current page (or all pages) */
		if (hasToRenderCurrentPage()) 
		{
			if (strcmp(name, FOP_IF_ELEMENT_TEXT) == 0) 
				processTextStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_LINE) == 0)
				processLineStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_RECT) == 0)
				processRectStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_VIEWPORT) == 0)
				processViewportStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_BORDER_RECT) == 0)
				processBorderRectStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_IMAGE) == 0)
				processImageStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_CLIP_RECT) == 0)
				processClipRectStart(attrs);
			else if (strcmp(name, FOP_IF_ELEMENT_GROUP) == 0)
				processViewportStart(attrs);
		}
	}

	XMLString::release(&name);
	XMLString::release(&ns_uri);	
}

void FopIfRenderSAXHandler::updateFont()
{
	HFONT newFont = CreateFontIndirect(&currentFontSpec);

	if (newFont)
	{
		SelectObject(renderDC, newFont);

		if (currentFont)
			DeleteObject(currentFont);

		currentFont = newFont;
	} else
		OutputDebugString(_T("fehler beim font erstellen\n"));
}