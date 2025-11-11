#include <windows.h>

#include "stdafx.h"
#include "FopIfPrintDLL.h"

#include "FopIfCommon.h"
#include "FopIfRenderer.h"
#include "FopIfRenderSAXHandler.h"

static LPWSTR imgBaseFilePath = NULL;

/* entry point */
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
		case DLL_PROCESS_ATTACH:
		case DLL_THREAD_ATTACH:
			CoInitialize(NULL);
			break;
		case DLL_PROCESS_DETACH:
			if (imgBaseFilePath) {
				free(imgBaseFilePath);
				imgBaseFilePath = NULL;
			}
			/* intended fall through (!) */
		case DLL_THREAD_DETACH:
			CoUninitialize();
			break;
	}

    return TRUE;
}

/*******************************************************************/
/* export function implementation */

int FOPIFPRINTDLL_API fopIfPrintFileA(LPCSTR lpFileName, HDC hdc)
{
	LPWSTR wideFn;
	size_t fnLen;
	int convRet, retval;

	/* check for valid pointer to file name */
	if (lpFileName == NULL)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return -1;
	}

	/* get length of filename string and return error if it is too long */
	fnLen = strnlen(lpFileName, MAX_PATH);
	if (fnLen == MAX_PATH) 
	{
		SetLastError(ERROR_BUFFER_OVERFLOW);
		return -1;
	}

	/* convert and call Unicode function */
	wideFn = (LPWSTR) calloc(fnLen + 1, sizeof(*wideFn));
	convRet = MultiByteToWideChar(CP_ACP, 0, lpFileName, (int) fnLen + 1, wideFn, (int) fnLen);

	retval = fopIfPrintFileW(wideFn, hdc);

	/* release memory */
	free(wideFn);

	return retval;
}

int FOPIFPRINTDLL_API fopIfPrintFileW(LPWSTR lpFileName, HDC hdc)
{
	FopIfRenderer renderer;

	try {
		renderer.setImageBasePath(imgBaseFilePath);
		renderer.setFileSource(lpFileName);
		renderer.renderPage(FopIfRenderSAXHandler::ALLPAGES, hdc);
	} catch (...) {
		return -1;
	}

	return renderer.getPageCount();
}

void FOPIFPRINTDLL_API fopIfSetImageBaseDir(LPCWSTR basePath)
{
	if (imgBaseFilePath) {
		free(imgBaseFilePath);
	}

	imgBaseFilePath = _wcsdup(basePath);
}