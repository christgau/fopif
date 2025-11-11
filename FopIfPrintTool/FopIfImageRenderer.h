#pragma once

#include <string>
#include <filesystem>

class FopIfImageRenderer
{
public:
	/* load an image from the given filname and renders it to the DC */
	static bool drawImage(const std::filesystem::path &filename, HDC drawDC, RECT drawRect);
};
