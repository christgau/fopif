#pragma once

class FopIfImageRenderer
{
public:
	FopIfImageRenderer(void);
	~FopIfImageRenderer(void);

	/* load an image from the given filname and renders it to the DC */
	static bool drawImage(LPWSTR filename, HDC drawDC, LPRECT drawRect);
};
