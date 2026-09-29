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
	constexpr bool scaleImages = false;
	constexpr bool renderDummy = false;

	ImageRenderer::ImageRenderer()
		:
		m_pIWICFactory(nullptr)
	{
		HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&m_pIWICFactory));
		if (FAILED(hr))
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

		if (renderDummy) {
			SaveDC(drawDC);
			SelectObject(drawDC, GetStockObject(LTGRAY_BRUSH));
			SelectObject(drawDC, GetStockObject(DC_PEN));
			SetDCPenColor(drawDC, RGB(0x7f, 0x7f, 0x7f));
			Rectangle(drawDC, drawRect.left, drawRect.top, drawRect.right, drawRect.bottom);
			SelectObject(drawDC, GetStockObject(DEVICE_DEFAULT_FONT));
			DrawText(drawDC, (std::to_wstring(std::abs(drawRect.right - drawRect.left)) + _T(" x ") + 
				std::to_wstring(std::abs(drawRect.bottom - drawRect.top))).c_str(),	-1,
				&drawRect, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
			RestoreDC(drawDC, -1);
			return;
		}

		hr = m_pIWICFactory->CreateDecoderFromFilename(
			filename.c_str(), nullptr, GENERIC_READ,
			WICDecodeMetadataCacheOnLoad, &decoder);

		if (FAILED(hr)) {
#ifdef _DEBUG
			if (SaveDC(drawDC))	{
				SelectObject(drawDC, GetStockObject(DEVICE_DEFAULT_FONT));
				RECT r = drawRect;
				auto msg = _T("Could not load image");
				const int textHeight = std::abs(DrawText(drawDC, msg, -1, &r, DT_CENTER | DT_NOPREFIX | DT_CALCRECT));

				SelectObject(drawDC, (HBRUSH)GetStockObject(BLACK_PEN));
				Rectangle(drawDC, drawRect.left, drawRect.top, drawRect.right, drawRect.bottom);
				drawRect.top = drawRect.top - std::abs(drawRect.bottom - drawRect.top) / 2 + textHeight / 2;
				drawRect.bottom = drawRect.top - textHeight;
				
				std::swap(drawRect.top, drawRect.bottom);
				SetTextAlign(drawDC, TA_BOTTOM);
				DrawText(drawDC, msg, -1, &drawRect, DT_VCENTER | DT_CENTER | DT_NOPREFIX);
				RestoreDC(drawDC, -1);
			}
#endif
			return;
			//throw std::runtime_error("Could not load image from file: " + filename.string());
		}

		IWICBitmapFrameDecode* frame = NULL;
		if (FAILED(decoder->GetFrame(0, &frame))) {
			decoder->Release();
			throw std::runtime_error("Could not get image frame");
		}

		IWICBitmapSource* originalBitmapSource;
		hr = frame->QueryInterface(IID_PPV_ARGS(&originalBitmapSource));
		if (FAILED(hr)) {
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not get bitmap source from image frame");
		}

		IWICBitmapScaler* scaler = NULL;
		if (scaleImages) {
			/* scale image if necessary */
			hr = m_pIWICFactory->CreateBitmapScaler(&scaler);
			if (FAILED(hr)) {
				originalBitmapSource->Release();
				frame->Release();
				decoder->Release();
				throw std::runtime_error("Could not create bitmap scaler");
			}

			hr = scaler->Initialize(
				originalBitmapSource,
				static_cast<UINT>(std::abs(drawRect.right - drawRect.left)),
				static_cast<UINT>(std::abs(drawRect.bottom - drawRect.top)),
				WICBitmapInterpolationModeFant);
			if (FAILED(hr)) {
				scaler->Release();
				originalBitmapSource->Release();
				frame->Release();
				decoder->Release();
				throw std::runtime_error("Could not initialize bitmap scaler");
			}
		}

		/* convert to bitmap for GDI */
		IWICFormatConverter* converter = NULL;
		hr = m_pIWICFactory->CreateFormatConverter(&converter);
		if (FAILED(hr) || converter == nullptr) {
			if (scaler) scaler->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not create format converter");
		}

		hr = converter->Initialize(
			scaleImages ? scaler : originalBitmapSource, GUID_WICPixelFormat32bppPBGRA,
			WICBitmapDitherTypeNone, NULL, 0.0,
			WICBitmapPaletteTypeCustom);
		if (FAILED(hr)) {
			if (scaler) scaler->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not initialize format converter");
		}

		IWICBitmapSource* renderBitmapSource = nullptr;
		hr = converter->QueryInterface(IID_PPV_ARGS(&renderBitmapSource));
		if (FAILED(hr)) {
			if (scaler) scaler->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not get converted bitmap source");
		}

		UINT width, height;
		if (FAILED(renderBitmapSource->GetSize(&width, &height))) {
			renderBitmapSource->Release();
			if (scaler) scaler->Release();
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
			if (scaler) scaler->Release();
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
			if (scaler) scaler->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not copy image pixels");
		}

		HDC bmpDC = CreateCompatibleDC(drawDC);
		if (bmpDC == nullptr) {
			DeleteObject(h_bmp);
			renderBitmapSource->Release();
			if (scaler) scaler->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not create compatible device context");
		}

		const HGDIOBJ oldObject = SelectObject(bmpDC, h_bmp);
		if (oldObject == nullptr || oldObject == HGDI_ERROR) {
			DeleteDC(bmpDC);
			DeleteObject(h_bmp);
			renderBitmapSource->Release();
			if (scaler) scaler->Release();
			converter->Release();
			originalBitmapSource->Release();
			frame->Release();
			decoder->Release();
			throw std::runtime_error("Could not select image bitmap");
		}

		const HBITMAP old_bmp = static_cast<HBITMAP>(oldObject);
		const BOOL blitSucceeded = StretchBlt(
			drawDC, drawRect.left, drawRect.bottom, std::abs(drawRect.right - drawRect.left), std::abs(drawRect.bottom - drawRect.top),
			bmpDC, 0, 0, width, height, SRCCOPY);

		SelectObject(bmpDC, old_bmp);
		DeleteObject(h_bmp);
		DeleteDC(bmpDC);
		renderBitmapSource->Release();
		if (scaler) {
			scaler->Release();
		}
		converter->Release();
		originalBitmapSource->Release();
		frame->Release();
		decoder->Release();

		if (!blitSucceeded)
			throw std::runtime_error("Could not draw image bitmap");
	}
}
