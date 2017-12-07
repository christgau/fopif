#include "StdAfx.h"
#include "FopIfGuiErrorHandler.h"


void FopIfGuiErrorHandler::presentError(const char* msg, int line)
{
	MessageBoxA(NULL, msg, NULL, MB_OK | MB_ICONWARNING);
}