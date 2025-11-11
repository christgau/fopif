#pragma once

#include <MsXml6.h>
#include <oleauto.h>

#include "FopIfRenderSAXHandler.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfParseErrorHandler.h"

class FopIfRenderer
{
public:
	FopIfRenderer();
	~FopIfRenderer();

	/* return the number pages within the FOP-IF */
	int getPageCount() { return pageCountHandler->getPageCount(); };

	/* set a file as source */
	void setFileSource(const LPWSTR filename);

	/* set the error handler */
	void setErrorHandler(FopIfParseErrorHandler *const handler);

	/* set the base path for relative image path */
	void setImageBasePath(const LPWSTR basepath);

	/* render a certain page to the device context */
	void renderPage(int pageNumber, HDC dstDC);

	/* get the size of a page */
	POINT getPageSize(int pageNumber) { return pageCountHandler->getPageSize(pageNumber); };

private:
	/* the XML->SAX parser */
	ISAXXMLReader* parser;

	/* input buffer for MSXML */
	VARIANT input;

	/* handler for rendering */
	FopIfRenderSAXHandler* renderHandler;

	/* handler for page-counting and dimension detection */
	FopIfPageCountSAXHandler *pageCountHandler;

	void freeInputBuffer();
};
