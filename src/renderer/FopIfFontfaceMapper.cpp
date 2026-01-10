#include "stdafx.h"

#include <algorithm>
#include <string>

#include "FopIfFontfaceMapper.h"

std::wstring FopIfFontfaceMapper::getFontfaceAlias(const std::wstring faceName)
{
	std::wstring face(faceName);

	std::transform(face.begin(), face.end(), face.begin(), std::tolower);
	std::map<std::wstring, std::wstring>::iterator item = faceMap.find(face);

	if (item == faceMap.end())
		return faceName;
	else
		return item->second;
}