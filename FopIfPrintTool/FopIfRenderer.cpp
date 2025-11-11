#include "StdAfx.h"
#include "FopIfRenderer.h"

#include <stdexcept>

FopIfRenderer::FopIfRenderer(void)
	:
	parser(nullptr)
{
	VariantInit(&this->input);
	HRESULT hr = CoCreateInstance(
		__uuidof(SAXXMLReader60),
		NULL,
		CLSCTX_ALL,
		__uuidof(ISAXXMLReader),
		(void**)(this->parser));
}

FopIfRenderer::~FopIfRenderer(void)
{
	if (this->parser) {
		this->parser->Release();
	}

	freeInputBuffer();
}

void FopIfRenderer::setErrorHandler(FopIfParseErrorHandler *const handler)
{
	this->parser->putErrorHandler(handler);
}

void FopIfRenderer::setFileSource(const LPWSTR filename)
{
	/* read the content of the file into local memory */
	HANDLE file = CreateFileW(filename, 
		GENERIC_READ, FILE_SHARE_READ, nullptr, 
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file == INVALID_HANDLE_VALUE)
		throw std::invalid_argument("Could not open file.");

	LARGE_INTEGER fileSize;
	if (GetFileSizeEx(file, &fileSize)) {
		CloseHandle(file);
		throw std::invalid_argument("Could not get file size.");
	}

	size_t fSize = static_cast<size_t>(fileSize.QuadPart);
	if (fSize > ULONG_MAX) {
		CloseHandle(file);
		throw std::invalid_argument("File too large.");
	}

	SAFEARRAY* xmlData = SafeArrayCreateVector(VT_UI1, 0, (ULONG)fSize);
	if (!xmlData) {
		CloseHandle(file);
		throw std::bad_alloc();
	}

	BYTE* rawData = nullptr;
	HRESULT hr = SafeArrayAccessData(xmlData, reinterpret_cast<void**>(&rawData));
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

	/* get the number of pages by fast scanning for page start elements */
	this->parser->putContentHandler(this->pageCountHandler);
	this->parser->parse(this->input);

	/* create render handler */
	this->parser->putContentHandler(this->renderHandler);
}

void FopIfRenderer::setImageBasePath(const LPWSTR basepath)
{
	this->renderHandler->setImageBasePath(basepath);
}

void FopIfRenderer::renderPage(int pageNumber, HDC dstDC)
{
	if (pageNumber != FopIfRenderSAXHandler::ALLPAGES && !(pageNumber > 0 && pageNumber <= getPageCount()))
		return;

	/* set render target */
	this->renderHandler->setDC(dstDC);
	this->renderHandler->setRenderPageNumber(pageNumber);
	this->parser->parse(this->input);
}

void FopIfRenderer::freeInputBuffer()
{
	if (this->input.vt != (VT_ARRAY | VT_UI1) || this->input.parray == nullptr)
		return;

	SafeArrayUnaccessData(this->input.parray);
	VariantClear(&(this->input));
}
