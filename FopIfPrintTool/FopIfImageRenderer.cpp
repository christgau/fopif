#include "StdAfx.h"

#include <windows.h>
#include <stdlib.h>

#include "FopIfImageRenderer.h"

#include "FreeImage.h"
#include "FreeImagePlus.h"

FopIfImageRenderer::FopIfImageRenderer(void)
{
}

FopIfImageRenderer::~FopIfImageRenderer(void)
{
}

bool FopIfImageRenderer::drawImage(LPWSTR filename, HDC drawDC, LPRECT drawRect)
{
	fipImage img;

	OutputDebugStringW(filename);
	if (!img.loadU(filename))
		return false;

/*	if (!img.rescale((WORD) abs(drawRect->right - drawRect->left), 
		(WORD) abs(drawRect->bottom - drawRect->top), FILTER_LANCZOS3))
		return false;*/

	BYTE* b_bmBits;
	HBITMAP h_bmp;
	BITMAPINFO *biInfo = img.getInfo();

	h_bmp = CreateDIBSection(NULL, biInfo, DIB_RGB_COLORS, (void**)&b_bmBits, NULL, 0);

	if (h_bmp != NULL) 
	{
		HDC bmpDC = CreateCompatibleDC(drawDC);
		if (bmpDC != NULL) 
		{
			img.flipVertical();
			CopyMemory(b_bmBits, FreeImage_GetBits(img), img.getScanWidth() * img.getHeight());

			HBITMAP hbmpOld = (HBITMAP)SelectObject(bmpDC, h_bmp);
			
/*			BitBlt(drawDC, drawRect->left, drawRect->bottom, abs(drawRect->right - drawRect->left), 
				abs(drawRect->bottom - drawRect->top), bmpDC, 0, 0, SRCCOPY);
*/
			StretchBlt(drawDC, drawRect->left, drawRect->bottom, abs(
				drawRect->right - drawRect->left), abs(drawRect->bottom - 
				drawRect->top), bmpDC, 0, 0, img.getWidth(), img.getHeight(),
				SRCCOPY);

			SelectObject(bmpDC, hbmpOld);
			DeleteDC(bmpDC);
		}
		DeleteObject(h_bmp);
	}


	return true;
}