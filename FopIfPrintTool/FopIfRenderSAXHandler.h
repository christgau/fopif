#pragma once

#include <stack>
#include <filesystem>

#include <MsXml6.h>

#include "FopIfBorderTools.h"
#include "FopIfFontfaceMapper.h"
#include "FopIfImageRenderer.h"

class FopIfRenderSAXHandler : public ISAXContentHandler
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
		currentPage = 0;
	};

	/* SAX handler for element start */
	HRESULT STDMETHODCALLTYPE startElement(
		const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
		const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
		const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
		ISAXAttributes __RPC_FAR* pAttributes);

	/* SAX handler for element end */
	HRESULT STDMETHODCALLTYPE endElement(
		const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
		const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
		const wchar_t __RPC_FAR* pwchRawName, int cchRawName);

	/* SAX handler for text nodes */
	HRESULT STDMETHODCALLTYPE characters(const wchar_t __RPC_FAR* pwchChars, int cchChars);

	/* SAX handler for ignorable whitespace */
	HRESULT STDMETHODCALLTYPE ignorableWhitespace(const wchar_t __RPC_FAR* pwchChars, int cchChars);

	HRESULT STDMETHODCALLTYPE processingInstruction(
		const wchar_t __RPC_FAR* pwchTarget, int cchTarget,
		const wchar_t __RPC_FAR* pwchData, int cchData)
	{
		return S_OK;
	}

	HRESULT STDMETHODCALLTYPE skippedEntity(const wchar_t __RPC_FAR* pwchVal, int cchVal)
	{
		return S_OK;
	}

	/* set base path for relative images */
	void setImageBasePath(std::filesystem::path basepath);

	long __stdcall QueryInterface(const struct _GUID& riid, void** ppvObject)
	{
		return 0;
	}

	unsigned long __stdcall AddRef()
	{
		return 0;
	}

	unsigned long __stdcall Release()
	{
		return 0;
	}

	static const int ALLPAGES = -1;

protected:
	/* utility functions to get points and rects from IF-XML */
	RECT getFopIfRect(ISAXAttributes *attrs);
	RECT getFopIfRect(ISAXAttributes *attrs, int scaleBy);

	POINT getFopPoint(ISAXAttributes *attrs);
	POINT getFopPoint(ISAXAttributes *attrs, int scaleBy);

	/* processing methods */
	void processBorderRectStart(ISAXAttributes *attrs);

	void processClipRectStart(ISAXAttributes *attrs);
	void processClipRectEnd();

	void processFontStart(ISAXAttributes *attrs);

	void processImageStart(ISAXAttributes *attrs);
	void processImageEnd();

	void processLineStart(ISAXAttributes *attrs);

	void processRectStart(ISAXAttributes *attrs);

	void processPageStart(ISAXAttributes *attrs);
	void processPageEnd();

	void processTextStart(ISAXAttributes *attrs);
	void processTextEnd();

	void processViewportStart(ISAXAttributes *attrs);
	void processViewportEnd();

	/* add characters to the string buffer */
	void addCharsToTextBuffer(const std::wstring s);

	/* draw a part of a border rect */
	void drawBorderRectLine(RECT r, fopif::borderProps_t props);

	/* draw a line with the given style and width */
	void drawLine(RECT r, fopif::lineStyle_t style, int width, COLORREF color);

	/* split a string containing ( ) */
	void extractDualNumericParams(const std::wstring s, long& p1, long& p2);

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
	std::wstring textBuffer;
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
	fopif::ImageRenderer imageRenderer;

	/* DC save state */
	int savedDC;

	/* base path relative images */
	std::filesystem::path imgBasePath;

	/*  */
	long getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName);
	std::wstring getStringAttributeValue(ISAXAttributes* attrs, const std::wstring attrName, bool allowMissing = false);

	/* check if the current page should be rendered */
	bool hasToRenderCurrentPage() noexcept;
	bool isPrinting() const { return (renderPageNumber == FopIfRenderSAXHandler::ALLPAGES); };
};
