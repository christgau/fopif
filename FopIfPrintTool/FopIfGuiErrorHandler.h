#pragma once

#include "FopIfParseErrorHandler.h"

class FopIfGuiErrorHandler : public FopIfParseErrorHandler
{
protected:
	virtual void presentError(const char* msg, int line);
};