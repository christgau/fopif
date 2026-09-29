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


HRESULT PageInfoSAXHandler::startElement(
	const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
	const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
	const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
	ISAXAttributes __RPC_FAR* pAttributes)
{
	try {
		const std::wstring_view namespaceUri(pwchNamespaceUri, cchNamespaceUri);
		const std::wstring_view name(pwchLocalName, cchLocalName);

		if (namespaceUri == FOP_IF_NAMESPACE_URI) {
			if (name == FOP_IF_ELEMENT_PAGE) {
				fopif::PageInfo page_info;

	#if 0
				// Debug: list all attributes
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

				int n_attribues = 0;
				pAttributes->getLength(&n_attribues);

				for (int i = 0; i < n_attribues; i++) {
					const wchar_t *name_str, *value_str;
					int nch_name = 0, nch_value = 0;

					pAttributes->getLocalName(i, &name_str, &nch_name);
					pAttributes->getValue(i, &value_str, &nch_value);

					std::wstring value(value_str, nch_value);

					if (fopif::saxStringEquals(name_str, nch_name, _T("index"))) {
						page_info.index = std::stoi(value);
					} else if (fopif::saxStringEquals(name_str, nch_name, _T("name"))) {
						page_info.name = value;
					} else if (fopif::saxStringEquals(name_str, nch_name, _T("page-master-name"))) {
						page_info.page_master = value;
					} else if (fopif::saxStringEquals(name_str, nch_name, _T("width"))) {
						page_info.width = (uint32_t) millipointToHundredMM(std::stoi(value));
					} else if (fopif::saxStringEquals(name_str, nch_name, _T("height"))) {
						page_info.height = (uint32_t) millipointToHundredMM(std::stoi(value));
					}
				}

				page_infos->push_back(page_info);
			}
		}

		return S_OK;
	} catch (...) {
		return E_FAIL;
	}
}

} // namespace fopif