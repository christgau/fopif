#include "stdafx.h"
#include "dllmain.h"

#include "FopIfCommon.h"
#include "FopIfRenderer.h"
#include "FopIfRenderSAXHandler.h"

static LPWSTR imgBaseFilePath = NULL;

/* entry point */
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) noexcept
{
	switch (ul_reason_for_call)
	{
		case DLL_PROCESS_ATTACH:
		case DLL_THREAD_ATTACH:
		case DLL_THREAD_DETACH:
			break;
		case DLL_PROCESS_DETACH:
			if (imgBaseFilePath) {
				free(imgBaseFilePath);
				imgBaseFilePath = NULL;
			}
			break;
	}

    return TRUE;
}

/*******************************************************************/
/* export function implementation */

long FOPIFPRINTDLL_API fopIfPrintFileA(LPCSTR lpFileName, HDC hdc)
{

	/* check for valid pointer to file name */
	if (lpFileName == NULL)
	{
		SetLastError(ERROR_INVALID_PARAMETER);
		return -1;
	}

	/* get length of filename string and return error if it is too long */
	const size_t fnLen = strlen(lpFileName);
	if (fnLen >= MAX_PATH - 1)
	{
		SetLastError(ERROR_BUFFER_OVERFLOW);
		return -1;
	}

	/* convert and call Unicode function (allocate twice of the string length and hope for the best) */
	const LPWSTR wideFn = (LPWSTR) calloc(2 * fnLen + 1, sizeof(*wideFn));
	const int convRet = MultiByteToWideChar(CP_ACP, 0, lpFileName, (int) fnLen + 1, wideFn, 2 * (int) fnLen);
	if (convRet == 0)
	{
		free(wideFn);
		return -1;
	}

	const long retval = fopIfPrintFileW(wideFn, hdc);

	/* release memory */
	free(wideFn);

	return retval;
}

long FOPIFPRINTDLL_API fopIfPrintFileW(LPWSTR lpFileName, HDC hdc)
{
	fopif::Renderer renderer;

	try {
		renderer.setImageBasePath(imgBaseFilePath);
		renderer.setFileSource(lpFileName);
		renderer.renderToDC(hdc);
	} catch (const std::exception& ex) {
		OutputDebugStringW(_T("Exception in fopIfPrintFileW: "));
		OutputDebugStringW(std::wstring(ex.what(), ex.what() + strlen(ex.what())).c_str());
		return -1;
	}

	return static_cast<long>(renderer.getPageCount());
}

void FOPIFPRINTDLL_API fopIfSetImageBaseDir(LPCWSTR basePath)
{
	if (imgBaseFilePath) {
		free(imgBaseFilePath);
	}

	imgBaseFilePath = _wcsdup(basePath);
}