#ifndef FOPIFBORDERTOOLS_H
#define FOPIFBORDERTOOLS_H

#include <windows.h>
#include <xercesc/util/XMLString.hpp>

using xercesc::XMLString;

/* fop_if namespace */
namespace fop_if {

	/* type definitions */

	/** enumeration for the FOP-IF line styles */
	typedef enum { LT_NONE, LT_SOLID, LT_DOTTED, LT_DASHED, LT_DOUBLE, LT_GROOVE, LT_RIDGE } lineStyle_t;

	/** enumeration for border rect parts  */
	typedef enum { 
		BP_NONE = 0, 
		BP_START = 1, 
		BP_END = 2, 
		BP_BEFORE = 4, 
		BP_AFTER = 8
	} borderRectPart_t; 

	/** enum for type of border collapse */
	typedef enum { BC_NONE, BC_INNER, BC_OUTER } borderCollapse_t;

	/** definition of a border rect line */
	typedef struct {
		lineStyle_t style;
		COLORREF color;
		int width;
		borderRectPart_t part;
		borderCollapse_t collapse;
	} borderProps_t;


	/* converstion functions */

	/** convert a atring to line style (case-insensitive) */
	bool stringToLineStyle(const XMLCh* const styleStr, lineStyle_t& style);

	/** convert a string into a border line specification */
	bool stringToBorderProps(const XMLCh* const styleStr, borderProps_t& props);

	/** convert color spec like #24fe2a to a COLORREF value needed by WinAPI */
	bool colorStringToColorRef(const XMLCh *const chars, COLORREF& color);


} /* namespace fop_if */

#endif /* FOPIFBORDERTOOLS_H */