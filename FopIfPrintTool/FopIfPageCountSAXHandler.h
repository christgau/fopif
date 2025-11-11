#pragma once

#include <windows.h>
#include <vector>
#include <stdexcept>

#include <MsXml6.h>

class FopIfPageCountSAXHandler : public ISAXContentHandler
{
public:
	/* returns the number pages found wihthin the IF document */
	int getPageCount() {
		return pageSizes.size();
	};

	/* return the dimensions of the page in 0.01 Millimeters */
	POINT getPageSize(size_t pageNumber) {
		if (pageNumber < pageSizes.size()) {
			return pageSizes[pageNumber];
		}

		throw std::invalid_argument("Page number out of range");
	};

	/* SAX handler */
	HRESULT __stdcall startElement(
		const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
		const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
		const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
		ISAXAttributes __RPC_FAR* pAttributes);

private:
	std::vector<POINT> pageSizes;

};
