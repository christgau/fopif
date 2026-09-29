#pragma once

#include <vector>
#include <stdexcept>

#include <MsXml6.h>

#include <FopIfCommon.h>

namespace fopif
{

class PageInfoSAXHandler : public ISAXContentHandler
{
public:
    PageInfoSAXHandler() noexcept : page_infos(nullptr), mRefCount(1) {}

	// IUnknown methods
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
    {
        if (ppvObject == NULL)
            return E_POINTER;

        *ppvObject = nullptr;
        if (riid == IID_IUnknown)
            *ppvObject = static_cast<IUnknown*>(this);
        else if (riid == __uuidof(ISAXContentHandler))
            *ppvObject = static_cast<ISAXContentHandler*>(this);
        else
            return E_NOINTERFACE;

        AddRef();
        return S_OK;
	}

    ULONG STDMETHODCALLTYPE AddRef(void)
    {
        return InterlockedIncrement(&mRefCount);
    }

    ULONG STDMETHODCALLTYPE Release(void)
    {
        const ULONG ulRefCount = InterlockedDecrement(&mRefCount);
        if (ulRefCount == 0) {
            delete this;
        }
		return ulRefCount;
    }

	/* SAX handler */
	HRESULT __stdcall startElement(
		const wchar_t __RPC_FAR* pwchNamespaceUri, int cchNamespaceUri,
		const wchar_t __RPC_FAR* pwchLocalName, int cchLocalName,
		const wchar_t __RPC_FAR* pwchRawName, int cchRawName,
		ISAXAttributes __RPC_FAR* pAttributes);


	/* irrelevant functions */
    HRESULT STDMETHODCALLTYPE putDocumentLocator(ISAXLocator* pLocator) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE startDocument(void) noexcept {
        return S_OK;
    };

    HRESULT STDMETHODCALLTYPE endDocument(void) noexcept {
        return S_OK;
    };

    HRESULT STDMETHODCALLTYPE startPrefixMapping(
        const wchar_t* pwchPrefix, int cchPrefix,
        const wchar_t* pwchUri, int cchUri) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE endPrefixMapping(
        const wchar_t* pwchPrefix, int cchPrefix) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE endElement(
        const wchar_t* pwchNamespaceUri, int cchNamespaceUri,
        const wchar_t* pwchLocalName, int cchLocalName,
        const wchar_t* pwchQName, int cchQName) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE characters(
        const wchar_t* pwchChars, int cchChars) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE ignorableWhitespace(
        const wchar_t* pwchChars, int cchChars) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE processingInstruction(
        const wchar_t* pwchTarget, int cchTarget,
        const wchar_t* pwchData, int cchData) noexcept {
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE skippedEntity(
        const wchar_t* pwchName, int cchName) noexcept {
        return S_OK;
    }

    void setPageInfos(std::vector<fopif::PageInfo> *page_infos) {
        this->page_infos = page_infos;
    }

private:
	std::vector<fopif::PageInfo> *page_infos;
    ULONG mRefCount;
};

}
// namespace fopif