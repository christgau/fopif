#pragma once

#include <filesystem>

#include <MsXml6.h>
#include <oleauto.h>

#include "FopIfRenderSAXHandler.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfParseErrorHandler.h"

namespace fopif
{
	class Renderer
	{
	public:
		Renderer();
		~Renderer();

		/* return the number pages within the FOP-IF */
		int getPageCount() { return pageCountHandler->getPageCount(); };

		/* set a file as source */
		void setFileSource(const std::filesystem::path filename);

		/* set the error handler */
		void setErrorHandler(FopIfParseErrorHandler* const handler);

		/* set the base path for relative image path */
		void setImageBasePath(const std::filesystem::path basepath);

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
		RenderSAXHandler* renderHandler;

		/* handler for page-counting and dimension detection */
		fopif::PageCountSAXHandler* pageCountHandler;

		void freeInputBuffer();
	};
}