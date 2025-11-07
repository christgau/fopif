#include "StdAfx.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfCommon.h"

#include <string_view>

HRESULT FopIfPageCountSAXHandler::startElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
	ISAXAttributes __RPC_FAR* pAttributes)
{
	std::wstring_view namespaceUri = std::wstring_view(pwchNamespaceUri, cchNamespaceUri);
	std::wstring_view name = std::wstring_view(pwchLocalName, cchLocalName);

	if (namespaceUri == FOP_IF_NAMESPACE_URI) {
		if (name == FOP_IF_ELEMENT_PAGE) {
			POINT pageSize;

			wchar_t buffer[16] = { 0 };
			int bufsize = sizeof(buffer);

			pAttributes->getValueFromName(pwchNamespaceUri, cchNamespaceUri,
				FOP_SIZE_ATTR_WIDTH.data(), FOP_SIZE_ATTR_WIDTH.size(),
				reinterpret_cast<const wchar_t**>(&buffer), &bufsize);
			pageSize.x = wcstol(buffer, NULL, 10) / MILLIPOINT_TO_HUNDRED_MM;

			memset(buffer, 0, sizeof(buffer));
			int bufsize = sizeof(buffer);
			pAttributes->getValueFromName(pwchNamespaceUri, cchNamespaceUri,
				FOP_SIZE_ATTR_HEIGHT.data(), FOP_SIZE_ATTR_HEIGHT.size(),
				reinterpret_cast<const wchar_t**>(&buffer), &bufsize);
			pageSize.y = wcstol(buffer, NULL, 10) / MILLIPOINT_TO_HUNDRED_MM;

			pageSizes.push_back(pageSize);
		}
	}

	return S_OK;
}
