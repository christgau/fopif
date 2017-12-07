#include "StdAfx.h"

#include "FopIfParseErrorHandler.h"
#include <xercesc/util/XMLString.hpp>

using xercesc::XMLString;

void FopIfParseErrorHandler::fatalError(const SAXParseException& e)
{
    char* message = XMLString::transcode(e.getMessage());

	this->presentError(message, e.getLineNumber());

	XMLString::release(&message);
}