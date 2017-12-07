#pragma once

#include <xercesc/sax2/SAX2XMLReader.hpp>
#include <xercesc/framework/MemBufInputSource.hpp>

#include "FopIfRenderSAXHandler.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfParseErrorHandler.h"

using xercesc::MemBufInputSource;
using xercesc::SAX2XMLReader;


class FopIfRenderer
{
public:
	FopIfRenderer();
	~FopIfRenderer();

	/* return the number pages within the FOP-IF */
	int getPageCount() { return (pageCountHandler ? pageCountHandler->getPageCount() : 0); };

	/* set a file as source */
	bool setFileSource(const LPWSTR filename);

	/* set the error handler */
	void setErrorHandler(FopIfParseErrorHandler *const handler);

	/* set the base path for relative image path */
	void setImageBasePath(const LPWSTR basepath);

	/* render a certain page to the device context */
	bool renderPage(int pageNumber, HDC dstDC);

	/* get the size of a page */
	POINT getPageSize(int pageNumber) { return pageCountHandler->getPageSize(pageNumber); };

private:
	/* buffer containing the xml data */
	char* xml_buffer;

	/* memory source for SAX processing */
	MemBufInputSource* inputSource;

	/* the XML->SAX parser */
	SAX2XMLReader* parser;

	/* handler for rendering */
	FopIfRenderSAXHandler* renderHandler;

	/* handler for page-counting and dimension detection */
	FopIfPageCountSAXHandler *pageCountHandler;
};
