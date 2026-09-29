#include "StdAfx.h"
#include "FopIfRenderer.h"

#include <memory>
#include <stdexcept>

namespace fopif
{
	class SAXErrorHandler : public ISAXErrorHandler
	{
	public:
		HRESULT STDMETHODCALLTYPE fatalError(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
		{
			presentError(pLocator, pwchErrorMessage, errCode);
			return E_FAIL;
		}

		HRESULT STDMETHODCALLTYPE ignorableWarning(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
		{
#ifndef _DEBUG
			OutputDebugStringW(pwchErrorMessage);
#endif
			return S_OK;
		};

		HRESULT STDMETHODCALLTYPE error(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
		{
			presentError(pLocator, pwchErrorMessage, errCode);
			return E_FAIL;
		}

		HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppvObject) noexcept
		{
			if (ppvObject == nullptr)
				return E_POINTER;

			*ppvObject = nullptr;
			if (riid != IID_IUnknown && riid != __uuidof(ISAXErrorHandler))
				return E_NOINTERFACE;

			*ppvObject = static_cast<ISAXErrorHandler*>(this);
			AddRef();

			return S_OK;
		}

		unsigned long STDMETHODCALLTYPE AddRef() noexcept
		{
			return InterlockedIncrement(&refCount);
		}

		unsigned long STDMETHODCALLTYPE Release() noexcept
		{
			const ULONG remaining = static_cast<ULONG>(InterlockedDecrement(&refCount));
			if (remaining == 0)
				delete this;

			return remaining;
		}

	protected:
		virtual void presentError(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
		{
			std::wstring errorMsg = L"FopIfParseError: ";
			if (pLocator) {
				int line, column;
				pLocator->getLineNumber(&line);
				pLocator->getColumnNumber(&column);

				errorMsg = errorMsg + std::format(_T("Line {}, column: {}, error 0x{:08x}: "), line, column, 
					static_cast<unsigned long>(errCode));
			}

			errorMsg += pwchErrorMessage;
			throw std::runtime_error(std::string(errorMsg.begin(), errorMsg.end()));
		};
	private:
		volatile LONG refCount = 1;
	};
}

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

		auto* errorHandler = new fopif::SAXErrorHandler();
		this->parser->putErrorHandler(errorHandler);
		errorHandler->Release();
		this->renderHandler = new fopif::RenderSAXHandler();
	}

	Renderer::~Renderer(void)
	{
		if (this->parser) this->parser->Release();

		if (this->renderHandler != nullptr) {
			this->renderHandler->Release();
		}

		freeInputBuffer();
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
		const auto releasePageInfoHandler = [](PageInfoSAXHandler* handler) {
			if (handler != nullptr)
				handler->Release();
		};
		std::unique_ptr<PageInfoSAXHandler, decltype(releasePageInfoHandler)> page_info_handler(
			new PageInfoSAXHandler(), releasePageInfoHandler);
		page_infos.clear();
		page_info_handler->setPageInfos(&page_infos);

		HRESULT parseResult = this->parser->putFeature(
			L"http://xml.org/sax/features/exhaustive-errors", VARIANT_TRUE);
		if (SUCCEEDED(parseResult))
			parseResult = this->parser->putContentHandler(page_info_handler.get());
		if (SUCCEEDED(parseResult))
			parseResult = this->parser->parse(this->input);
		if (FAILED(parseResult))
			throw std::runtime_error("Could not parse FOP IF document.");

		/* create render handler */
		const HRESULT renderHandlerResult = this->parser->putContentHandler(this->renderHandler);
		if (FAILED(renderHandlerResult))
			throw std::runtime_error("Could not set render SAX handler.");
	}

	void Renderer::setImageBasePath(const std::filesystem::path basepath)
	{
		this->renderHandler->setImageBasePath(basepath);
	}

	void Renderer::renderToDC(const HDC dstDC)
	{
		if (getPageCount() == 0)
			throw std::out_of_range("Cannot render a document without pages.");

		renderToDC(dstDC, std::make_pair(0, getPageCount() - 1));
	}

	void Renderer::renderToDC(const HDC dstDC, const std::pair<size_t, size_t> pageRange)
	{
		if (getPageCount() == 0)
			throw std::out_of_range("Cannot render a document without pages.");

		const size_t pageCount = getPageCount();
		if (pageRange.first >= pageCount || pageRange.second >= pageCount ||
			pageRange.first > pageRange.second)
			throw std::out_of_range("Invalid page range for rendering.");

		/* set render target */
		this->renderHandler->setDC(dstDC);
		this->renderHandler->setRenderPageRange(pageRange);
		const HRESULT hr = this->parser->parse(this->input);
		this->renderHandler->releaseFont();
		if (FAILED(hr))
			throw std::runtime_error("Could not render FOP IF document.");
	}

	void Renderer::freeInputBuffer() noexcept
	{
		if (this->input.vt != (VT_ARRAY | VT_UI1) || this->input.parray == nullptr)
			return;

		SafeArrayUnaccessData(this->input.parray);
		VariantClear(&(this->input));
	}

}