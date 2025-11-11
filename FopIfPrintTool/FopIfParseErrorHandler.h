#pragma once

#include <Windows.h>
#include <MsXml6.h>

class FopIfParseErrorHandler : public ISAXErrorHandler
{
public:
	HRESULT __stdcall fatalError(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
	{
		presentError(pwchErrorMessage, errCode);
	}

	HRESULT ignoreableWarning(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
	{
#ifndef _DEBUG
		OutputDebugStringW(pwchErrorMessage);
#endif
	};

	HRESULT __stdcall error(ISAXLocator __RPC_FAR* pLocator, const wchar_t* pwchErrorMessage, HRESULT errCode)
	{
		presentError(pwchErrorMessage, errCode);
	}

	void resetErrors(void) {};

	long __stdcall QueryInterface(const struct _GUID&, void**)
	{
		return 0;
	}

	unsigned long __stdcall AddRef()
	{
		return 0;
	}

	unsigned long __stdcall Release()
	{
		return 0;
	}

protected:
	virtual void presentError(const wchar_t* pwchErrorMessage, HRESULT errCode) {};
};
