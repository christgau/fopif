// FopIfPrintToolView.cpp : Implementierung der Klasse CFopIfPrintToolView
//

#include "stdafx.h"
#include "Shlwapi.h"
#include "DebugTools.h"

#include "FopIfPrintTool.h"
#include "FopIfPrintToolDoc.h"
#include "FopIfPrintToolView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/* callback definition */
void CALLBACK WaitForFileCallback(PVOID lpParameter, BOOLEAN timerFired)
{
	if (!timerFired)
	{
		((CFopIfPrintToolView*) lpParameter)->onDocFileChanged();
	}
}


// CFopIfPrintToolView

IMPLEMENT_DYNCREATE(CFopIfPrintToolView, CView)

BEGIN_MESSAGE_MAP(CFopIfPrintToolView, CView)
	// Standarddruckbefehle
	ON_COMMAND(ID_FILE_PRINT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, &CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, &CView::OnFilePrintPreview)
	ON_COMMAND(ID_RECORD_FIRST, &CFopIfPrintToolView::gotoFirstPage)
	ON_COMMAND(ID_RECORD_PREV, &CFopIfPrintToolView::gotoPrevPage)
	ON_COMMAND(ID_RECORD_NEXT, &CFopIfPrintToolView::gotoNextPage)
	ON_COMMAND(ID_RECORD_LAST, &CFopIfPrintToolView::gotoLastPage)
	ON_COMMAND(ID_FILE_UPDATE, &CFopIfPrintToolView::onFileReload)
	ON_WM_ERASEBKGND()
	ON_WM_MOUSEWHEEL()
END_MESSAGE_MAP()

// CFopIfPrintToolView-Erstellung/Zerstörung

CFopIfPrintToolView::CFopIfPrintToolView()
{
	changeHandle = INVALID_HANDLE_VALUE;
	waitHandle = INVALID_HANDLE_VALUE;
	pageBuffer = NULL;
}

CFopIfPrintToolView::~CFopIfPrintToolView()
{
	if (this->waitHandle != INVALID_HANDLE_VALUE)
		UnregisterWait(this->waitHandle);

	if (this->changeHandle != INVALID_HANDLE_VALUE)
		CloseHandle(this->changeHandle);

	CleanupView();
}

void CFopIfPrintToolView::CleanupView()
{
	if (pageBuffer) {
		for (int i = 0; i < renderer->getPageCount(); i++)
			if (pageBuffer[i] != NULL)
				DeleteEnhMetaFile(pageBuffer[i]);

		free(pageBuffer);
		pageBuffer = NULL;
	}
}

void CFopIfPrintToolView::getDocumentTime(LPFILETIME time)
{
	CStringW filename(this->GetDocument()->GetPathName());

	HANDLE file = CreateFile(
		filename.GetBuffer(), 
		GENERIC_READ, 
		FILE_SHARE_DELETE | FILE_SHARE_READ | FILE_SHARE_WRITE, 
		NULL, 
		OPEN_EXISTING, 
		FILE_ATTRIBUTE_NORMAL, 
		NULL);

	if (file != INVALID_HANDLE_VALUE)
	{
		GetFileTime(file, NULL, NULL, time);
		CloseHandle(file);
	}
}

void CFopIfPrintToolView::gotoFirstPage()
{
	currentDisplayPage = 1;	
	RedrawWindow();
}

void CFopIfPrintToolView::gotoPrevPage()
{
	if (currentDisplayPage > 1) 
	{
		currentDisplayPage--;
		RedrawWindow();
	}
}

void CFopIfPrintToolView::gotoNextPage()
{
	if (currentDisplayPage < renderer->getPageCount()) 
	{
		currentDisplayPage++;
		RedrawWindow();
	}
}

void CFopIfPrintToolView::gotoLastPage()
{
	currentDisplayPage = renderer->getPageCount();
	RedrawWindow();
}

BOOL CFopIfPrintToolView::PreCreateWindow(CREATESTRUCT& cs)
{
	return CView::PreCreateWindow(cs);
}

void CFopIfPrintToolView::ResetView()
{
	this->currentDisplayPage = 1;

	/* init page cache */
	this->pageBuffer = (HENHMETAFILE*) malloc(sizeof(HENHMETAFILE) * 
		this->renderer->getPageCount());
	for (int i = 0; i < this->renderer->getPageCount(); i++)
		this->pageBuffer[i] = NULL;
}

// CFopIfPrintToolView-Zeichnung

void CFopIfPrintToolView::OnDraw(CDC* pDC)
{
	CFopIfPrintToolDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	if (!pDoc)
		return;

	/* check the render target */
	if (pDC->IsPrinting()  && !isPrintPreview) 
	{
		/* the content is freshly rendered onto the printer DC */
		this->renderer->renderPage(currentRenderPage, pDC->m_hDC);
	} else 	
	{
		int pageIndex = currentRenderPage - 1;

		RECT pageRect, dstRect = currentRenderRect;
		POINT pageSize = this->renderer->getPageSize(currentRenderPage);

		pageRect.left = 0;
		pageRect.top = 0;
		pageRect.right = pageSize.x;
		pageRect.bottom = pageSize.y;

		if (!isPrintPreview && pageSize.x > 0 && pageSize.y > 0) 
		{
			RECT r;
			pDC->GetClipBox(&r);

			int rWidth = currentRenderRect.right - currentRenderRect.left;
			int rHeight = currentRenderRect.bottom - currentRenderRect.top;

			double scaleX = (rWidth) * 1.0 / pageSize.x;
			double scaleY = (rHeight) * 1.0 / pageSize.y;
			double scale = scaleX > scaleY ? scaleY : scaleX;

			dstRect.right = (LONG) (pageRect.right * scale);
			dstRect.bottom = (LONG) (pageRect.bottom * scale);

			OffsetRect(&dstRect, (rWidth - dstRect.right) >> 1, 0);

			PatBlt(pDC->m_hDC, dstRect.left, dstRect.top, dstRect.right - dstRect.left, dstRect.bottom - dstRect.top, WHITENESS);
			FrameRect(pDC->m_hDC, &dstRect, (HBRUSH) GetStockObject(BLACK_BRUSH));
		}

		/* render cached instance into the buffer (cache) if not 
		 * present already */
		if (pageBuffer[pageIndex] == NULL) {

			HDC mfDC = CreateEnhMetaFile(pDC->m_hDC, NULL, &pageRect, NULL);
			this->renderer->renderPage(currentRenderPage, mfDC);
			pageBuffer[pageIndex] = CloseEnhMetaFile(mfDC);
		} 

		PlayEnhMetaFile(pDC->m_hDC, pageBuffer[pageIndex], &dstRect);
	}
}


// CFopIfPrintToolView drucken
void CFopIfPrintToolView::OnPrepareDC(CDC* pDC, CPrintInfo* pInfo)
{
	if (pDC->IsPrinting()) {
		isPrintPreview = pInfo->m_bPreview == TRUE;
		currentRenderPage = pInfo->m_nCurPage;
		currentRenderRect = pInfo->m_rectDraw;
	} else {
		isPrintPreview = false;
		currentRenderPage = currentDisplayPage;
		this->GetClientRect(&currentRenderRect);
	}
}



BOOL CFopIfPrintToolView::OnPreparePrinting(CPrintInfo* pInfo)
{
	pInfo->SetMaxPage(this->renderer->getPageCount());

	// Standardvorbereitung
	BOOL retval = DoPreparePrinting(pInfo);

	pInfo->SetMaxPage(pInfo->GetToPage());

	return retval;
}

void CFopIfPrintToolView::OnBeginPrinting(CDC* /*pDC*/, CPrintInfo* pInfo)
{
	// TODO: Zusätzliche Initialisierung vor dem Drucken hier einfügen
}

void CFopIfPrintToolView::OnEndPrinting(CDC* /*pDC*/, CPrintInfo* /*pInfo*/)
{
	// TODO: Bereinigung nach dem Drucken einfügen
}


void CFopIfPrintToolView::onDocFileChanged()
{
	FILETIME newWriteTime;
	
	getDocumentTime(&newWriteTime);

	/* check for file change (derived from file time) */
	if (memcmp(&newWriteTime, &lastFileWriteTime, sizeof(newWriteTime)))
	{
		memcpy(&lastFileWriteTime, &newWriteTime, sizeof(newWriteTime));
		this->onFileReload();
	}

	/* wait for next change on file */
	FindNextChangeNotification(this->changeHandle);

	/* reset wait handle */
	ResetEvent(this->waitHandle);
}

void CFopIfPrintToolView::OnInitialUpdate()
{
	CFopIfPrintToolDoc* pDoc = GetDocument();
	this->renderer = pDoc->getRenderer();
	ASSERT(this->renderer);

	ResetView();

	CStringW pszFilePath(pDoc->GetPathName());

	this->changeHandle = INVALID_HANDLE_VALUE;
	this->waitHandle = INVALID_HANDLE_VALUE;

	PathRemoveFileSpec(pszFilePath.GetBuffer());

	this->changeHandle = FindFirstChangeNotification(pszFilePath.GetBuffer(), FALSE, 
		FILE_NOTIFY_CHANGE_LAST_WRITE);

	if (this->changeHandle != INVALID_HANDLE_VALUE)
	{
		getDocumentTime(&(this->lastFileWriteTime));

		if (!RegisterWaitForSingleObject(&(this->waitHandle), this->changeHandle,  
			WaitForFileCallback, this, INFINITE, WT_EXECUTELONGFUNCTION))
		{
			this->waitHandle = INVALID_HANDLE_VALUE;
		}

		//observerThread = AfxBeginThread(FileObserveThreadMain, this, THREAD_PRIORITY_BELOW_NORMAL, 0, 0, NULL)
	} else
		DebugPrintSysErrorMessage(GetLastError());

	return CView::OnInitialUpdate();
}


// CFopIfPrintToolView-Diagnose

#ifdef _DEBUG
void CFopIfPrintToolView::AssertValid() const
{
	CView::AssertValid();
}

void CFopIfPrintToolView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}

CFopIfPrintToolDoc* CFopIfPrintToolView::GetDocument() const // Nicht-Debugversion ist inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CFopIfPrintToolDoc)));
	return (CFopIfPrintToolDoc*)m_pDocument;
}
#endif //_DEBUG


// CFopIfPrintToolView-Meldungshandler
BOOL CFopIfPrintToolView::OnEraseBkgnd(CDC* pDC)
{
      CBrush* pOldBrush = (CBrush*) pDC->SelectStockObject(GRAY_BRUSH);

      CRect rect;
      pDC->GetClipBox(&rect);     
      pDC->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);

      pDC->SelectObject(pOldBrush);

      return FALSE;
}

void CFopIfPrintToolView::updatePageBitmap(void)
{

}

void CFopIfPrintToolView::onFileReload()
{
	CFopIfPrintToolDoc* pDoc = GetDocument();
	CStringW path = pDoc->GetPathName();
	int lastDisplayPage = currentDisplayPage;

	CleanupView();

	renderer->setFileSource(path.GetBuffer());

	ResetView();

	if (currentDisplayPage > renderer->getPageCount())
		currentDisplayPage = renderer->getPageCount();
	else
		currentDisplayPage = lastDisplayPage;

	RedrawWindow();
}
BOOL CFopIfPrintToolView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	// TODO: Fügen Sie hier Ihren Meldungsbehandlungscode ein, und/oder benutzen Sie den Standard.
	// Seite ändern
	if (zDelta > 0)
		gotoPrevPage();
	else
		gotoNextPage();

	return CView::OnMouseWheel(nFlags, zDelta, pt);
}
