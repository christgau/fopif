#include "StdAfx.h"

#include <stdlib.h>
#include <stdexcept>

#include <windows.h>
#include <wincodec.h>

#include "FopIfImageRenderer.h"

// See also:
// https://github.com/microsoft/Windows-classic-samples/blob/main/Samples/Win7Samples/multimedia/wic/wicviewergdi/WicViewerGdi.cpp

namespace fopif
{
	ImageRenderer::ImageRenderer()
		:
		m_pIWICFactory(nullptr)
	{
		HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_pIWICFactory));
		if (!SUCCEEDED(hr))
			throw std::runtime_error("Could not create WIC Imaging Factory instance");
	}

	ImageRenderer::~ImageRenderer()
	{
		m_pIWICFactory->Release();
	}

	void ImageRenderer::drawImage(const std::filesystem::path& filename, HDC drawDC, RECT drawRect)
	{
		HRESULT hr = S_OK;
		IWICBitmapDecoder* decoder = NULL;

		hr = m_pIWICFactory->CreateDecoderFromFilename(
			filename.c_str(), nullptr, GENERIC_READ,
			WICDecodeMetadataCacheOnLoad, &decoder);

		if (!SUCCEEDED(hr)) {
			decoder->Release();
			throw std::runtime_error("Could not load image from file: " + filename.string());
		}

		IWICBitmapFrameDecode* frame = NULL;
		if (!SUCCEEDED(decoder->GetFrame(0, &frame))) {
			decoder->Release();
			throw std::runtime_error("Could not get image frame");
		}

		IWICBitmapSource* originalBitmapSource;
		hr = frame->QueryInterface(IID_PPV_ARGS(&originalBitmapSource));
		if (!SUCCEEDED(hr)) {
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not get bitmap source from image frame");
		}

		/* convert to bitmap for GDI */
		IWICFormatConverter* converter = NULL;
		m_pIWICFactory->CreateFormatConverter(&converter);
		if (!SUCCEEDED(hr)) {
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not create format converter");
		}

		converter->Initialize(
			originalBitmapSource, GUID_WICPixelFormat32bppPBGRA,
			WICBitmapDitherTypeNone, NULL, 0.0,
			WICBitmapPaletteTypeCustom);

		IWICBitmapSource* renderBitmapSource;
		hr = converter->QueryInterface(IID_PPV_ARGS(&renderBitmapSource));
		if (!SUCCEEDED(hr)) {
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not get converted bitmap source");
		}

		UINT width, height;
		if (!SUCCEEDED(renderBitmapSource->GetSize(&width, &height))) {
			renderBitmapSource->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not get image size");
		}

		BITMAPINFO bminfo = { .bmiHeader = {
				.biSize = sizeof(BITMAPINFOHEADER),
				.biWidth = static_cast<LONG>(width),
				.biHeight = static_cast<LONG>(height),
				.biPlanes = 1,
				.biBitCount = 32,
				.biCompression = BI_RGB,
				.biSizeImage = 0,
			},
			.bmiColors = { 0 }
		};

		void* pvImageBits = NULL;
		HBITMAP h_bmp = CreateDIBSection(drawDC, &bminfo, DIB_RGB_COLORS, &pvImageBits, NULL, 0);
		if (h_bmp == NULL) {
			renderBitmapSource->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not create DIB section");
		}

		hr = renderBitmapSource->CopyPixels(nullptr, width * sizeof(RGBQUAD), width * height * sizeof(RGBQUAD), static_cast<BYTE*>(pvImageBits));
		if (FAILED(hr)) {
			DeleteObject(h_bmp);
			renderBitmapSource->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not copy image pixels");
		}

		HDC bmpDC = CreateCompatibleDC(drawDC);
		HBITMAP old_bmp = static_cast<HBITMAP>(SelectObject(bmpDC, h_bmp));
		StretchBlt(
			drawDC, drawRect.left, drawRect.bottom, std::abs(drawRect.right - drawRect.left), std::abs(drawRect.bottom - drawRect.top),
			bmpDC, 0, 0, width, height, SRCCOPY);

		DeleteObject(h_bmp);
		SelectObject(bmpDC, old_bmp);
		DeleteDC(bmpDC);

		renderBitmapSource->Release();
		converter->Release();
		originalBitmapSource->Release();
		frame->Release();
		decoder->Release();
	}
}
