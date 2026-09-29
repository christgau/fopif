#include "stdafx.h"

#include <algorithm>
#include <cwctype>
#include <string>

#include "FopIfFontfaceMapper.h"

std::wstring FopIfFontfaceMapper::getFontfaceAlias(const std::wstring faceName)
{
	std::wstring face(faceName);

	std::transform(face.begin(), face.end(), face.begin(),
		[](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
	std::map<std::wstring, std::wstring>::iterator item = faceMap.find(face);

	if (item == faceMap.end())
		return faceName;
	else
		return item->second;
}