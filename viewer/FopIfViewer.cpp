#include <targetver.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <windows.h>
#include <tchar.h>
#include <unknwn.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <Uxtheme.h>
#include <vsstyle.h>

#include <stdlib.h>

#include <algorithm>
#include <array>
#include <cassert>
#include <exception>
#include <filesystem>
#include <format>
#include <memory>
#include <mutex>
#include <vector>

#include "FopIfViewer.h"
#include "FopIfRenderer.h"

constexpr size_t MAX_LOADSTRING = 100;
constexpr UINT WM_APP_PRINT_FINISHED = WM_APP + 1;

/* global variables */
HINSTANCE hInst;
struct {
	// The renderer is shared between main thread and print thread
	fopif::Renderer* renderer = nullptr;
	std::mutex rendererMutex;
	HANDLE printThread = INVALID_HANDLE_VALUE;
	// current page index
	size_t currentPage = 0;
	// zoom factor in milli-units (1000 = 1.0 = no scaling)
	unsigned milliScale = 1000;
	// Zoom mode
	enum { ZOOMMODE_DEFAULT, ZOOMMODE_FITBEST, ZOOMMODE_FITWIDTH } zoomMode = ZOOMMODE_DEFAULT;
	// rotation in multiples of 90 degrees
	unsigned short rotation = 0;
	// Scroll position of the viewport origin
	POINT originScroll = { 0, 0 };
	// Maximum scroll position
	POINT scrollMax = { 0, 0 };
	// Page pixel sizes
	POINT pagePixelSize = { 0, 0 };
	POINT unscaledPagePixelSize = { 0, 0 };
	// main window handle and client rect
	HWND hMainWnd = NULL;
	RECT clientRect = { 0, 0 };
	WCHAR appTitle[MAX_LOADSTRING];
	// Page render cache
	std::vector<HENHMETAFILE> pageRenderCache;
	// Filename of the opened file
	std::filesystem::path fileName;
	// Flags
	bool monitorFile = false;
	bool showPageInfo = true;
	HTHEME hPageInfoTheme = 0;
	RECT pageInfoRect = { 0, 0, 0, 0 };
	// Members for file change notification
	HANDLE hFileMonitorChange = INVALID_HANDLE_VALUE;
	HANDLE hFileMonitorWait = INVALID_HANDLE_VALUE;
	FILETIME lastFileWriteTime = { 0 };
} g_state;


static void ApplyZoomMode(const HWND hWnd);
static bool LoadFopIfFile(LPCWSTR lpcwsFilename);
static void SetCurrentPage(size_t pageNumber);
static FILETIME GetFileLastWriteTime(const std::filesystem::path& filepath);
static void CALLBACK OnFileDirectoryChanged(PVOID lpParameter, BOOLEAN timerFired);
static void PerformScroll(const HWND hWnd, const int direction, const WPARAM wParam, LONG& position, const LONG maxPosition);
static bool PerformZoom(HWND hWnd, bool zoomIn);
static void PostProcessZoomChange(HWND hWnd);
static void PrintDocument(HWND hWnd);
static DWORD WINAPI PrintThreadFunction(LPPRINTDLG pd);
static void StartMonitorFile();
static void StopMonitorFile();
static void UpdateScrollbarInfos();
static void UpdateVisualPagePixelSize();
static void UpdateWindowTitle();

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK AboutDlgMain(HWND, UINT, WPARAM, LPARAM);


int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
					 _In_opt_ HINSTANCE hPrevInstance,
					 _In_ LPWSTR    lpCmdLine,
					 _In_ int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

	InitCommonControls();

	WCHAR szWindowClass[MAX_LOADSTRING];

	LoadStringW(hInstance, IDS_APP_TITLE, g_state.appTitle, MAX_LOADSTRING);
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

	try {
		g_state.renderer = new fopif::Renderer();
	} catch (const std::exception&) {
		CoUninitialize();
		return 1;
	}

	g_state.hMainWnd = CreateWindowW(szWindowClass, g_state.appTitle, WS_OVERLAPPEDWINDOW | WS_VSCROLL | WS_HSCROLL,
		CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);
	if (!g_state.hMainWnd) {
		delete g_state.renderer;
		g_state.renderer = nullptr;
		CoUninitialize();
		return FALSE;
	}

	int nArgs = 0;
	LPWSTR* szArglist = CommandLineToArgvW(GetCommandLineW(), &nArgs);
	if (szArglist != nullptr && nArgs > 1) {
		LoadFopIfFile(szArglist[1]);
		SetCurrentPage(0);
	}
	if (szArglist != nullptr) {
		LocalFree(szArglist);
	}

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

static void SetCurrentPage(size_t pageNumber)
{
	if (g_state.renderer->getPageCount() == 0)
		return;

	g_state.currentPage = std::clamp(pageNumber, static_cast<size_t>(0), g_state.renderer->getPageCount() - 1);
	UpdateVisualPagePixelSize();

	if (g_state.pageRenderCache.at(g_state.currentPage) == NULL) {
		// Render page into cache
		const POINT pageSize = g_state.renderer->getPageSize(g_state.currentPage);
		const RECT pageRect = { 0, 0, pageSize.x, pageSize.y };
		const HDC hdcMeta = CreateEnhMetaFileW(NULL, NULL, &pageRect, NULL);
		if (hdcMeta == NULL) {
			OutputDebugString(_T("Could not create enhanced metafile DC for page rendering cache.\n"));
			return;
		}

		std::lock_guard<std::mutex> lock(g_state.rendererMutex);
		g_state.renderer->renderToDC(hdcMeta, std::make_pair(g_state.currentPage, g_state.currentPage));
		const HENHMETAFILE hemf = CloseEnhMetaFile(hdcMeta);
		g_state.pageRenderCache.at(g_state.currentPage) = hemf;
	}

#ifdef _DEBUG
	const POINT pageSize = g_state.renderer->getPageSize(pageNumber);
	OutputDebugString(std::format(_T("Page {}: size {} x {}"), pageNumber, pageSize.x, pageSize.y).c_str());
#endif

	ApplyZoomMode(g_state.hMainWnd);
	UpdateWindowTitle();
}

FILETIME GetFileLastWriteTime(const std::filesystem::path& filepath)
{
	const HANDLE hfile = CreateFile(filepath.c_str(),	GENERIC_READ,
		FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);

	if (hfile == INVALID_HANDLE_VALUE) {
		return FILETIME{ 0 };
	}

	FILETIME retval;
	GetFileTime(hfile, NULL, NULL, &retval);
	CloseHandle(hfile);
	return retval;
}

static void CALLBACK OnFileDirectoryChanged(PVOID lpParameter, BOOLEAN timerFired)
{
	// We don't wait for a timer (waiting for INFINITE)
	if (timerFired)
		return;

	PostMessage(g_state.hMainWnd, WM_COMMAND, IDM_FILE_CHECK_RELOAD, 0);
	FindNextChangeNotification(g_state.hFileMonitorChange);
}

static void UpdateVisualPagePixelSize()
{
	g_state.unscaledPagePixelSize = g_state.renderer->getPageSize(g_state.currentPage);

	if (g_state.rotation % 2 == 1) {
		std::swap(g_state.unscaledPagePixelSize.x, g_state.unscaledPagePixelSize.y);
	}

	const HDC dc = GetDC(g_state.hMainWnd);
	if (dc == nullptr)
		return;

	SetMapMode(dc, MM_HIMETRIC);
	LPtoDP(dc, &g_state.unscaledPagePixelSize, 1);
	ReleaseDC(g_state.hMainWnd, dc);

	g_state.unscaledPagePixelSize.x = std::abs(g_state.unscaledPagePixelSize.x);
	g_state.unscaledPagePixelSize.y = std::abs(g_state.unscaledPagePixelSize.y);

	g_state.pagePixelSize.x = static_cast<LONG>(g_state.unscaledPagePixelSize.x * (g_state.milliScale / 1000.0f));
	g_state.pagePixelSize.y = static_cast<LONG>(g_state.unscaledPagePixelSize.y * (g_state.milliScale / 1000.0f));
}

void UpdateWindowTitle()
{
	std::wstring title = std::format(_T("{} [{}, Page {}/{}, Zoom {:g}%]"),
		g_state.appTitle, g_state.fileName.filename().c_str(),
		g_state.currentPage + 1, g_state.renderer->getPageCount(),
		g_state.milliScale / 10.0f);
	SetWindowTextW(g_state.hMainWnd, title.c_str());
}

static bool PerformZoom(HWND hWnd, bool zoomIn)
{
	constexpr unsigned maxZoomLevel = 32000;
	constexpr std::array<unsigned, 16> defaultZoomLevels = {
		50, 100, 125, 250, 333, 500, 666, 750,
		1000,
		1250, 1500, 2000, 4000, 8000, 16000, maxZoomLevel
	};

	// Search for the nearest default zoom level
	size_t i = 0;
	for (; i < defaultZoomLevels.size() && g_state.milliScale > defaultZoomLevels[i]; ++i);

	const size_t new_i = std::clamp(zoomIn ? i + 1 : (i > 0 ? i - 1 : 0U), static_cast<size_t>(0), defaultZoomLevels.size() - 1);
	if (new_i != i) {
		g_state.milliScale = defaultZoomLevels[new_i];
		g_state.zoomMode = g_state.ZOOMMODE_DEFAULT;
		return true;
	}

	return false;
}

static void ApplyZoomMode(const HWND hWnd)
{
	if (g_state.zoomMode == g_state.ZOOMMODE_FITWIDTH) {
		// fit width
		g_state.milliScale = static_cast<unsigned>(
			((g_state.clientRect.right - g_state.clientRect.left) * 1000L) / g_state.unscaledPagePixelSize.x);

		PostProcessZoomChange(hWnd);
	} else if (g_state.zoomMode == g_state.ZOOMMODE_FITBEST) {
		if (g_state.pagePixelSize.x > g_state.pagePixelSize.y) {
			// fit width
			g_state.milliScale = static_cast<unsigned>(
				((g_state.clientRect.right - g_state.clientRect.left) * 1000L) / g_state.unscaledPagePixelSize.x);
		}
		else {
			// fit height
			g_state.milliScale = static_cast<unsigned>(
				((g_state.clientRect.bottom - g_state.clientRect.top) * 1000L) / g_state.unscaledPagePixelSize.y);
		}

		PostProcessZoomChange(hWnd);
	} else {
		PostProcessZoomChange(hWnd);
	}
}

static void PostProcessZoomChange(HWND hWnd)
{
	UpdateVisualPagePixelSize();
	UpdateScrollbarInfos();
	UpdateWindowTitle();
	RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
}

static void PrintDocument(HWND hWnd)
{
	if (g_state.printThread != INVALID_HANDLE_VALUE) {
		MessageBox(hWnd, _T("A print job is already in progress."), _T("Print"), MB_OK | MB_ICONWARNING);
		return;
	}

	auto pd = std::make_unique<PRINTDLG>();
	ZeroMemory(pd.get(), sizeof(*pd));
	pd->lStructSize = sizeof(*pd);
	pd->Flags = PD_RETURNDC | PD_HIDEPRINTTOFILE | PD_NOSELECTION;
	pd->nMinPage = pd->nFromPage = 1;
	pd->nMaxPage = pd->nToPage = static_cast<WORD>(g_state.renderer->getPageCount());

	if (PrintDlg(pd.get())) {
		// Use Win32 function here, C++ threading results in abort during StartDoc
		LPPRINTDLG printDialog = pd.release();
		const HANDLE printThread = CreateThread(NULL, 0,
			(LPTHREAD_START_ROUTINE)PrintThreadFunction,
			printDialog,
			0, NULL);

		if (printThread == nullptr) {
			pd.reset(printDialog);
			DeleteDC(pd->hDC);
			throw std::runtime_error("Could not create print thread");
		}

		g_state.printThread = printThread;
	}
}

void StartMonitorFile()
{
	if (!g_state.monitorFile)
		return;

	assert(g_state.hFileMonitorChange == INVALID_HANDLE_VALUE);
	g_state.hFileMonitorChange = FindFirstChangeNotification(
		std::filesystem::path(g_state.fileName).parent_path().c_str(),
		FALSE, FILE_NOTIFY_CHANGE_LAST_WRITE);

	if (g_state.hFileMonitorChange == INVALID_HANDLE_VALUE)
		throw std::runtime_error("Could not start file change notification");

	g_state.lastFileWriteTime = GetFileLastWriteTime(g_state.fileName);
	if (!RegisterWaitForSingleObject(
		&g_state.hFileMonitorWait,
		g_state.hFileMonitorChange,
		OnFileDirectoryChanged,
		NULL,
		INFINITE,
		WT_EXECUTELONGFUNCTION))
		throw std::runtime_error("Could not register wait for file change notification");
}

void StopMonitorFile()
{
	if (g_state.hFileMonitorChange != INVALID_HANDLE_VALUE) {
		if (g_state.hFileMonitorWait != INVALID_HANDLE_VALUE) {
			if (!UnregisterWait(g_state.hFileMonitorWait))
				throw std::runtime_error("Could not unregister wait for file change notification");
			g_state.hFileMonitorWait = INVALID_HANDLE_VALUE;
		}

		if (!FindCloseChangeNotification(g_state.hFileMonitorChange))
			throw std::runtime_error("Could not stop file change notification");

		g_state.hFileMonitorChange = INVALID_HANDLE_VALUE;
	}
}

static void UpdateScrollbarInfos()
{
	g_state.scrollMax.x = std::max(g_state.pagePixelSize.x - std::abs(g_state.clientRect.right - g_state.clientRect.left), 0L);
	g_state.originScroll.x = std::min(g_state.originScroll.x, g_state.scrollMax.x);
	SCROLLINFO hsi{
		.cbSize = sizeof(SCROLLINFO),
		.fMask = SIF_RANGE | SIF_PAGE | SIF_POS,
		.nMin = 0,
		.nMax = g_state.pagePixelSize.x,
		.nPage = static_cast<UINT>(std::abs(g_state.clientRect.right - g_state.clientRect.left)),
		.nPos = g_state.originScroll.x,
	};
	SetScrollInfo(g_state.hMainWnd, SB_HORZ, &hsi, TRUE);

	g_state.scrollMax.y = std::max(g_state.pagePixelSize.y - std::abs(g_state.clientRect.bottom - g_state.clientRect.top), 0L);
	g_state.originScroll.y = std::min(g_state.originScroll.y, g_state.scrollMax.y);
	SCROLLINFO vsi {
		.cbSize = sizeof(SCROLLINFO),
		.fMask = SIF_RANGE | SIF_PAGE | SIF_POS,
		.nMin = 0,
		.nMax = g_state.pagePixelSize.y,
		.nPage = static_cast<UINT>(std::abs(g_state.clientRect.bottom - g_state.clientRect.top)),
		.nPos = g_state.originScroll.y,
	};
	SetScrollInfo(g_state.hMainWnd, SB_VERT, &vsi, TRUE);
}

static void PerformScroll(const HWND hWnd, const int direction, const WPARAM wParam, LONG& position, const LONG maxPosition)
{
	SCROLLINFO si;
	ZeroMemory(&si, sizeof(SCROLLINFO));
	si.cbSize = sizeof(SCROLLINFO);
	si.fMask = SIF_ALL;

	if (!GetScrollInfo(hWnd, direction, &si))
		return;

	LONG newPos = position;
	switch (LOWORD(wParam)) {
		case SB_LINEUP: // equals SB_LINELEFT
			newPos -= std::max(static_cast<LONG>(si.nPage) / 10L, 10L);
			break;
		case SB_LINEDOWN: // equals SB_LINERIGHT
			newPos += std::max(static_cast<LONG>(si.nPage) / 10L, 10L);
			break;
		case SB_PAGEUP: // equals SB_PAGELEFT
			newPos -= si.nPage;
			break;
		case SB_PAGEDOWN: // equals SB_PAGERIGHT
			newPos += si.nPage;
			break;
		case SB_THUMBTRACK:
		case SB_THUMBPOSITION:
			newPos = si.nTrackPos;
			break;
		case SB_TOP: // equals SB_LEFT
			newPos = si.nMin;
			break;
		case SB_BOTTOM: // equals SB_RIGHT
			newPos = si.nMax;
			break;
	}

	newPos = std::clamp(newPos, 0L, maxPosition);
	if (newPos == position)
		return;

	LONG delta = newPos - position;
	position = newPos;
	const int scrollX = direction == SB_HORZ ? -delta : 0;
	const int scrollY = direction == SB_VERT ? -delta : 0;

	HRGN updateRegion = CreateRectRgn(0, 0, 0, 0);
	if (updateRegion == NULL) {
		throw std::runtime_error("Could not create update region for scrolling");
	}

	if (ScrollWindowEx(hWnd, scrollX, scrollY, NULL, NULL, updateRegion, NULL, SW_INVALIDATE | SW_ERASE) == ERROR) {
		DeleteObject(updateRegion);
		throw std::runtime_error("ScrollWindowEx failed");
	}

	/* Combine default and scrolled position of the page info rect and invalidate 
	   those two rects along with the region affected by the scrolling */
	RECT scrolledInfoRect = g_state.pageInfoRect;
	OffsetRect(&scrolledInfoRect, scrollX, scrollY);
	const HRGN infoRegion = CreateRectRgnIndirect(&g_state.pageInfoRect);
	const HRGN scrolledInfoRegion = CreateRectRgnIndirect(&scrolledInfoRect);

	if (infoRegion == NULL || scrolledInfoRegion == NULL ||
		CombineRgn(updateRegion, updateRegion, infoRegion, RGN_OR) == ERROR ||
		CombineRgn(updateRegion, updateRegion, scrolledInfoRegion, RGN_OR) == ERROR) {
		updateRegion = NULL;
	}

	if (infoRegion != NULL) DeleteObject(infoRegion);
	if (scrolledInfoRegion) DeleteObject(scrolledInfoRegion);

	RedrawWindow(hWnd, NULL, updateRegion, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
	if (updateRegion != NULL) {
		DeleteObject(updateRegion);
	}

	si.fMask = SIF_POS;
	si.nPos = position;
	SetScrollInfo(hWnd, direction, &si, TRUE);
}

static bool LoadFopIfFile(LPCWSTR lpcwsFilename)
{
	try {
		StopMonitorFile();

		// Clear render cache
		for (const HENHMETAFILE &hemf: g_state.pageRenderCache) {
			DeleteEnhMetaFile(hemf);
		}
		g_state.pageRenderCache.clear();

		// Load new file
		g_state.fileName = lpcwsFilename;
		g_state.renderer->setFileSource(g_state.fileName);

		for (size_t i = 0; i < g_state.renderer->getPageCount(); ++i) {
			g_state.pageRenderCache.push_back(NULL);
		}

		StartMonitorFile();

		UINT docMenuItemState = (g_state.renderer->getPageCount() > 0 ? MF_ENABLED : MF_GRAYED);;
		// Menuitems in File menu
		EnableMenuItem(GetMenu(g_state.hMainWnd), IDM_FILE_PRINT, MF_BYCOMMAND | docMenuItemState);
		EnableMenuItem(GetMenu(g_state.hMainWnd), IDM_FILE_WATCH, MF_BYCOMMAND | docMenuItemState);
		EnableMenuItem(GetMenu(g_state.hMainWnd), IDM_FILE_RELOAD, MF_BYCOMMAND | docMenuItemState);
		// View and Page menus
		EnableMenuItem(GetMenu(g_state.hMainWnd), 1, MF_BYPOSITION | docMenuItemState);
		EnableMenuItem(GetMenu(g_state.hMainWnd), 2, MF_BYPOSITION | docMenuItemState);
	} catch (const std::exception& ex) {
		g_state.fileName.clear();
		MessageBoxA(g_state.hMainWnd, ex.what(), "Error loading FOP IF file", MB_ICONERROR | MB_OK);
		return false;
	}

	return true;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message) {
	case WM_CREATE:
		g_state.hPageInfoTheme = OpenThemeData(hWnd, _T("Tooltip"));
		if (!g_state.hPageInfoTheme) {
			throw std::runtime_error("Could not open theme data");
		}
		break;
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
						LoadFopIfFile(szFile);
						SetCurrentPage(0);
					}
				}
				break;
			case IDM_FILE_WATCH:
				g_state.monitorFile = !g_state.monitorFile;
				CheckMenuItem(GetMenu(hWnd), IDM_FILE_WATCH,
					g_state.monitorFile ? MF_CHECKED : MF_UNCHECKED);
				if (g_state.monitorFile) {
					StartMonitorFile();
				} else {
					StopMonitorFile();
				}
				break;
			case IDM_FILE_CHECK_RELOAD:
				{
					const FILETIME currentWriteTime = GetFileLastWriteTime(g_state.fileName);
					if (CompareFileTime(&currentWriteTime, &g_state.lastFileWriteTime) != 0) {
						g_state.lastFileWriteTime = currentWriteTime;
						PostMessage(hWnd, WM_COMMAND, IDM_FILE_RELOAD, 0);
					}
				}
				break;
			case IDM_FILE_RELOAD:
				LoadFopIfFile(g_state.fileName.c_str());
				SetCurrentPage(g_state.currentPage);
				break;
			case IDM_FILE_PRINT:
				PrintDocument(hWnd);
				break;
			case IDM_EXIT:
				DestroyWindow(hWnd);
				break;
			// Zoom
			case IDM_VIEW_ZOOM_RESET:
				g_state.zoomMode = g_state.ZOOMMODE_DEFAULT;
				g_state.milliScale = 1000;
				PostProcessZoomChange(hWnd);
				break;
			case IDM_VIEW_ZOOM_IN:
				g_state.zoomMode = g_state.ZOOMMODE_DEFAULT;
				if (PerformZoom(hWnd, true)) PostProcessZoomChange(hWnd);
				break;
			case IDM_VIEW_ZOOM_OUT:
				g_state.zoomMode = g_state.ZOOMMODE_DEFAULT;
				if (PerformZoom(hWnd, false)) PostProcessZoomChange(hWnd);
				break;
			case IDM_VIEW_ZOOM_FITBEST:
				g_state.zoomMode = g_state.ZOOMMODE_FITBEST;
				ApplyZoomMode(hWnd);
				break;
			case IDM_VIEW_ZOOM_FITWIDTH:
				g_state.zoomMode = g_state.ZOOMMODE_FITWIDTH;
				ApplyZoomMode(hWnd);
				break;
			// Rotation
			case IDM_VIEW_ROTATE_RIGHT:
				g_state.rotation = (g_state.rotation + 1) % 4;
				UpdateVisualPagePixelSize();
				UpdateScrollbarInfos();
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			case IDM_VIEW_ROTATE_LEFT:
				g_state.rotation = (g_state.rotation + 4 - 1) % 4;
				UpdateVisualPagePixelSize();
				UpdateScrollbarInfos();
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			// Vertical scrolling
			case IDM_VIEW_SCROLL_UP:
			case IDM_VIEW_SCROLL_DOWN:
				PostMessage(hWnd, WM_VSCROLL, WPARAM(wmId == IDM_VIEW_SCROLL_UP ? SB_LINEUP : SB_LINEDOWN), 0);
				break;
			case IDM_VIEW_SCROLL_PAGE_UP:
			case IDM_VIEW_SCROLL_PAGE_DOWN:
				PostMessage(hWnd, WM_VSCROLL, WPARAM(wmId == IDM_VIEW_SCROLL_PAGE_UP ? SB_PAGEUP : SB_PAGEDOWN), 0);
				break;
			case IDM_VIEW_SCROLL_TOP:
			case IDM_VIEW_SCROLL_BOTTOM:
				PostMessage(hWnd, WM_VSCROLL, WPARAM(wmId == IDM_VIEW_SCROLL_TOP ? SB_TOP : SB_BOTTOM), 0);
				break;
			// Horizontal scrolling
			case IDM_VIEW_SCROLL_LEFT:
			case IDM_VIEW_SCROLL_RIGHT:
				PostMessage(hWnd, WM_HSCROLL, WPARAM(wmId == IDM_VIEW_SCROLL_LEFT ? SB_LINELEFT : SB_LINERIGHT), 0);
				break;
			case IDM_VIEW_PAGEINFO:
				g_state.showPageInfo = !g_state.showPageInfo;
				CheckMenuItem(GetMenu(hWnd), IDM_VIEW_PAGEINFO, g_state.showPageInfo ? MF_CHECKED : MF_UNCHECKED);
				UpdateScrollbarInfos();
				RedrawWindow(hWnd, NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
				break;
			// Paging
			case IDM_PAGE_FIRST:
				if (g_state.currentPage != 0)
					SetCurrentPage(0);
				break;
			case IDM_PAGE_LAST:
				if (g_state.currentPage != g_state.renderer->getPageCount() - 1)
					SetCurrentPage(g_state.renderer->getPageCount() - 1);
				break;
			case IDM_PAGE_NEXT:
				if (g_state.currentPage != g_state.renderer->getPageCount() - 1)
					SetCurrentPage(g_state.currentPage + 1);
				break;
			case IDM_PAGE_PREVIOUS:
				if (g_state.currentPage != 0)
					SetCurrentPage(g_state.currentPage - 1);
				break;
			default:
				return DefWindowProc(hWnd, message, wParam, lParam);
			}
		}
		break;
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC hdc = BeginPaint(hWnd, &ps);
			const auto endPaint = [hWnd](PAINTSTRUCT* paintState) { EndPaint(hWnd, paintState); };
			std::unique_ptr<PAINTSTRUCT, decltype(endPaint)> paintGuard(&ps, endPaint);

			try {
				if (g_state.renderer == nullptr || g_state.renderer->getPageCount() == 0) {
					break;
				}

				POINT pageSize = g_state.renderer->getPageSize(g_state.currentPage);
				RECT renderRect = { 0, 0, pageSize.x, pageSize.y };
				XFORM zoom{	.eM11 = g_state.milliScale / 1000.0f, .eM22 = g_state.milliScale / 1000.0f };

				SaveDC(hdc);

				SetGraphicsMode(hdc, GM_ADVANCED);
				SetMapMode(hdc, MM_HIMETRIC);

				if (!SetWorldTransform(hdc, &zoom)) {
					throw std::runtime_error("Could not set world transform");
				}

				POINT viewPortOriginOffset = { 0, -renderRect.bottom };

				if (g_state.rotation > 0) {
					XFORM rotate = { 0 };

					// The eM11, eM12, eM21, and eM22 members of XFORM specify respectively, the
					// cosine, sine, negative sine, and cosine of the angle of rotation.
					if (g_state.rotation == 3) {
						// 90 degrees right
						rotate.eM12 = 1.0f;
						rotate.eM21 = -1.0f;
						viewPortOriginOffset.x = -renderRect.right;
						viewPortOriginOffset.y = -renderRect.bottom;
					} else if (g_state.rotation == 2) {
						// 180 degrees
						rotate.eM11 = -1.0f;
						rotate.eM22 = -1.0f;
						viewPortOriginOffset.x = -renderRect.right;
						viewPortOriginOffset.y = 0;
					} else if (g_state.rotation == 1) {
						// 270 degrees
						rotate.eM12 = -1.0f;
						rotate.eM21 = 1.0f;
						viewPortOriginOffset.x = 0;
						viewPortOriginOffset.y = 0;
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

				// apply scroll offset
				viewPortOriginOffset.x -= g_state.originScroll.x;
				viewPortOriginOffset.y -= g_state.originScroll.y;

				if (!SetViewportOrgEx(hdc, viewPortOriginOffset.x, viewPortOriginOffset.y, NULL)) {
					throw std::runtime_error("Could not set viewport origin");
				}
				Rectangle(hdc, renderRect.left, renderRect.top, renderRect.right, renderRect.bottom);

				// Note that not using the render cache causes different results of the rendering
				// depending on the zoom level. When rendering to the cache (EMF) the content rect
				// is based on the input page size
				constexpr bool useRenderCache = true;
				if (useRenderCache) {
					// Render cached page content (move page rectangle to origin = top left corner)
					std::swap(renderRect.top, renderRect.bottom);
					OffsetRect(&renderRect, 0, -pageSize.y);
					if (!PlayEnhMetaFile(hdc, g_state.pageRenderCache.at(g_state.currentPage), &renderRect)) {
						throw std::runtime_error("Could not render page from cache");
					}
				} else {
					// For debugging: render directly from renderer each time
					std::lock_guard<std::mutex> lock(g_state.rendererMutex);
					g_state.renderer->renderToDC(hdc, { g_state.currentPage, g_state.currentPage });
				}

				constexpr bool debugDraw = false;
				if (debugDraw) {
					// draw origin marker
					SetBkMode(hdc, TRANSPARENT);
					SelectObject(hdc, GetStockObject(DC_PEN));
					SetDCPenColor(hdc, RGB(255, 0, 0));
					MoveToEx(hdc, -2 * 72, 0, NULL); LineTo(hdc, 2 * 72, 0);
					SetDCPenColor(hdc, RGB(0, 0, 255));
					MoveToEx(hdc, 0, -2 * 72, NULL); LineTo(hdc, 0, 2 * 72);
					SetDCPenColor(hdc, RGB(0, 255, 0));
					SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));
					Ellipse(hdc, -72, 72, 72, -72);

					// draw axes
					SetDCPenColor(hdc, RGB(255, 0, 255));
					MoveToEx(hdc, 0, 0, NULL); LineTo(hdc, 2000, 0);
					TextOut(hdc, 2000, 0, _T("x"), 1);
					SetDCPenColor(hdc, RGB(255, 0, 0));
					MoveToEx(hdc, 0, 0, NULL); LineTo(hdc, 0, 2000);
					TextOut(hdc, 0, 2000, _T("y"), 1);
				}

				// Render page info in bottom left corner of client rect
				RestoreDC(hdc, -1);
				if (g_state.showPageInfo) {
					GetClientRect(hWnd, &g_state.pageInfoRect);

					const fopif::PageInfo pi = g_state.renderer->getPageInfo(g_state.currentPage);
					std::wstring pageInfo(std::format(_T("  Page {} ({}), {} x {} mm, {}  "),
						pi.name, pi.index, pi.width / 100, pi.height / 100, pi.page_master
					));

					RECT infoTextRect = g_state.pageInfoRect;
					DTTOPTS dttopts = { .dwSize = sizeof(dttopts), .dwFlags = DTT_CALCRECT };
					HRESULT hr = DrawThemeTextEx(g_state.hPageInfoTheme, hdc, TTP_STANDARD, TTSS_NORMAL, pageInfo.c_str(), -1,
						DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT, &infoTextRect, &dttopts);
					if (FAILED(hr)) {
						throw std::runtime_error(std::format("HR: 0x{:08x}", hr));
					}

					g_state.pageInfoRect.right = infoTextRect.right;
					g_state.pageInfoRect.top = g_state.pageInfoRect.bottom - (infoTextRect.bottom - infoTextRect.top) / 2 * 3;
					DrawThemeBackgroundEx(g_state.hPageInfoTheme, hdc, TTP_STANDARD, TTSS_NORMAL, &g_state.pageInfoRect, 0);
					DrawThemeText(g_state.hPageInfoTheme, hdc, TTP_STANDARD, TTSS_NORMAL, pageInfo.c_str(), -1,
						DT_SINGLELINE | DT_NOPREFIX | DT_VCENTER | DT_CENTER, 0, &g_state.pageInfoRect);
				}

			} catch (const std::exception& ex) {
				OutputDebugStringA(ex.what());
			} catch (...) {
				OutputDebugStringW(L"Unhandled exception while painting window.\n");
			}

			EndPaint(hWnd, &ps);
		}
		break;
	case WM_THEMECHANGED:
		CloseThemeData(g_state.hPageInfoTheme);
		g_state.hPageInfoTheme = OpenThemeData(hWnd, _T("Tooltip"));
		break;
	case WM_MOUSEWHEEL:
		{
			const SHORT delta = GET_WHEEL_DELTA_WPARAM(wParam);
		
			if (GetKeyState(VK_MENU) < 0) {
				SetCurrentPage(g_state.currentPage + (delta > 0 ? -1 : 1));
			} else if (GET_KEYSTATE_WPARAM(wParam) == MK_CONTROL) {
				PerformZoom(hWnd, delta > 0);
				PostProcessZoomChange(hWnd);
			} else if (GET_KEYSTATE_WPARAM(wParam) == MK_SHIFT) {
				PostMessage(hWnd, WM_HSCROLL, WPARAM(delta > 0 ? SB_LINELEFT : SB_LINERIGHT), 0);
			} else if (GET_KEYSTATE_WPARAM(wParam) == 0) {
				PostMessage(hWnd, WM_VSCROLL, WPARAM(delta > 0 ? SB_LINEUP : SB_LINEDOWN), 0);
			}
		}
		break;
	case WM_HSCROLL:
		PerformScroll(hWnd, SB_HORZ, wParam, g_state.originScroll.x, g_state.scrollMax.x);
		break;
	case WM_VSCROLL:
		PerformScroll(hWnd, SB_VERT, wParam, g_state.originScroll.y, g_state.scrollMax.y);
		break;
	case WM_SIZE:
		GetClientRect(hWnd, &g_state.clientRect);
		UpdateScrollbarInfos();
		return 0;
	case WM_APP_PRINT_FINISHED:
		if (g_state.printThread != INVALID_HANDLE_VALUE) {
			CloseHandle(g_state.printThread);
			g_state.printThread = INVALID_HANDLE_VALUE;
		}
		if (wParam != EXIT_SUCCESS)
			MessageBox(hWnd, _T("The print job failed."), _T("Print"), MB_OK | MB_ICONERROR);
		break;
	case WM_DESTROY:
		CloseThemeData(g_state.hPageInfoTheme);
		if (g_state.printThread != INVALID_HANDLE_VALUE) {
			WaitForSingleObject(g_state.printThread, INFINITE);
			CloseHandle(g_state.printThread);
			g_state.printThread = INVALID_HANDLE_VALUE;
		}
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

static DWORD WINAPI PrintThreadFunction(LPPRINTDLG pd)
{
	std::unique_ptr<PRINTDLG> pdOwner(pd);
	HDC hdcPrinter = pd->hDC;
	DWORD result = EXIT_FAILURE;
	bool documentStarted = false;

	try {
		const std::filesystem::path filename(g_state.fileName.filename());
		DOCINFO di{
			.cbSize = sizeof(DOCINFO),
			.lpszDocName = filename.c_str(),
			.lpszOutput = nullptr,
			.lpszDatatype = nullptr,
			.fwType = 0
		};

		if (StartDoc(hdcPrinter, &di) <= 0) {
			throw std::runtime_error("Could not start printer document.");
		}

		documentStarted = true;
		{
			std::lock_guard<std::mutex> lock(g_state.rendererMutex);
			g_state.renderer->renderToDC(hdcPrinter, std::make_pair(pd->nFromPage - 1, pd->nToPage - 1));
		}
		if (EndDoc(hdcPrinter) <= 0) {
			throw std::runtime_error("Could not finish printer document.");
		}

		documentStarted = false;
		result = EXIT_SUCCESS;
	} catch (...) {
		if (documentStarted)
			AbortDoc(hdcPrinter);
	}

	if (hdcPrinter != nullptr && !DeleteDC(hdcPrinter))
		result = EXIT_FAILURE;

	PostMessage(g_state.hMainWnd, WM_APP_PRINT_FINISHED, result, 0);
	return result;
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
