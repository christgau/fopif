#pragma once

#include <windows.h>

#define FOPIFPRINTDLL_API WINAPI

#ifdef __cplusplus
extern "C" {
#endif
/* print a FOP IF file to the given printer HDC handle (Unicode and ANSI version) */ 
long FOPIFPRINTDLL_API fopIfPrintFileA(LPCSTR lpFileName, HDC hdc);
long FOPIFPRINTDLL_API fopIfPrintFileW(LPWSTR lpFileName, HDC hdc);

/* Set base directory to resolve images */
void FOPIFPRINTDLL_API fopIfSetImageBaseDir(LPCWSTR basePath);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#ifdef UNICODE
#define fopIfPrintFile fopIfPrintFileW
#else
#define fopIfPrintFile fopIfPrintFileA
#endif /* UNICODE */
