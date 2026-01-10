#pragma once

#include <map>
#include <string>

/* A mapper that tries to convert the font face name from 
 * the IF to a face name that is present on Windows. If 
 * such a conversion is not possible the original face name 
 * will be returned hoping that the Windows Font Mapper
 * will to its task well. */
class FopIfFontfaceMapper
{
	public:
		/* return an alias  */
		std::wstring getFontfaceAlias(const std::wstring faceName);

	private:
		std::map<std::wstring, std::wstring> faceMap = {
			{_T("monospace"), _T("Courier New")},
			{_T("courier"), _T("Courier New")},
			{_T("fixed"), _T("Courier New")},
			{_T("sans-serif"), _T("Arial")},
			{_T("helvetica"), _T("Arial")},
			{_T("serif"), _T("Times New Roman")},
			{_T("times"), _T("Times New Roman")},
			{_T("times roman"), _T("Times New Roman")},
			{_T("roman"), _T("Times New Roman")}
		};
};
