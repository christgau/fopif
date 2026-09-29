#pragma once

#include <stack>
#include <filesystem>

#include <MsXml6.h>

#include "FopIfBorderTools.h"
#include "FopIfFontfaceMapper.h"
#include "FopIfImageRenderer.h"

namespace fopif {

class RenderSAXHandler : public ISAXContentHandler
{
public:
	RenderSAXHandler(void);
	~RenderSAXHandler(void);

	/* set the DC where a page should be rendered into */
    void setDC(HDC DC) noexcept { renderDC = DC; };
	void releaseFont() noexcept;

	/* set the number of the page that is going to be rendered */
	void setRenderPageRange(const std::pair<size_t, size_t> range) noexcept
	{ 
		renderPageRange = range; 
		currentPage = 0;
	};

	HRESULT STDMETHODCALLTYPE putDocumentLocator(ISAXLocator* pLocator) noexcept {
		return S_OK;
	}

	HRESULT STDMETHODCALLTYPE startDocument(void) noexcept {
		return S_OK;
	};

	HRESULT STDMETHODCALLTYPE endDocument(void) noexcept {
		return S_OK;
	};

	HRESULT STDMETHODCALLTYPE startPrefixMapping(
		const wchar_t* pwchPrefix, int cchPrefix,
		const wchar_t* pwchUri, int cchUri) noexcept {
		return S_OK;
	}

	HRESULT STDMETHODCALLTYPE endPrefixMapping(
		const wchar_t* pwchPrefix, int cchPrefix) noexcept {
		return S_OK;
	}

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

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) noexcept
	{
		if (ppvObject == nullptr)
			return E_POINTER;

		*ppvObject = nullptr;
		if (riid != IID_IUnknown && riid != __uuidof(ISAXContentHandler))
			return E_NOINTERFACE;

		*ppvObject = static_cast<ISAXContentHandler*>(this);
		AddRef();

		return S_OK;
	}

	ULONG STDMETHODCALLTYPE AddRef() noexcept
	{
		return static_cast<ULONG>(InterlockedIncrement(&refCount));
	}

	ULONG STDMETHODCALLTYPE Release() noexcept
	{
		const ULONG remaining = static_cast<ULONG>(InterlockedDecrement(&refCount));
		if (remaining == 0)
			delete this;

		return remaining;
	}

protected:
	/* utility functions to get points and rects from IF-XML */
	RECT getFopIfRect(ISAXAttributes *attrs);
	RECT getFopIfRect(ISAXAttributes *attrs, int scaleBy);

	POINT getFopPoint(ISAXAttributes *attrs);
	POINT getFopPoint(ISAXAttributes *attrs, int scaleBy);

	/* processing methods */
	void processBorderRectStart(ISAXAttributes *attrs);

	void processContentStart() noexcept;

	void processClipRectStart(ISAXAttributes *attrs);
	void processClipRectEnd();

	void processFontStart(ISAXAttributes *attrs);

	void processImageStart(ISAXAttributes *attrs);
	void processImageEnd() noexcept;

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
	void drawBorderRectLine(RECT r, fopif::borderProps_t props) noexcept;

	/* draw a line with the given style and width */
	void drawLine(RECT r, fopif::lineStyle_t style, const int width, const COLORREF color) noexcept;

	/* split a string containing ( ) */
	void extractDualNumericParams(const std::wstring s, long& p1, long& p2, const bool secondIsOptional = false);

	/* create new font from LogFont member currentFontSpec,
	 * select the new font and delete the old one */
	void updateFont();

private:
	/* the DC to draw the page in */
	HDC renderDC;
	volatile LONG refCount;

	/* the number of the page that should be rendered */
	std::pair<size_t, size_t> renderPageRange;
	size_t currentPage;

	/* text processing properties */
	bool textProcessing;
	std::wstring textBuffer;
	POINT textPos;
	double textWordSpacing;
	double textLetterSpacing;

	/* viewport and page size stuff */
	POINT currentPageSize;
	typedef struct viewChange {
		bool setOrigin;
		POINT origin;
		bool setClipRect;
		RECT cliprect;
	} viewChange_t;
	std::stack <viewChange_t> viewChanges;

	/* set and unset the cliprect */
	void setCliprect(RECT rect, viewChange_t * viewPortChange);
	void restoreCliprect(const RECT rect);

	/*
	std::stack<POINT> viewportOrgs;
	std::stack<bool> viewportSetOrgs;
	std::stack<bool> viewportSetClipRect;

	/* cliping stuff * /
	std::stack<RECT> clipRects;
	*/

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

	/* XML attribute helpers */
	long getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName);
	bool getIntAttributeValue(ISAXAttributes* attrs, const std::wstring attrName, long& value);
	std::wstring getStringAttributeValue(ISAXAttributes* attrs, const std::wstring attrName, bool allowMissing = false);

	/* check if the current page should be rendered */
	bool hasToRenderCurrentPage() noexcept;
	bool isPrinting() const {
		return GetDeviceCaps(renderDC, TECHNOLOGY) == DT_RASPRINTER;
	};
};

} // namespace fopif