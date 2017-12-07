// FopIfPrintTool.h : Hauptheaderdatei für die FopIfPrintTool-Anwendung
//
#pragma once

#ifndef __AFXWIN_H__
	#error "\"stdafx.h\" vor dieser Datei für PCH einschließen"
#endif

#include "resource.h"       // Hauptsymbole


// CFopIfPrintToolApp:
// Siehe FopIfPrintTool.cpp für die Implementierung dieser Klasse
//

class CFopIfPrintToolApp : public CWinApp
{
public:
	CFopIfPrintToolApp();


// Überschreibungen
public:
	virtual BOOL InitInstance();
	virtual int ExitInstance();


// Implementierung
	afx_msg void OnAppAbout();
	DECLARE_MESSAGE_MAP()
};

extern CFopIfPrintToolApp theApp;