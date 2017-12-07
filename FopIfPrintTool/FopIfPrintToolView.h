#pragma once

#include "FopIfRenderer.h"


class CFopIfPrintToolView : public CView
{
public:
	/* page navigation */
	void gotoFirstPage();
	void gotoPrevPage();
	void gotoNextPage();
	void gotoLastPage();

protected: // Nur aus Serialisierung erstellen
	CFopIfPrintToolView();
	DECLARE_DYNCREATE(CFopIfPrintToolView)

	/* this function is called when the viewed file has been changed */
	void onDocFileChanged();

private:
	/* get the last write time of the displayed document */
	void getDocumentTime(LPFILETIME time);

	FopIfRenderer* renderer;

	/* index of the page that should be rendered */
	int currentRenderPage;

	/* index if the page that should be displayed on screen */
	int currentDisplayPage;

	/* rectangle where the current render page should be rendered in */
	RECT currentRenderRect;

	/* a metafile array for prerendered page content (preview only) */
	HENHMETAFILE* pageBuffer;

	/* flags that indicates if the document is previewed (for usage in OnDraw) */
	bool isPrintPreview;

	/* variables for monitoring file changes */
	HANDLE changeHandle;
	HANDLE waitHandle;
	FILETIME lastFileWriteTime;


// Attribute
public:
	CFopIfPrintToolDoc* GetDocument() const;

// Vorgänge
public:

// Überschreibungen
public:
	virtual void OnDraw(CDC* pDC);  // Überschrieben, um diese Ansicht darzustellen
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
protected:
	virtual BOOL OnPreparePrinting(CPrintInfo* pInfo);
	virtual void OnBeginPrinting(CDC* pDC, CPrintInfo* pInfo);
	virtual void OnEndPrinting(CDC* pDC, CPrintInfo* pInfo);

	virtual void OnPrepareDC(CDC* pDC, CPrintInfo* pInfo = NULL);
	virtual void OnInitialUpdate();

	virtual void ResetView();
	virtual void CleanupView();

// Implementierung
public:
	virtual ~CFopIfPrintToolView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:

// Generierte Funktionen für die Meldungstabellen
protected:
	DECLARE_MESSAGE_MAP()
public:
	afx_msg BOOL OnEraseBkgnd(CDC* pDC);
protected:
	virtual void updatePageBitmap(void);
public:
	afx_msg void onFileReload();
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
};

#ifndef _DEBUG  // Debugversion in FopIfPrintToolView.cpp
inline CFopIfPrintToolDoc* CFopIfPrintToolView::GetDocument() const
   { return reinterpret_cast<CFopIfPrintToolDoc*>(m_pDocument); }
#endif

