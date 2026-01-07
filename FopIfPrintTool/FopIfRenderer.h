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
		int getPageCount() { return page_infos.size(); };

		/* set a file as source */
		void setFileSource(const std::filesystem::path filename);

		/* set the error handler */
		void setErrorHandler(FopIfParseErrorHandler* const handler);

		/* set the base path for relative image path */
		void setImageBasePath(const std::filesystem::path basepath);

		/* render a certain page (range) to the device context */
		void renderToDC(const HDC dstDC);
		void renderToDC(const HDC dstDC, const std::pair<int, int> pageRange);

		/* get the size of a page in 0.01 millimeters */
		POINT getPageSize(const int pageIndex) {
			fopif::PageInfo page_info = page_infos.at(pageIndex);
			POINT retval(page_info.width, page_info.height);

			return retval;
		};

		const std::vector<fopif::PageInfo> getPageInfos() {
			return this->page_infos;
		}

	private:
		/* the XML->SAX parser */
		ISAXXMLReader* parser;

		/* input buffer for MSXML */
		VARIANT input;

		/* page infos */
		std::vector<fopif::PageInfo> page_infos;

		/* handler for rendering */
		RenderSAXHandler* renderHandler;

		void freeInputBuffer();
	};
}