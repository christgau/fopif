#include "StdAfx.h"
#include "FopIfPageCountSAXHandler.h"
#include "FopIfCommon.h"

#include <string>
#include <string_view>

namespace fopif
{

double millipointToHundredMM(long millipoint)
{
	return millipoint / 72.0 * 2.54;
}


HRESULT PageCountSAXHandler::startElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
	ISAXAttributes __RPC_FAR* pAttributes)
{
	const std::wstring_view namespaceUri(pwchNamespaceUri, cchNamespaceUri);
	const std::wstring_view name(pwchLocalName, cchLocalName);

	if (namespaceUri == FOP_IF_NAMESPACE_URI) {
		if (name == FOP_IF_ELEMENT_PAGE) {
			POINT pageSize = { 0, 0 };

			wchar_t buffer[16] = { 0 };
			int bufsize = sizeof(buffer) / sizeof(buffer[0]);

			// Debug: list all attributes
#if 0
			int n;
			HRESULT hr = pAttributes->getLength(&n);
			if (FAILED(hr)) {
				throw std::runtime_error("could not get attribute length");
			}
			for (int i = 0; i < n; i++) {
				const wchar_t* uri;
				int uriLen;
				const wchar_t* localName;
				int localNameLen;
				const wchar_t* qName;
				int qNameLen;
				hr = pAttributes->getName(i, &uri, &uriLen, &localName, &localNameLen, &qName, &qNameLen);
				if (FAILED(hr)) {
					throw std::runtime_error("could not get attribute name");
				}

				OutputDebugStringW(std::wstring(L"Attribute: " + std::wstring(localName, localNameLen) + 
					L" uri: " + std::wstring(uri, uriLen) +
					L" qname: " + std::wstring(qName, qNameLen) +
					L"\n").c_str());
			}
#endif

			const wchar_t* pValue = &buffer[0];
			HRESULT hr = pAttributes->getValueFromName(
				nullptr, 0, FOP_SIZE_ATTR_WIDTH.data(), FOP_SIZE_ATTR_WIDTH.size(),
				&pValue, &bufsize);
			if (FAILED(hr) || !pValue) {
				throw std::runtime_error("could not get width attribute");
			}
			pageSize.x = millipointToHundredMM(std::stol(std::wstring(pValue, bufsize)));

			memset(&buffer[0], 0, sizeof(buffer));
			bufsize = sizeof(buffer) / sizeof(buffer[0]);
			pValue = &buffer[0];
			hr = pAttributes->getValueFromName(
				nullptr, 0,	FOP_SIZE_ATTR_HEIGHT.data(), FOP_SIZE_ATTR_HEIGHT.size(),
				&pValue, &bufsize);
			if (FAILED(hr) || !pValue) {
				throw std::runtime_error("could not get height attribute");
			}
			pageSize.y = millipointToHundredMM(std::stol(std::wstring(pValue, bufsize)));

			pageSizes.push_back(pageSize);
		}
	}

	return S_OK;
}

} // namespace fopif