#pragma once

#include <xercesc/sax2/DefaultHandler.hpp>
#include <xercesc/sax/SAXParseException.hpp>

//using xercesc::DefaultHandler;
using xercesc::ErrorHandler;
using xercesc::SAXParseException;	

class FopIfParseErrorHandler : public xercesc::ErrorHandler
{
public:
	void fatalError(const SAXParseException& e);

	void warning(const SAXParseException& e) {};
	void error(const SAXParseException& e) {};
	void resetErrors(void) {};

protected:
	virtual void presentError(const char* msg, int line) {};
};
