#include <windows.h>
#include "stdafx.h"

void DebugPrintSysErrorMessage(DWORD error)
{
#ifdef _DEBUG
    LPVOID lpMsgBuf;

    FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM,
        NULL,
        error,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPTSTR) &lpMsgBuf,
        0, NULL);

	OutputDebugString(LPWSTR(lpMsgBuf));

	LocalFree(lpMsgBuf);
#endif /* _DEBUG */
}

void DebugPrintLastErrorMessage(void)
{
	DebugPrintSysErrorMessage(GetLastError());
}