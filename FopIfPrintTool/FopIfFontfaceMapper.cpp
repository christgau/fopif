#include "stdafx.h"

#include <algorithm>
#include <string>

#include "FopIfFontfaceMapper.h"

std::string FopIfFontfaceMapper::getFontfaceAlias(const std::string faceName)
{
	std::string face(faceName);

	std::transform(face.begin(), face.end(), face.begin(), ::tolower);
	std::map<std::string, std::string>::iterator item = faceMap.find(face);

	if (item == faceMap.end())
		return faceName;
	else
		return item->second;
}


std::string FopIfFontfaceMapper::getFontfaceAlias(const XMLCh *const faceName)
{
	char* buffer = xercesc::XMLString::transcode(faceName);
	
	std::string str(buffer);
	std::string retval = getFontfaceAlias(buffer);

	xercesc::XMLString::release(&buffer);

	return retval;
}