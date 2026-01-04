#include <targetver.h>

#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <tchar.h>
#include <commdlg.h>

#include <stdlib.h>

#include <filesystem>
#include <format>

#include "FopIfViewer.h"
#include "FopIfRenderer.h"

constexpr size_t MAX_LOADSTRING = 100;

/* global variables */
HINSTANCE hInst;
struct {
	fopif::Renderer* renderer = nullptr;
	// current page index
	int currentPage = 0;
	// zoom factor in milli-units (1000 = 1.0)
	unsigned milliScale = 1000;
	// rotation in multiples of 90 degrees
	unsigned short rotation = 0;
	// Manual shift of the viewport origin
	POINT originShift = { 0, 0 };
	// current page pixel size
	POINT pagePixelSize = { 0, 0 };
	// main window handle and client rect
	HWND hMainWnd = NULL;
	RECT clientRect = { 0, 0 };
} g_state;


void PerformZoom(HWND hWnd);
static void PerformZoom(HWND hWnd, bool zoomIn);
static void UpdateVisualPagePixelSize();

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK AboutDlgMain(HWND, UINT, WPARAM, LPARAM);


int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
					 _In_opt_ HINSTANCE hPrevInstance,
					 _In_ LPWSTR    lpCmdLine,
					 _In_ int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	WCHAR szTitle[MAX_LOADSTRING];
	WCHAR szWindowClass[MAX_LOADSTRING];

	LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadStringW(hInstance, IDC_FOPIFVIEWER, szWindowClass, MAX_LOADSTRING);

	WNDCLASSEXW wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_FOPIFVIEWER));
	wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_3DFACE + 1);
	wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_FOPIFVIEWER);
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

	RegisterClassExW(&wcex);

	// Initialize global renderer
	if (FAILED(CoInitializeEx(NULL, COINIT_MULTITHREADED))) {
		return 1;
	}

	g_state.renderer = new fopif::Renderer();
	g_state.renderer->setFileSource(_T("F:\\temp\\example.if"));

	g_state.hMainWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_HSCROLL,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);
	if (!g_state.hMainWnd) {
		return FALSE;
	}

	SetCurrentPage(0);

	ShowWindow(g_state.hMainWnd, nCmdShow);
	UpdateWindow(g_state.hMainWnd);

	const HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_FOPIFVIEWER));

	MSG msg;
	while (GetMessage(&msg, nullptr, 0, 0)) {
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg)) {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	delete g_state.renderer;
	CoUninitialize();

	return (int) msg.wParam;
}


static void UpdateVisualPagePixelSize()
{
	POINT pageSize = g_state.renderer->getPageSize(g_state.currentPage);
	g_state.pagePixelSize.x = static_cast<LONG>(pageSize.x * (g_state.milliScale / 1000.0f));
	g_state.pagePixelSize.y = static_cast<LONG>(pageSize.y * (g_state.milliScale / 1000.0f));

	if (g_state.rotation % 2 == 1) {
		std::swap(g_state.pagePixelSize.x, g_state.pagePixelSize.y);
	}

	const HDC dc = GetDC(g_state.hMainWnd);

	SetMapMode(dc, MM_HIMETRIC);
	LPtoDP(dc, &g_state.pagePixelSize, 1);

	g_state.pagePixelSize.x = std::abs(g_state.pagePixelSize.x);
	g_state.pagePixelSize.y = std::abs(g_state.pagePixelSize.y);
}

static void PerformZoom(HWND hWnd, bool zoomIn)
{
	if (zoomIn) {
		if (g_state.milliScale < 32000) {
			g_state.milliScale *= 2;
		}
	} else {
		if (g_state.milliScale > 1000) {
			g_state.milliScale /= 2;
		} else if (g_state.milliScale > 100) {
			g_state.milliScale -= 100;
		} else {
			return;
		}
	}

	UpdateVisualPagePixelSize();
	RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_COMMAND:
		{
			const int wmId = LOWORD(wParam);
			switch (wmId) {
			case IDM_ABOUT:
				DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, AboutDlgMain);
				break;
			case IDM_FILE_OPEN:
				{
					WCHAR szFile[MAX_PATH] = L"";

					OPENFILENAMEW ofn{};
					ofn.lStructSize = sizeof(ofn);
					ofn.hwndOwner = hWnd;
					ofn.hInstance = hInst;
					ofn.lpstrFilter = L"Intermediate Files\0*.if\0All Files\0*.*\0\0";
					ofn.lpstrFile = szFile;
					ofn.nMaxFile = MAX_PATH;
					ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
					ofn.lpstrTitle = L"Open file";

					if (GetOpenFileNameW(&ofn)) {
						g_state.renderer->setFileSource(szFile);
						std::filesystem::path filePath(szFile);
						std::wstring baseFileName(filePath.filename());
						std::wstring title = std::format(_T("{} / {} pages"), baseFileName, g_state.renderer->getPageCount());
						SetWindowTextW(hWnd, title.c_str());
					}
				}
				break;
			case IDM_EXIT:
				DestroyWindow(hWnd);
				break;
			case IDM_VIEW_ZOOM_RESET:
				g_state.milliScale = 1000;
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_VIEW_ZOOM_IN:
				PerformZoom(hWnd, true);
				break;
			case IDM_VIEW_ZOOM_OUT:
				PerformZoom(hWnd, false);
				break;
			case IDM_VIEW_ROTATE_RIGHT:
				g_state.rotation = (g_state.rotation + 1) % 4;
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_VIEW_ROTATE_LEFT:
				g_state.rotation = (g_state.rotation + 4 - 1) % 4;
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
/*
			case IDM_PAN_LEFT:
				g_state.originShift.x -= 10; // pixel
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_PAN_RIGHT:
				g_state.originShift.x += 10; // pixel
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_PAN_UP:
				g_state.originShift.y -= 10; // pixel
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_PAN_DOWN:
				g_state.originShift.y += 10; // pixel
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
*/
			default:
				return DefWindowProc(hWnd, message, wParam, lParam);
			}
		}
		break;
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);

			POINT pageSize = g_state.renderer->getPageSize(g_state.currentPage);
			RECT renderRect = { 0, 0, pageSize.x, pageSize.y };
			XFORM zoom{	.eM11 = g_state.milliScale / 1000.0f, .eM22 = g_state.milliScale / 1000.0f };    

			SetGraphicsMode(hdc, GM_ADVANCED);
			SetMapMode(hdc, MM_HIMETRIC);
			
			if (!SetWorldTransform(hdc, &zoom)) {
				throw std::runtime_error("Could not set world transform");
			}

			POINT viewPortOriginOffset = { 0, 0 };

			if (g_state.rotation > 0) {
				XFORM rotate = { 0 };

				// The eM11, eM12, eM21, and eM22 members of XFORM specify respectively, the 
				// cosine, sine, negative sine, and cosine of the angle of rotation.
				if (g_state.rotation == 1) {
					rotate.eM12 = 1.0f;
					rotate.eM21 = -1.0f;
					viewPortOriginOffset.x = -renderRect.right;
					viewPortOriginOffset.y = 0;
				} else if (g_state.rotation == 2) {
					rotate.eM11 = -1.0f;
					rotate.eM22 = -1.0f;
					viewPortOriginOffset.x = -renderRect.right;
					viewPortOriginOffset.y = +renderRect.bottom;
				} else if (g_state.rotation == 3) {
					rotate.eM12 = -1.0f;
					rotate.eM21 = 1.0f;
					viewPortOriginOffset.x = 0;
					viewPortOriginOffset.y = renderRect.bottom;
				}

				if (!ModifyWorldTransform(hdc, &rotate, MWT_LEFTMULTIPLY)) {
					throw std::runtime_error("Could not modify world transform");
				}
			}

			// convert world transform from logical (1/100 mm) to device units (pixels)
			LPtoDP(hdc, &viewPortOriginOffset, 1);

			// center page if dimension fits into view, operate in device units (pixels) from here on
			if (g_state.clientRect.right > g_state.pagePixelSize.x) {
				viewPortOriginOffset.x += (g_state.clientRect.right - g_state.pagePixelSize.x) / 2;
			}

			if (g_state.clientRect.bottom > g_state.pagePixelSize.y) {
				viewPortOriginOffset.y += (g_state.clientRect.bottom - g_state.pagePixelSize.y) / 2;
			}

			if (!SetViewportOrgEx(hdc, viewPortOriginOffset.x, viewPortOriginOffset.y, NULL)) {
				throw std::runtime_error("Could not set viewport origin");
			}
			Rectangle(hdc, renderRect.left, renderRect.top, renderRect.right, -renderRect.bottom);

			g_state.renderer->renderPage(g_state.currentPage, hdc);

			/* draw coordinate marker */
			SetBkMode(hdc, TRANSPARENT);
			SelectObject(hdc, GetStockObject(DC_PEN));
			SetDCPenColor(hdc, RGB(255, 0, 0));
			MoveToEx(hdc, -2 * 72, 0, NULL); LineTo(hdc, 2 * 72, 0);
			SetDCPenColor(hdc, RGB(0, 0, 255));
			MoveToEx(hdc, 0, -2 * 72, NULL); LineTo(hdc, 0, 2 * 72);
			SetDCPenColor(hdc, RGB(0, 255, 0));
			SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
			Ellipse(hdc, -72, 72, 72, -72);

			EndPaint(hWnd, &ps);
		}
		break;
	case WM_MOUSEWHEEL:
		if (GET_KEYSTATE_WPARAM(wParam) == MK_CONTROL) {
			const SHORT delta = GET_WHEEL_DELTA_WPARAM(wParam);
			PerformZoom(hWnd, delta > 0);
		}
		break;
	case WM_SIZE:
		GetClientRect(hWnd, &g_state.clientRect);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

INT_PTR CALLBACK AboutDlgMain(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
	UNREFERENCED_PARAMETER(lParam);
	switch (message) {
	case WM_INITDIALOG:
		return (INT_PTR)TRUE;

	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
			EndDialog(hDlg, LOWORD(wParam));
			return (INT_PTR)TRUE;
		}
		break;
	}
	return (INT_PTR)FALSE;
}
