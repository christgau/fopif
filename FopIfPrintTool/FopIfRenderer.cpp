#include "StdAfx.h"
#include "FopIfRenderer.h"

#include <xercesc/sax2/XMLReaderFactory.hpp>

using xercesc::XMLException;
using xercesc::XMLReaderFactory;
using xercesc::XMLUni;

FopIfRenderer::FopIfRenderer(void)
{
	this->xml_buffer = NULL;
	this->inputSource = NULL;

	this->parser = XMLReaderFactory::createXMLReader();

	this->pageCountHandler = new FopIfPageCountSAXHandler();
	this->renderHandler = new FopIfRenderSAXHandler();	
}

FopIfRenderer::~FopIfRenderer(void)
{
	if (this->inputSource) 
		delete this->inputSource;

	if (this->xml_buffer)
		free(this->xml_buffer);

	delete this->parser;
	delete this->renderHandler;
	delete this->pageCountHandler;
}

void FopIfRenderer::setErrorHandler(FopIfParseErrorHandler *const handler)
{
	this->parser->setErrorHandler(handler);
}

bool FopIfRenderer::setFileSource(const LPWSTR filename)
{
	/* read the content of the file into local memory */

	HANDLE file = CreateFileW(filename, GENERIC_READ, FILE_SHARE_READ, NULL, 
		OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (file == INVALID_HANDLE_VALUE)
		return false;

	
	if (this->xml_buffer) {
		free(this->xml_buffer);
		this->xml_buffer = NULL;
	}

	DWORD fSize = GetFileSize(file, NULL);
	this->xml_buffer = (char*) calloc(1, fSize + 1);

	DWORD readSize;
	if (!ReadFile(file, this->xml_buffer, fSize, &readSize, NULL) || readSize != fSize) {
		free(this->xml_buffer);
		return false;
	}

	CloseHandle(file);

	/* setup the input source. We may reuse the documents content, so 
	 * therefore we use MemBufInputSource */
	if (this->inputSource)
		delete this->inputSource;

	this->inputSource = new xercesc::MemBufInputSource(
		(const XMLByte*) this->xml_buffer, fSize, filename, false);

	this->inputSource->setCopyBufToStream(true);

	/* get the number of pages by fast scanning for page start elements */
	this->parser->setFeature(XMLUni::fgSAX2CoreValidation, true);
	this->parser->setFeature(XMLUni::fgSAX2CoreNameSpaces, true);   

	this->parser->setContentHandler(this->pageCountHandler);
	try 
	{
		this->parser->parse(*(this->inputSource));
	} catch (const XMLException& e) {
		char* msg = XMLString::transcode(e.getMessage());
		OutputDebugStringA(msg);
		XMLString::release(&msg);
	}

	/* create render handler */
	this->parser->setContentHandler(this->renderHandler);

	return true;
}

void FopIfRenderer::setImageBasePath(const LPWSTR basepath)
{
	this->renderHandler->setImageBasePath(basepath);
}


bool FopIfRenderer::renderPage(int pageNumber, HDC dstDC)
{
	if (pageNumber != FopIfRenderSAXHandler::ALLPAGES && !(pageNumber > 0 && pageNumber <= getPageCount()))
		return false;

	/* set render target */
	this->renderHandler->setDC(dstDC);

	/* print all pages and use StartPage and EndPage */
	this->renderHandler->setRenderPageNumber(pageNumber);

	try 
	{
		this->parser->parse(*(this->inputSource));
	} catch (...) {
		OutputDebugString(_T("Fehler im XML\n"));
	}

	return true;
}