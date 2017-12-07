#pragma once

#include <vector>
#include <windows.h>

#include <xercesc/sax2/Attributes.hpp>
#include <xercesc/util/XMLString.hpp>
#include <xercesc/sax2/DefaultHandler.hpp>

using xercesc::Attributes;
using xercesc::DefaultHandler;
using xercesc::XMLString;

class FopIfPageCountSAXHandler : public DefaultHandler
{
public:
	FopIfPageCountSAXHandler(void);
	~FopIfPageCountSAXHandler(void);

	/* returns the number pages found wihthin the IF document */
	int getPageCount() { return pageCount; };

	/* return the dimensions of the page in 0.01 Millimeters */
	POINT getPageSize(int pageNumber);

	/* SAX handler */
	void startElement(const XMLCh* const uri, const XMLCh* const localname,
        const XMLCh* const qname, const Attributes& attrs);

private:
	int pageCount; 

	std::vector<POINT> pageSizes;

};
