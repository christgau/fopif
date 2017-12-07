#pragma once

#include <windows.h>

#include "FopIfRenderer.h"
#include "FopIfGuiErrorHandler.h"

class CFopIfPrintToolDoc : public CDocument
{
protected: // Nur aus Serialisierung erstellen
	CFopIfPrintToolDoc();
	DECLARE_DYNCREATE(CFopIfPrintToolDoc)

private:
	FopIfRenderer* renderer;
	FopIfGuiErrorHandler* errorHandler;

// Überschreibungen
public:
	virtual BOOL OnNewDocument();
	virtual void Serialize(CArchive& ar);

	/* get the renderer */
	FopIfRenderer* getRenderer() { return this->renderer; }

// Implementierung
public:
	virtual ~CFopIfPrintToolDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// Generierte Funktionen für die Meldungstabellen
protected:
	DECLARE_MESSAGE_MAP()
};


