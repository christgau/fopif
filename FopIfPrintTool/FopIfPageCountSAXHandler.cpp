#include "StdAfx.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfCommon.h"

using xercesc::Attributes;
using xercesc::XMLString;

FopIfPageCountSAXHandler::FopIfPageCountSAXHandler(void)
{
	this->pageCount = 0;
}

FopIfPageCountSAXHandler::~FopIfPageCountSAXHandler(void)
{

}


void FopIfPageCountSAXHandler::startElement(const XMLCh* const uri, 
	const XMLCh* const localname, const XMLCh* const qname, 
	const Attributes& attrs)
{
	char* name = XMLString::transcode(localname);
	char* ns_uri = XMLString::transcode(uri);

	if (strcmp(ns_uri, FOP_IF_NAMESPACE_URI) == 0) 
		if (strcmp(name, FOP_IF_ELEMENT_PAGE) == 0) {
			
			POINT pageSize;

			pageSize.x = XMLString::parseInt(attrs.getValue(_T(FOP_SIZE_ATTR_WIDTH)));
			pageSize.y = XMLString::parseInt(attrs.getValue(_T(FOP_SIZE_ATTR_HEIGHT)));

			pageSize.x = (int) (pageSize.x / MILLIPOINT_TO_HUNDRED_MM);
			pageSize.y = (int) (pageSize.y / MILLIPOINT_TO_HUNDRED_MM);

			pageSizes.push_back(pageSize);

			this->pageCount++;
		} else if (strcmp(name, FOP_IF_ELEMENT_DOCUMENT) == 0) {
			pageCount = 0;
			pageSizes.clear();
		}

	XMLString::release(&name);
	XMLString::release(&ns_uri);
}

POINT FopIfPageCountSAXHandler::getPageSize(int pageNumber)
{
	POINT retval = { 0, 0 };

	pageNumber--;

	size_t index = (size_t) pageNumber;
	if (index >= 0 && index < pageSizes.size())
		retval = pageSizes.at(index);

	return retval;
}