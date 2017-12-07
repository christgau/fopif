// FopIfPrintToolDoc.cpp : Implementierung der Klasse CFopIfPrintToolDoc
//

#include "stdafx.h"
#include "FopIfPrintTool.h"
#include "FopIfPrintToolDoc.h"

#include <xercesc/framework/MemBufInputSource.hpp>


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CFopIfPrintToolDoc

IMPLEMENT_DYNCREATE(CFopIfPrintToolDoc, CDocument)

BEGIN_MESSAGE_MAP(CFopIfPrintToolDoc, CDocument)
END_MESSAGE_MAP()


// CFopIfPrintToolDoc-Erstellung/Zerstörung

CFopIfPrintToolDoc::CFopIfPrintToolDoc()
{
	renderer = new FopIfRenderer();
	errorHandler = new FopIfGuiErrorHandler();
	renderer->setErrorHandler(this->errorHandler);
}

CFopIfPrintToolDoc::~CFopIfPrintToolDoc()
{
	delete this->renderer;
	delete this->errorHandler;
}

BOOL CFopIfPrintToolDoc::OnNewDocument()
{
	/* no documents are created by fopifviewer */
	return FALSE;
}


// CFopIfPrintToolDoc-Serialisierung

void CFopIfPrintToolDoc::Serialize(CArchive& ar)
{
	/* Loading Document */
	if (!ar.IsStoring()) {
		CStringW pszFileName(ar.GetFile()->GetFilePath());

		this->renderer->setFileSource(pszFileName.GetBuffer());
	}
}

// CFopIfPrintToolDoc-Diagnose

#ifdef _DEBUG
void CFopIfPrintToolDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CFopIfPrintToolDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG


// CFopIfPrintToolDoc-Befehle
