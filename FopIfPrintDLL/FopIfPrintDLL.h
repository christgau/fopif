#pragma once

#include <windows.h>

//#ifdef NDEBUG
#define DEBUG_PRINT(x) OutputDebugString(_T("FopIfDll:") x)
//#endif /* NDEBUG */

#ifdef FOPIFPRINTDLL_EXPORTS
#define FOPIFPRINTDLL_API WINAPI
#else
#define FOPIFPRINTDLL_API WINAPI
#endif

#ifdef __cplusplus
extern "C" {  // only need to export C interface if
              // used by C++ source code
#endif
/* print a FOP IF file to the given printer HDC handle (Unicode and ANSI version) */ 

int FOPIFPRINTDLL_API fopIfPrintFileA(LPCSTR lpFileName, HDC hdc);
int FOPIFPRINTDLL_API fopIfPrintFileW(LPWSTR lpFileName, HDC hdc);
void FOPIFPRINTDLL_API fopIfSetImageBaseDir(LPCWSTR basePath);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#ifdef UNICODE
#define fopIfPrintFile fopIfPrintFileA
#else
#define fopIfPrintFile fopIfPrintFileW
#endif /* UNICODE */
