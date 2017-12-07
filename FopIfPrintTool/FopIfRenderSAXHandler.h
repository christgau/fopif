#pragma once

#include <stack>
#include <xercesc/sax2/DefaultHandler.hpp>
#include <xercesc/sax2/Attributes.hpp>
#include <xercesc/util/XMLString.hpp>

#include "FopIfBorderTools.h"
#include "FopIfFontfaceMapper.h"

using xercesc::Attributes;
using xercesc::DefaultHandler;
using xercesc::XMLString;

using namespace fop_if;

class FopIfRenderSAXHandler : public DefaultHandler
{
public:
	FopIfRenderSAXHandler(void);
	~FopIfRenderSAXHandler(void);

	/* set the DC where a page should be rendered into */
	void setDC(HDC DC) { renderDC = DC; };

	/* set the number of the page that is going to be rendered */
	void setRenderPageNumber(int pageNumber) 
	{ 
		renderPageNumber = pageNumber; 
		currentPage = 1; 
	};

	/* SAX handler for element start */
	void startElement(const XMLCh* const uri, const XMLCh* const localname,
        const XMLCh* const qname, const Attributes& attrs);

	/* SAX handler for element end */
	void endElement(const XMLCh *const uri, const XMLCh *const localname, 
		const XMLCh *const qname);

	/* SAX handler for text nodes */
	void characters(const XMLCh *const chars, const XMLSize_t length);

	/* SAX handler for ignorable whitespace */
	void ignorableWhitespace(const XMLCh *const chars, const XMLSize_t length);

	/* set base path for relative images */
	void setImageBasePath(const LPWSTR base);

	static const int ALLPAGES = -1;

protected:
	/* utility functions to get points and rects from IF-XML */
	RECT getFopIfRect(const Attributes &attrs);
	RECT getFopIfRect(const Attributes &attrs, int scaleBy);

	POINT getFopPoint(const Attributes &attrs);
	POINT getFopPoint(const Attributes &attrs, int scaleBy);

	/* processing methods */
	void processBorderRectStart(const Attributes &attrs);

	void processClipRectStart(const Attributes &attrs);
	void processClipRectEnd();

	void processFontStart(const Attributes &attrs);

	void processImageStart(const Attributes &attrs);
	void processImageEnd();

	void processLineStart(const Attributes &attrs);

	void processRectStart(const Attributes &attrs);

	void processPageStart(const Attributes &attrs);
	void processPageEnd();

	void processTextStart(const Attributes &attrs);
	void processTextEnd();

	void processViewportStart(const Attributes &attrs);
	void processViewportEnd();

	/* add characters to the string buffer */
	void addCharsToTextBuffer(const XMLCh *const chars);

	/* draw a part of a border rect */
	void drawBorderRectLine(RECT r, borderProps_t props);

	/* draw a line with the given style and width */
	void drawLine(RECT r, lineStyle_t style, int width, COLORREF color);

	/* split a string containing ( ) */
	bool extractDualNumericParams(const XMLCh *const chars, int& p1, int& p2);

	/* set and unset the cliprect */
	void setCliprect(RECT rect);
	void restoreCliprect();

	/* create new font from LogFont member currentFontSpec,
	 * select the new font and delete the old one */
	void updateFont();


private:
	/* the DC to draw the page in */
	HDC renderDC;

	/* the number of the page that should be rendered */
	int renderPageNumber;
	int currentPage;

	/* text processing properties */
	bool textProcessing;
	XMLCh* textBuffer;
	POINT textPos;
	double textWordSpacing;
	double textLetterSpacing;

	/* viewport stuff */
	std::stack<POINT> viewportOrgs;
	std::stack<bool> viewportSetOrgs;
	std::stack<bool> viewportSetClipRect;

	/* cliping stuff */
	std::stack<RECT> clipRects;

	/* font related stuff */
	FopIfFontfaceMapper fontMapper;	
	LOGFONT currentFontSpec;
	HFONT currentFont;

	/* image stuff */
	RECT imageRect;

	/* DC save state */
	int savedDC;

	/* base path relative images */
	LPWSTR imgBasePath;

	/* check if the current page should be rendered */
	bool hasToRenderCurrentPage();
	bool isPrinting() { return (renderPageNumber == FopIfRenderSAXHandler::ALLPAGES); };
};
