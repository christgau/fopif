#pragma once

#include <map>
#include <string>
#include <xercesc/util/XMLString.hpp>

/* A mapper that tries to convert the font face name from 
 * the IF to a face name that is present on Windows. If 
 * such a conversion is not possible the original face name 
 * will be returned hoping that the Windows Font Mapper
 * will to its task well. */
class FopIfFontfaceMapper
{
public:
	/* return an alias  */
	std::string getFontfaceAlias(const std::string faceName);
	std::string getFontfaceAlias(const XMLCh *const faceName);

private:
	std::map<std::string, std::string> faceMap = {
		{"monospace", "Courier New"},
		{"courier", "Courier New"},
		{"fixed", "Courier New"},
		{"sans-serif", "Arial"},
		{"helvetica", "Arial"},
		{"serif", "Times New Roman"},
		{"times", "Times New Roman"},
		{"times roman", "Times New Roman"},
		{"roman", "Times New Roman"}
	};
};
