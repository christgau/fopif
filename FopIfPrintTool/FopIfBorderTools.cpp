#include "stdafx.h"
#include "FopIfBorderTools.h"

#include "FopIfCommon.h"
#include "WebColors.h"

#include <xercesc/util/XMLString.hpp>
#include <xercesc/util/BaseRefVectorOf.hpp>
#include <xercesc/util/HexBin.hpp>

#define FOP_RULE_STYLE_SOLID "solid"
#define FOP_RULE_STYLE_DOTTED "dotted"
#define FOP_RULE_STYLE_DASHED "dashed"
#define FOP_RULE_STYLE_DOUBLE "double"
#define FOP_RULE_STYLE_GROOVE "groove"
#define FOP_RULE_STYLE_RIDGE "ridge"

#define FOP_COLLAPSE_INNER "collapse-inner"
#define FOP_COLLAPSE_OUTER "collapse-outer"

using xercesc::HexBin;
using xercesc::XMLString;
using xercesc::XMLPlatformUtils;

namespace fop_if {

/* convert a atring to line style (case-insensitive) */
bool stringToLineStyle(const XMLCh* const styleStr, lineStyle_t& style)
{
	if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_SOLID)) == 0) {
		style = LT_SOLID;
		return true;
	} else if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_DOTTED)) == 0) {
		style = LT_DOTTED;
		return true;
	} else if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_DASHED)) == 0) {
		style = LT_DASHED;
		return true;
	} else if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_DOUBLE)) == 0) {
		style = LT_DOUBLE;
		return true;
	} else if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_GROOVE)) == 0) {
		style = LT_GROOVE;
		return true;
	} else if (XMLString::compareIString(styleStr, _T(FOP_RULE_STYLE_RIDGE)) == 0) {
		style = LT_RIDGE;
		return true;
	}

	return false;
}

/** convert color spec like #24fe2a to a COLORREF value needed by WinAPI */
bool colorStringToColorRef(const XMLCh *const chars, COLORREF& color)
{
	XMLCh* spec = XMLString::replicate(chars);
	bool retval = false;

	if (XMLString::startsWith(spec, _T(FOP_HEX_COLOR_PREFIX)))
	{
		XMLString::subString(spec, chars, 1, XMLString::stringLen(chars));
		XMLByte* hexBuffer = HexBin::decodeToXMLByte(spec);
		retval = hexBuffer != NULL;

		if (retval) 
		{
			XMLSize_t specLen = XMLString::stringLen(spec);

			if (specLen == 6) 
			{
				color = RGB(hexBuffer[0], hexBuffer[1], hexBuffer[2]);
				retval = true;
			} else 
				retval = false;

			XMLPlatformUtils::fgMemoryManager->deallocate(hexBuffer);
		} 
	} else {
		XMLString::lowerCase(spec);
		for (size_t i = 0; !retval && i < NUM_WEB_COLORS; i++)
			if (XMLString::equals(spec, webColors[i].name)) {
				retval = true;
				color = RGB(webColors[i].r, webColors[i].g, webColors[i].b);
			}
	}

	XMLString::release(&spec);

	return retval;
}


/* convert a string into a border line specification */
bool stringToBorderProps(const XMLCh* const styleStr, borderProps_t& props)
{
	bool retval = true;

	XMLCh* s = XMLString::replicate(styleStr);

	/* remove brackets */
	XMLString::lowerCase(s);
	for (XMLCh* ch = s; *ch; ch++)
		if (*ch == '(' || *ch == ')')
			*ch = CHAR_SPACE;

	XMLString::collapseWS(s);

	/* make colons to token seperators */
	XMLString::lowerCase(s);
	for (XMLCh* ch = s; *ch; ch++)
		if (*ch == ',')
			*ch = CHAR_SPACE;

	/* split string into tokens */
	XERCES_CPP_NAMESPACE::BaseRefVectorOf<XMLCh>* params = XMLString::tokenizeString(s);

	for (size_t i = 0; i < params->size() && retval; i++) 
	{
		if (i == 0)
			retval = stringToLineStyle(params->elementAt(i), props.style);
		else if (i == 1)
			retval = colorStringToColorRef(params->elementAt(i), props.color);
		else if (i == 2)
			props.width = XMLString::parseInt(params->elementAt(i));
		else if (i == 3) {
			if (XMLString::equals(params->elementAt(i), _T(FOP_COLLAPSE_OUTER)))
				props.collapse = BC_OUTER;
			else if (XMLString::equals(params->elementAt(i), _T(FOP_COLLAPSE_INNER)))
				props.collapse = BC_INNER;
		}
	}

	delete params;
	XMLString::release(&s);

	return retval;
}

}