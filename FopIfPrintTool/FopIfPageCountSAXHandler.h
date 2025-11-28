#pragma once

#include <windows.h>
#include <vector>
#include <stdexcept>

#include <MsXml6.h>

namespace fopif
{

class PageCountSAXHandler : public ISAXContentHandler
{
public:
	/* returns the number pages found wihthin the IF document */
	int getPageCount() noexcept {
		return pageSizes.size();
	};

	/* return the dimensions of the page in 0.01 Millimeters */
	POINT getPageSize(size_t pageNumber) {
		if (pageNumber < pageSizes.size()) {
            return pageSizes.at(pageNumber);
		}

		throw std::invalid_argument("Page number out of range");
	};

	// IUnknown methods
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, _COM_Outptr_ void __RPC_FAR *__RPC_FAR *ppvObject)
    {
        IUnknown* unk = NULL;

        if (ppvObject == NULL)
            return E_POINTER;

        if (riid == IID_IUnknown)
            unk = static_cast<IUnknown*>(this);
        else if (riid == __uuidof(ISAXContentHandler))
            unk = static_cast<ISAXContentHandler*>(this);
        else
            return E_NOINTERFACE;

        unk->AddRef();
        *ppvObject = unk;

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

private:
	std::vector<POINT> pageSizes;
    ULONG mRefCount;
};

}
// namespace fopif