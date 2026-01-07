#include "StdAfx.h"
#include "FopIfRenderer.h"

#include <stdexcept>

namespace fopif
{
	Renderer::Renderer(void)
		:
		parser(nullptr)
	{
		VariantInit(&this->input);
		const HRESULT hr = CoCreateInstance(__uuidof(SAXXMLReader60), NULL, CLSCTX_ALL, IID_PPV_ARGS(&this->parser));

		if (!this->parser || FAILED(hr)) {
			throw std::runtime_error(std::format("cannot create ISAXXMLReader instance ({:x})", hr));
		}

		this->renderHandler = new fopif::RenderSAXHandler();
	}

	Renderer::~Renderer(void)
	{
		if (this->parser) this->parser->Release();

		delete this->renderHandler;

		freeInputBuffer();
	}

	void Renderer::setErrorHandler(FopIfParseErrorHandler* const handler)
	{
		this->parser->putErrorHandler(handler);
	}

	void Renderer::setFileSource(const std::filesystem::path filename)
	{
		/* read the content of the file into local memory */
		HANDLE file = CreateFileW(filename.c_str(),
			GENERIC_READ, FILE_SHARE_READ, nullptr,
			OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

		if (file == INVALID_HANDLE_VALUE)
			throw std::invalid_argument("Could not open file.");

		LARGE_INTEGER fileSize;
		if (!GetFileSizeEx(file, &fileSize)) {
			CloseHandle(file);
			throw std::invalid_argument("Could not get file size.");
		}

		const size_t fSize = static_cast<size_t>(fileSize.QuadPart);
		if (fSize > ULONG_MAX) {
			CloseHandle(file);
			throw std::invalid_argument("File too large.");
		}

		SAFEARRAY* xmlData = SafeArrayCreateVector(VT_UI1, 0, static_cast<ULONG>(fSize));
		if (!xmlData) {
			CloseHandle(file);
			throw std::bad_alloc();
		}

		BYTE* rawData = nullptr;
		const HRESULT hr = SafeArrayAccessData(xmlData, reinterpret_cast<void**>(&rawData));
		if (FAILED(hr) || !rawData) {
			SafeArrayDestroy(xmlData);
			CloseHandle(file);
			throw std::bad_alloc();
		}

		DWORD sizeRead;
		if (!ReadFile(file, rawData, fSize, &sizeRead, nullptr) || sizeRead != fSize) {
			SafeArrayUnaccessData(xmlData);
			SafeArrayDestroy(xmlData);
			CloseHandle(file);
			throw std::runtime_error("Could not read file data");
		}
		CloseHandle(file);

		freeInputBuffer();
		VariantInit(&this->input);
		input.vt = VT_ARRAY | VT_UI1;
		input.parray = xmlData;

		/* get page infos by fast scanning for page start elements */
		PageInfoSAXHandler page_info_handler;
		/* not sure why AddRef is really required here, but without we get exceptions */
		page_infos.clear();
		page_info_handler.AddRef();
		page_info_handler.setPageInfos(&page_infos);

		this->parser->putFeature(L"http://xml.org/sax/features/exhaustive-errors", VARIANT_TRUE);
		this->parser->putContentHandler(&page_info_handler);
		this->parser->parse(this->input);

		/* create render handler */
		this->parser->putContentHandler(this->renderHandler);
	}

	void Renderer::setImageBasePath(const std::filesystem::path basepath)
	{
		this->renderHandler->setImageBasePath(basepath);
	}

	void Renderer::renderToDC(const HDC dstDC)
	{
		renderToDC(dstDC, std::make_pair(1, getPageCount()));
	}

	void Renderer::renderToDC(const HDC dstDC, const std::pair<int, int> pageRange)
	{
		if (pageRange.first < 0 || pageRange.second > getPageCount() - 1 || pageRange.first > pageRange.second)
			throw std::out_of_range("Invalid page range for rendering.");

		/* set render target */
		this->renderHandler->setDC(dstDC);
		this->renderHandler->setRenderPageRange(pageRange);
		this->parser->parse(this->input);
	}

	void Renderer::freeInputBuffer()
	{
		if (this->input.vt != (VT_ARRAY | VT_UI1) || this->input.parray == nullptr)
			return;

		SafeArrayUnaccessData(this->input.parray);
		VariantClear(&(this->input));
	}

}