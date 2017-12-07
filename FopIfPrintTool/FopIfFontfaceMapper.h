#pragma once

#include <map>
#include <string>
#include <xercesc/util/XMLString.hpp>

using std::string;
using std::map;

/* a mapper that tries to convert the font face name from 
 * the IF to a face name that is present on Windows. If 
 * such a conversion is not possible the original face name 
 * will be returned hoping that the Windows Font Mapper
 * will to its task well. */
class FopIfFontfaceMapper
{
public:
	FopIfFontfaceMapper(void);
	~FopIfFontfaceMapper(void);

	/* return an alias  */
	string getFontfaceAlias(const string faceName);
	string getFontfaceAlias(const XMLCh *const faceName);

private:
	/* fill the face map with default values (e.g. Helvetica -> Arial) */
	void setDefaultMappings();

	/* face map table */
	map<string, string> faceMap;
};
