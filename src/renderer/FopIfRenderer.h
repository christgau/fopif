#pragma once

#include <filesystem>

#include <MsXml6.h>
#include <oleauto.h>

#include "FopIfRenderSAXHandler.h"
#include "FopIfPageCountSAXHandler.h"

namespace fopif
{
	class Renderer
	{
	public:
		Renderer();
		~Renderer();

		/* return the number pages within the FOP-IF */
		size_t getPageCount() { return page_infos.size(); };

		/* set a file as source */
		void setFileSource(const std::filesystem::path filename);

		/* set the base path for relative image path */
		void setImageBasePath(const std::filesystem::path basepath);

		/* render a certain page (range) to the device context */
		void renderToDC(const HDC dstDC);
		void renderToDC(const HDC dstDC, const std::pair<size_t, size_t> pageRange);

		/* get the size of a page in 0.01 millimeters */
		POINT getPageSize(const size_t pageIndex) {
			const fopif::PageInfo page_info = page_infos.at(pageIndex);
			POINT retval(page_info.width, page_info.height);

			return retval;
		};

		const fopif::PageInfo getPageInfo(const size_t pageIndex) {
			return page_infos.at(pageIndex);
		}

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

		void freeInputBuffer() noexcept;
	};
}