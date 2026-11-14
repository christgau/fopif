# FopIfTools

Windows tools for viewing and printing Apache FOP Intermediate Format (IF) documents.

The repository contains a native Windows (Win32) viewer and a DLL that renders IF files to a printer device context.
Rendering is implemented with GDI and MSXML 6.0.

## Features

- Open an IF file in the viewer, either from the File menu or as a command-line argument.
- Navigate pages and scroll, zoom, or rotate the page.
- Print an IF document from the viewer.
- Use the DLL from another Windows application to print an IF document.

## Requirements

- Windows 11
- Visual Studio 2022 (v143 toolset) and a Windows SDK
- C++20 support

## Build

Open `FopIfTools.sln` in Visual Studio and build the `Debug|Win32` or `Release|Win32` solution configuration.
From a Visual Studio Developer Command Prompt, you can also build with:

```powershell
msbuild FopIfTools.sln /p:Configuration=Release /p:Platform=Win32
```

The solution builds two projects:

- Viewer - the interactive IF document viewer.
- DLL - the `fopif` printing library.

## Viewer

Run `FopIfViewer.exe` and open an IF file with **File → Open**, or pass a file path on the command line:

```
FopIfViewer.exe path\to\document.if
```

The viewer supports page navigation, zooming, rotation, scrolling, printing, and optional file monitoring/reload.

## DLL

The DLL exports a Unicode and ANSI print function, plus a function for setting the base directory used to resolve relative image paths.
The declarations are in `dll/fopif.h`.

```cpp
#include "fopif.h"

fopIfSetImageBaseDir(L"C:\\documents");
const long pageCount = fopIfPrintFileW(L"C:\\documents\\document.if", printerHdc);
if (pageCount < 0) {
    // Printing failed.
}
```

`printerHdc` must be a valid printer device context.
The print functions return the number of pages rendered, or `-1` on failure.
The caller is responsible for setting up and managing the printer job.

## Notes

- For DLL printing, relative image paths are resolved against the directory set by `fopIfSetImageBaseDir`.
- This project targets Windows and uses the Windows GDI, COM, and MSXML 6.0 APIs.
