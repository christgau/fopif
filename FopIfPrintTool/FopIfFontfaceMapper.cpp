#include "StdAfx.h"

#include <algorithm>
#include <string>
#include <xercesc/util/XMLString.hpp>

#include "FopIfFontfaceMapper.h"

using xercesc::XMLString;

FopIfFontfaceMapper::FopIfFontfaceMapper(void)
{
	setDefaultMappings();
}

FopIfFontfaceMapper::~FopIfFontfaceMapper(void)
{

}


string FopIfFontfaceMapper::getFontfaceAlias(const string faceName)
{
	string face(faceName);

	std::transform(face.begin(), face.end(), face.begin(), ::tolower);
	map<string, string>::iterator item = faceMap.find(face);

	if (item == faceMap.end())
		return faceName;
	else
		return item->second;
}


string FopIfFontfaceMapper::getFontfaceAlias(const XMLCh *const faceName)
{
	char* buffer = XMLString::transcode(faceName);
	
	string str(buffer);
	string retval = getFontfaceAlias(buffer);

	XMLString::release(&buffer);

	return retval;
}


void FopIfFontfaceMapper::setDefaultMappings()
{
	faceMap["monospace"] = "Courier New";
	faceMap["courier"] = "Courier New";
	faceMap["fixed"] = "Courier New";
	faceMap["sans-serif"] = "Arial";
	faceMap["helvetica"] = "Arial";
	faceMap["serif"] = "Times New Roman";
	faceMap["times"] = "Times New Roman";
	faceMap["times roman"] = "Times New Roman";
	faceMap["roman"] = "Times New Roman";
//	faceMap["symbol"] = "Symbol";
}