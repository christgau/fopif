#pragma once

#include <string>
#include <filesystem>

#include <wincodec.h>

namespace fopif
{

class ImageRenderer
{
public:
	ImageRenderer();
	~ImageRenderer();

	/* load an image from the given filname and renders it to the DC */
	void drawImage(const std::filesystem::path &filename, HDC drawDC, RECT drawRect);

private:
	IWICImagingFactory* m_pIWICFactory;
};

} // namespace fopif