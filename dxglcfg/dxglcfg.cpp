// DXGL
// Copyright (C) 2011-2027 William Feely
// Portions copyright (C) 2018 Syahmi Azhar

// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.

// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA

#define _WIN32_WINNT 0x0601
#define _CRT_SECURE_NO_WARNINGS
#if _MSC_VER >= 1400
#define _CRTDBG_MAP_ALLOC
#endif
#include <stdlib.h>
#include <crtdbg.h>
#include <windows.h>
#include <windowsx.h>
#include <HtmlHelp.h>
#include <CommCtrl.h>
#include <string.h>
#include <tchar.h>
#include <stdio.h>
#include <float.h>
#include <math.h>
#include <io.h>
#include <Uxtheme.h>
#include <ShlObj.h>
#include "include/vsstyle.h"
#include "resource.h"
#include "../cfgmgr/LibSha256.h"
#include "../cfgmgr/cfgmgr.h"
#include <gl/GL.h>
#include "../ddraw/include/GL/glext.h"
#include "dxgltest.h"
#include "common.h"
#include "../common/version.h"
#include "MultiDD.h"
#include "tests.h"

#pragma warning(disable: 4996)

#ifndef SHGFI_ADDOVERLAYS
#define SHGFI_ADDOVERLAYS 0x000000020
#endif //SHGFI_ADDOVERLAYS

#ifndef BCM_SETSHIELD
#define BCM_SETSHIELD 0x160C
#endif

#ifndef TMT_TEXTCOLOR
#define TMT_TEXTCOLOR 3803
#endif

#ifndef WM_DPICHANGED
#define WM_DPICHANGED 0x02E0
#endif

#ifndef WM_DPICHANGED_AFTERPARENT
#define WM_DPICHANGED_AFTERPARENT 0x02E3
#endif

#ifndef WM_COPYGLOBALDATA
#define WM_COPYGLOBALDATA 0x0049
#endif

CFGDATA cfgdata;
DXGLCFG currcfg;
DWORD lastdark;
DWORD lastdpi;
static HINSTANCE hinstance;
const char *extensions_string = NULL;
OSVERSIONINFO osver;
TCHAR hlppath[MAX_PATH+16];
static HMODULE hUser32 = NULL;
HMODULE uxtheme = NULL;
HMODULE dwmapi = NULL;
HMODULE ntdll = NULL;
char* (__cdecl *_wine_get_version)() = NULL;
HMODULE dxglcfgdll = NULL;
HTHEME hThemeDisplay = NULL;
BOOL(WINAPI *__TrackMouseEvent)(LPTRACKMOUSEEVENT lpEventTrack) = NULL;
HTHEME(WINAPI *_OpenThemeData)(HWND hwnd, LPCWSTR pszClassList) = NULL;
HRESULT(WINAPI *_CloseThemeData)(HTHEME hTheme) = NULL;
HTHEME WINAPI _OpenThemeDataStub(HWND hwnd, LPCWSTR psxClassList) { return NULL; }
HRESULT WINAPI _CloseThemeDataStub(HTHEME hTheme) { return S_OK; }
HRESULT(WINAPI *_DrawThemeBackground)(HTHEME hTheme, HDC hdc, int iPartID,
	int iStateID, const RECT *pRect, const RECT *pClipRect) = NULL;
HRESULT(WINAPI *_EnableThemeDialogTexture)(HWND hwnd, DWORD dwFlags) = NULL;
HRESULT(WINAPI *_SetWindowTheme)(HWND hWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList) = NULL;
HRESULT WINAPI _SetWindowThemeStub(HWND hWnd, LPCWSTR pszSubAppName, LPCWSTR pszSubIdList) { return S_OK; }
HRESULT(WINAPI *_GetThemeColor)(HTHEME hTheme, int iPartId, int iStateId, int iPropId, COLORREF *pColor) = NULL;
HRESULT WINAPI _GetThemeColorStub(HTHEME hTheme, int iPartId, int iStateId, int iPropId, COLORREF *pColor) { return E_FAIL; }
static BOOL ExtraModes_Dropdown = FALSE;
static BOOL ColorDepth_Dropdown = FALSE;
HWND hDialog = NULL;
static BOOL EditInterlock = FALSE;
static DWORD hackstabitem = 0xFFFFFFFF;
static BOOL createdialoglock = FALSE;
static int corecount;
#ifdef _M_X64
static const TCHAR installdir[] = _T("InstallDir_x64");
static const TCHAR regglobal[] = _T("Global_x64");
static const TCHAR profilespath[] = _T("Software\\DXGL\\Profiles_x64");
static const TCHAR profilespath2[] = _T("Software\\DXGL\\Profiles_x64\\");
static const TCHAR dxglcfgname[] = _T("DXGL Config (x64)");
#else
static const TCHAR installdir[] = _T("InstallDir");
static const TCHAR regglobal[] = _T("Global");
static const TCHAR profilespath[] = _T("Software\\DXGL\\Profiles");
static const TCHAR profilespath2[] = _T("Software\\DXGL\\Profiles\\");
static const TCHAR dxglcfgname[] = _T("DXGL Config");
#endif
HWND hTab;
HWND hTabs[9];

UINT(WINAPI *_GetDpiForWindow)(HWND hwnd) = NULL;
RECT dlgrect;

int comlevel;

static const TCHAR clsid_ddraw[] = _T("Software\\Classes\\CLSID\\{D7B70EE0-4340-11CF-B063-0020AFC2CD35}");
static const TCHAR clsid_ddraw7[] = _T("Software\\Classes\\CLSID\\{3C305196-50DB-11D3-9CFE-00C04FD930C5}");
static const TCHAR clsid_ddrawclipper[] = _T("Software\\Classes\\CLSID\\{593817A0-7DB3-11CF-A2DE-00AA00B93356}");
static const TCHAR inprocserver32[] = _T("\\InprocServer32");
static const TCHAR threadingmodel[] = _T("ThreadingModel");

static void AddFile(LPTSTR filename, HWND hWnd);
static UINT DropFilePathLength = 0;
static LPTSTR DropFilePath = NULL;
static FORMATETC formatdescription;

#ifndef MSGFLT_ADD
#define MSGFLT_ADD 1
#endif

BOOL(WINAPI *_ChangeWindowMessageFilter)(UINT message, DWORD dwFlag) = NULL;
BOOL(WINAPI *_ChangeWindowMessageFilterEx)(HWND hwnd, UINT message, DWORD action, void *pChangeFilterStruct) = NULL;

IDropTarget *DropTarget = NULL;

class DXGLCfgDropTarget : public IDropTarget {
private:
	LONG refcount;
	HWND hwnd;
	UINT dragcount;
	IDropTargetHelper *DropTargetHelper;
	IDataObject *DropTargetDataObject;
	void CheckDrag(IDataObject *pDataObject);
public:
	DXGLCfgDropTarget(HWND hWnd);
	STDMETHODIMP QueryInterface(REFIID iid, void **ppvObject);
	STDMETHODIMP_(ULONG) AddRef();
	STDMETHODIMP_(ULONG) Release();
	STDMETHODIMP DragEnter(IDataObject *pDataObject, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
	STDMETHODIMP DragOver(DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
	STDMETHODIMP DragLeave();
	STDMETHODIMP Drop(IDataObject *pDataObject, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect);
};

static DWORD elevation = 0;

#if !defined(NTDDI_VERSION) || (NTDDI_VERSION < 0x06000000)
typedef struct
{
	DWORD type;
	WCHAR szMessage[MAX_PATH];
	WCHAR szInsert[MAX_PATH];
} DROPDESCRIPTION;
#define DROPIMAGE_COPY 1
#define CFSTR_DROPDESCRIPTION _T("DropDescription")
#endif

DXGLCfgDropTarget::DXGLCfgDropTarget(HWND hWnd)
{
	refcount = 1;
	hwnd = hWnd;
	dragcount = 0;
	DropTargetHelper = NULL;
	DropTargetDataObject = NULL;
	CoCreateInstance(CLSID_DragDropHelper, NULL, CLSCTX_INPROC_SERVER,
		IID_IDropTargetHelper, (void**)&DropTargetHelper);
	if (DropTargetHelper)
	{
		formatdescription.cfFormat = RegisterClipboardFormat(CFSTR_DROPDESCRIPTION);
		formatdescription.ptd = NULL;
		formatdescription.dwAspect = DVASPECT_CONTENT;
		formatdescription.lindex = -1;
		formatdescription.tymed = TYMED_HGLOBAL;
	}
}

STDMETHODIMP_(ULONG) DXGLCfgDropTarget::AddRef()
{
	return InterlockedIncrement(&refcount);
}
STDMETHODIMP_(ULONG) DXGLCfgDropTarget::Release()
{
	LONG ret = InterlockedDecrement(&refcount);
	if (ret == 0)
	{
		if (DropTargetHelper)
		{
			DropTargetHelper->Release();
			DropTargetHelper = NULL;
		}
	}
	return ret;
}
STDMETHODIMP DXGLCfgDropTarget::QueryInterface(REFIID iid, void **ppvObject)
{
	if (!this) return E_POINTER;
	if (&iid) return E_INVALIDARG;
	if ((iid == IID_IUnknown) || (iid == IID_IDropTarget))
	{
		this->AddRef();
		*ppvObject = this;
		return S_OK;
	}
	else return E_NOINTERFACE; 
}
void DXGLCfgDropTarget::CheckDrag(IDataObject *pDataObject)
{
	FORMATETC format;
	HDROP hDrop;
	STGMEDIUM medium;
	format.cfFormat = CF_HDROP;
	format.ptd = NULL;
	format.dwAspect = DVASPECT_CONTENT;
	format.lindex = -1;
	format.tymed = TYMED_HGLOBAL;
	if (SUCCEEDED(pDataObject->GetData(&format, &medium)))
	{
		hDrop = (HDROP)GlobalLock(medium.hGlobal);
		if (hDrop)
		{
			dragcount = DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0);
			GlobalUnlock(medium.hGlobal);
		}
	}
}
HRESULT WINAPI DXGLCfgDropTarget::DragEnter(IDataObject *pDataObject, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect)
{
	POINT p;
	this->CheckDrag(pDataObject);
	if (dragcount == 1) *pdwEffect &= DROPEFFECT_COPY;
	else *pdwEffect = DROPEFFECT_NONE;
	if (DropTargetHelper)
	{
		p.x = pt.x;
		p.y = pt.y;
		DropTargetHelper->DragEnter(hDialog, pDataObject, &p, *pdwEffect);
		DropTargetDataObject = pDataObject;
	}
	return S_OK;
}
HRESULT WINAPI DXGLCfgDropTarget::DragOver(DWORD grfKeyState, POINTL pt, DWORD *pdwEffect)
{
	POINT p;
	DROPDESCRIPTION dd;
	DROPDESCRIPTION *pdd;
	HGLOBAL hGlobal;
	STGMEDIUM medium;
	if (dragcount == 1) *pdwEffect &= DROPEFFECT_COPY;
	else *pdwEffect = DROPEFFECT_NONE;
	if (DropTargetHelper)
	{
		ZeroMemory(&dd, sizeof(DROPDESCRIPTION));
		dd.type = DROPIMAGE_COPY;
		wcscpy(dd.szMessage, L"Add profile");
		wcscpy(dd.szInsert, L"");
		hGlobal = GlobalAlloc(GHND, sizeof(DROPDESCRIPTION));
		if (hGlobal)
		{
			pdd = (DROPDESCRIPTION*)GlobalLock(hGlobal);
			if (pdd)
			{
				memcpy(pdd, &dd, sizeof(DROPDESCRIPTION));
				GlobalUnlock(hGlobal);
				ZeroMemory(&medium, sizeof(STGMEDIUM));
				medium.tymed = TYMED_HGLOBAL;
				medium.hGlobal = hGlobal;
				if (SUCCEEDED(DropTargetDataObject->SetData(&formatdescription, &medium, TRUE)))
				{
				}
				else GlobalFree(hGlobal);
			}
		}
		p.x = pt.x;
		p.y = pt.y;
		DropTargetHelper->DragOver(&p, *pdwEffect);
	}
	return S_OK;
}
HRESULT WINAPI DXGLCfgDropTarget::DragLeave()
{
	dragcount = 0;
	if (DropTargetHelper)
	{
		DropTargetHelper->DragLeave();
		DropTargetDataObject = NULL;
	}
	return S_OK;
}

HRESULT WINAPI DXGLCfgDropTarget::Drop(IDataObject *pDataObject, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect)
{
	FORMATETC format;
	HDROP hDrop;
	STGMEDIUM medium;
	UINT pathlength;
	TCHAR *path = NULL;
	POINT p;
	if (!DropFilePath)
	{
		DropFilePath = (LPTSTR)malloc(MAX_PATH*sizeof(TCHAR));
		DropFilePathLength = MAX_PATH;
		if (!DropFilePath) return E_OUTOFMEMORY;
	}
	format.cfFormat = CF_HDROP;
	format.ptd = NULL;
	format.dwAspect = DVASPECT_CONTENT;
	format.lindex = -1;
	format.tymed = TYMED_HGLOBAL;
	if (SUCCEEDED(pDataObject->GetData(&format, &medium)))
	{
		hDrop = (HDROP)GlobalLock(medium.hGlobal);
		if (hDrop)
		{
			pathlength = DragQueryFile(hDrop, 0, NULL, 0);
			if ((pathlength + 1) > DropFilePathLength)
			{
				path = (LPTSTR)realloc(DropFilePath, (pathlength + 1) * sizeof(TCHAR));
				if (!path)
				{
					GlobalUnlock(hDrop);
					return E_OUTOFMEMORY;
				}
				DropFilePath = path;
				DropFilePathLength = pathlength + 1;
			}
			if (pathlength > 0)
			{
				DragQueryFile(hDrop, 0, DropFilePath, pathlength + 1);
				SetForegroundWindow(hDialog);
				SetActiveWindow(hDialog);
				PostMessage(hDialog, WM_APP + 1, 0, 0);
				*pdwEffect = DROPEFFECT_COPY;
			}
			GlobalUnlock(hDrop);
		}
	}
	if (DropTargetHelper)
	{
		p.x = pt.x;
		p.y = pt.y;
		DropTargetHelper->Drop(pDataObject, &p, *pdwEffect);
	}
	return S_OK;
}

// COM levels:
// 0:  Not registered
// 1:  Fully registered
// 2:  Partially registered
// 3:  Custom registered (show warning dialog before changing)

int GetCOMLevel()
{
	HKEY hkey;
	LONG error;
	DWORD regtype = REG_SZ;
	int level = 0;
	int count = 0;
	BOOL foundcustom = FALSE;
	TCHAR regkey[MAX_PATH];
	TCHAR output[512];
	DWORD length = 512*sizeof(TCHAR);
	_tcscpy(regkey, clsid_ddraw);
	_tcscat(regkey, inprocserver32);
	error = RegOpenKeyEx(HKEY_CURRENT_USER, regkey, 0, KEY_READ, &hkey);
	if (!error)
	{
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, NULL, NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if (!error)
		{
			if (!_tcsnicmp(output, _T("ddraw.dll"), 511)) count++;
			else foundcustom = TRUE;
		}
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, _T("ThreadingModel"), NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if (!error)
		{
			if (!_tcsnicmp(output, _T("Both"), 511)) count++;
			else foundcustom = TRUE;
		}
		RegCloseKey(hkey);
	}
	_tcscpy(regkey, clsid_ddraw7);
	_tcscat(regkey, inprocserver32);
	error = RegOpenKeyEx(HKEY_CURRENT_USER, regkey, 0, KEY_READ, &hkey);
	if (!error)
	{
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, NULL, NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if (!error)
		{
			if (!_tcsnicmp(output, _T("ddraw.dll"), 511)) count++;
			else foundcustom = TRUE;
		}
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, _T("ThreadingModel"), NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if(!error)
		{
			if (!_tcsnicmp(output, _T("Both"), 511)) count++;
			else foundcustom = TRUE;
		}
		RegCloseKey(hkey);
	}
	_tcscpy(regkey, clsid_ddrawclipper);
	_tcscat(regkey, inprocserver32);
	error = RegOpenKeyEx(HKEY_CURRENT_USER, regkey, 0, KEY_READ, &hkey);
	if (!error)
	{
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, NULL, NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if (!error)
		{
			if (!_tcsnicmp(output, _T("ddraw.dll"), 511)) count++;
			else foundcustom = TRUE;
		}
		length = 512 * sizeof(TCHAR);
		error = RegQueryValueEx(hkey, _T("ThreadingModel"), NULL, &regtype, (BYTE*)&output, &length);
		output[511] = 0;
		if (!error)
		{
			if (!_tcsnicmp(output, _T("Both"), 511)) count++;
			else foundcustom = TRUE;
		}
		RegCloseKey(hkey);
	}
	if (foundcustom) level = 3;
	else if ((count >= 1) && (count < 6)) level = 2;
	else if (count == 6) level = 1;
	else level = 0;
	return level;
}

int SetCOMLevel(int level)
{
	TCHAR regkey[MAX_PATH];
	HKEY hKey;
	LONG error;
	DWORD length;
	if (level)
	{
		_tcscpy(regkey, clsid_ddraw);
		_tcscat(regkey, inprocserver32);
		error = RegCreateKeyEx(HKEY_CURRENT_USER, regkey, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL);
		if (!error)
		{
			length = 10 * sizeof(TCHAR);
			RegSetValueEx(hKey, NULL, 0, REG_SZ, (BYTE*)_T("ddraw.dll"), length);
			length = 5 * sizeof(TCHAR);
			RegSetValueEx(hKey, threadingmodel, 0, REG_SZ, (BYTE*)_T("Both"), length);
			RegCloseKey(hKey);
		}
		_tcscpy(regkey, clsid_ddraw7);
		_tcscat(regkey, inprocserver32);
		error = RegCreateKeyEx(HKEY_CURRENT_USER, regkey, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL);
		if (!error)
		{
			length = 10 * sizeof(TCHAR);
			RegSetValueEx(hKey, NULL, 0, REG_SZ, (BYTE*)_T("ddraw.dll"), length);
			length = 5 * sizeof(TCHAR);
			RegSetValueEx(hKey, threadingmodel, 0, REG_SZ, (BYTE*)_T("Both"), length);
			RegCloseKey(hKey);
		}
		_tcscpy(regkey, clsid_ddrawclipper);
		_tcscat(regkey, inprocserver32);
		error = RegCreateKeyEx(HKEY_CURRENT_USER, regkey, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL);
		if (!error)
		{
			length = 10 * sizeof(TCHAR);
			RegSetValueEx(hKey, NULL, 0, REG_SZ, (BYTE*)_T("ddraw.dll"), length);
			length = 5 * sizeof(TCHAR);
			RegSetValueEx(hKey, threadingmodel, 0, REG_SZ, (BYTE*)_T("Both"), length);
			RegCloseKey(hKey);
		}
	}
	else
	{
		_tcscpy(regkey, clsid_ddraw);
		_tcscat(regkey, inprocserver32);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
		_tcscpy(regkey, clsid_ddraw);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
		_tcscpy(regkey, clsid_ddraw7);
		_tcscat(regkey, inprocserver32);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
		_tcscpy(regkey, clsid_ddraw7);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
		_tcscpy(regkey, clsid_ddrawclipper);
		_tcscat(regkey, inprocserver32);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
		_tcscpy(regkey, clsid_ddrawclipper);
		RegDeleteKey(HKEY_CURRENT_USER, regkey);
	}
	return level;
}

UINT windowdpi = 0;
static inline int dpiscale(int coord) { return (coord * windowdpi) / 96; }
static UINT GetWindowDPI(HWND hwnd)
{
	HDC hdc;
	int dpi;
	if (!hUser32) hUser32 = GetModuleHandle(_T("User32.dll"));
	if (hUser32)
		_GetDpiForWindow = (UINT(WINAPI*)(HWND))GetProcAddress(hUser32, "GetDpiForWindow");
	if (_GetDpiForWindow) return _GetDpiForWindow(hwnd);
	else
	{
		hdc = GetWindowDC(hwnd);
		dpi = GetDeviceCaps(hdc, LOGPIXELSX);
		ReleaseDC(hwnd, hdc);
		return dpi;
	}
}

extern int(WINAPI *_GetSystemMetricsForDpi)(int nIndex, UINT dpi);
BOOL SystemMetricsDpiLoaded = FALSE;
int WINAPI GetSystemMetricsNoDpi(int nIndex, UINT dpi)
{
	int(WINAPI *functionptr)(int nIndex, UINT dpi);
	if (!SystemMetricsDpiLoaded)
	{
		if (!hUser32) hUser32 = GetModuleHandle(_T("User32.dll"));
		if (hUser32)
		{
			functionptr = (int(WINAPI*)(int, UINT))GetProcAddress(hUser32, "GetSystemMetricsForDpi");
			if (functionptr)
			{
				_GetSystemMetricsForDpi = functionptr;
				SystemMetricsDpiLoaded = TRUE;
				return functionptr(nIndex, dpi);
			}
			else
			{
				SystemMetricsDpiLoaded = TRUE;
				return GetSystemMetrics(nIndex);
			}
		}
	}
	else return GetSystemMetrics(nIndex);
}
int(WINAPI *_GetSystemMetricsForDpi)(int nIndex, UINT dpi) = GetSystemMetricsNoDpi;


// Dark Mode APIs
int(WINAPI *_SetPreferredAppMode)(int mode) = NULL;
void(WINAPI *_FlushMenuThemes)() = NULL;
HRESULT(WINAPI *_DwmSetWindowAttribute)(HWND hwnd, DWORD dwAttribute, LPCVOID pvAttribute, DWORD cbAttribute) = NULL;
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

const COLORREF darkbackground = 0x202020;
const COLORREF darktabbackground = 0x262626;
const COLORREF darktabhot = 0x313131;
const COLORREF darktabborder = 0x525252;
const COLORREF darkhighlight = 0x363636;
const COLORREF darkmodetext = 0xFFFFFF;
HBRUSH hbrDarkBackground = NULL;
HBRUSH hbrDarkTabBackground = NULL;
HBRUSH hbrDarkTabHot = NULL;
HBRUSH hbrDarkTabBorder = NULL;
HPEN hpenDarkTabBorder = NULL;
HBRUSH hbrDarkHighlight = NULL;
BOOL usedarkmode = FALSE;
BOOL tabstripthemed = FALSE;
HTHEME hThemeTabs = NULL;
HTHEME hThemeChecks = NULL;

void MakeButtonDark(HWND hWnd)
{
	if (usedarkmode) _SetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
	else _SetWindowTheme(hWnd, L" ", NULL);
	SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
}

void MakeGroupBoxDark(HWND hWnd)
{
	COLORREF color;
	HRESULT error;
	LONG_PTR style;
	if (usedarkmode)
	{
		if (!hThemeChecks) hThemeChecks = _OpenThemeData(hWnd, L"DarkMode_DarkTheme::Button");
		if (hThemeChecks)
		{
			error = _GetThemeColor(hThemeChecks, BP_CHECKBOX, CBS_CHECKEDNORMAL, TMT_TEXTCOLOR, &color);
			if (FAILED(error) || color == RGB(0, 0, 0))	_SetWindowTheme(hWnd, L"", L"");
			else _SetWindowTheme(hWnd, L"DarkMode_DarkTheme", NULL);
		}
		else _SetWindowTheme(hWnd, L"", L"");
		SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
	}
	else
	{
		_SetWindowTheme(hWnd, L" ", NULL);
		SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
	}
}

void MakeCheckboxDark(HWND hWnd)
{
	COLORREF color;
	HRESULT error;
	LONG_PTR style;
	if (usedarkmode)
	{
		if (!hThemeChecks) hThemeChecks = _OpenThemeData(hWnd, L"DarkMode_DarkTheme::Button");
		if (hThemeChecks)
		{
			error = _GetThemeColor(hThemeChecks, BP_CHECKBOX, CBS_CHECKEDNORMAL, TMT_TEXTCOLOR, &color);
			if (FAILED(error) || color == RGB(0, 0, 0))	_SetWindowTheme(hWnd, L" ", NULL);
			else _SetWindowTheme(hWnd, L"DarkMode_DarkTheme", NULL);
		}
		else _SetWindowTheme(hWnd, L" ", NULL);
		SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
}
	else
	{
		_SetWindowTheme(hWnd, L" ", NULL);
		SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
	}
}

void MakeEditDark(HWND hWnd)
{
	if (usedarkmode) _SetWindowTheme(hWnd, L"DarkMode_CFD", NULL);
	else _SetWindowTheme(hWnd, L" ", NULL);
	SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
}

void MakeTabsDark(HWND hWnd)
{
	COLORREF color;
	HRESULT error;
	if (usedarkmode)
	{
		if(!hThemeTabs) hThemeTabs = _OpenThemeData(hWnd, L"DarkMode_DarkTheme::Tab");
		if (hThemeTabs)
		{
			error = _GetThemeColor(hThemeTabs, TABP_TABITEM, TIS_SELECTED, TMT_TEXTCOLOR, &color);
			if (FAILED(error) || color == RGB(0, 0, 0))
			{
				tabstripthemed = FALSE;
				_SetWindowTheme(hWnd, L"", L"");
			}
			else
			{
				tabstripthemed = TRUE;
				_SetWindowTheme(hWnd, L"DarkMode_DarkTheme", NULL);
			}
		}
		else
		{
			tabstripthemed = FALSE;
			_SetWindowTheme(hWnd, L"", L"");
		}
	}
	else
	{
		tabstripthemed = TRUE;
		_SetWindowTheme(hWnd, L" ", NULL);
	}
	SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
}

int SetDarkMode(HWND hWnd)
{
	HKEY hKeyPersonalize;
	DWORD lightapps;
	DWORD regsize = sizeof(DWORD);
	LONG error;
	LONG_PTR wndstyle;
	if ((osver.dwBuildNumber < 17763) || (osver.dwMajorVersion < 10)) return 0;  // Dark mode Win32 introduced in Win10 v1809
	if (currcfg.DarkMode == 1) usedarkmode = TRUE;
	else if (currcfg.DarkMode == 2) usedarkmode = FALSE;
	else
	{
		// Check for dark mode Registry preference
		error = RegOpenKeyEx(HKEY_CURRENT_USER, _T("Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"), 0,
			KEY_READ, &hKeyPersonalize);
		if (error == ERROR_SUCCESS)
		{
			error = RegQueryValueEx(hKeyPersonalize, _T("AppsUseLightTheme"), NULL, NULL, (LPBYTE)&lightapps, &regsize);
			if (error == ERROR_SUCCESS)
			{
				if (lightapps) usedarkmode = FALSE;
				else usedarkmode = TRUE;
			}
			else usedarkmode = FALSE;
			RegCloseKey(hKeyPersonalize);
		}
		else usedarkmode = FALSE;
	}
	if (_DwmSetWindowAttribute)
	{
		if (osver.dwBuildNumber >= 18985)
			_DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &usedarkmode, sizeof(BOOL));
		else if (osver.dwBuildNumber >= 17763)
			_DwmSetWindowAttribute(hWnd, 19, &usedarkmode, sizeof(BOOL));
	}
	if (!hbrDarkBackground)
	{
		hbrDarkBackground = CreateSolidBrush(darkbackground);
		hbrDarkTabBackground = CreateSolidBrush(darktabbackground);
		hbrDarkTabHot = CreateSolidBrush(darktabhot);
		hbrDarkHighlight = CreateSolidBrush(darkhighlight);
		hbrDarkTabBorder = CreateSolidBrush(darktabborder);
		hpenDarkTabBorder = CreatePen(PS_SOLID, 1, darktabborder);
	}
	if (_SetPreferredAppMode)
	{
		if (usedarkmode) _SetPreferredAppMode(1);
		else _SetPreferredAppMode(0);
	}
	if (_FlushMenuThemes) _FlushMenuThemes();
	_SetWindowTheme(hWnd, L"Explorer", NULL);
	SendMessage(hWnd, WM_THEMECHANGED, 0, 0);
	return 1;
}
void EnableDarkModeForMainDialog(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeButtonDark(GetDlgItem(hDialog, IDOK));
	MakeButtonDark(GetDlgItem(hDialog, IDCANCEL));
	MakeButtonDark(GetDlgItem(hDialog, IDC_APPLY));
	MakeButtonDark(GetDlgItem(hDialog, IDC_ADD));
	MakeButtonDark(GetDlgItem(hDialog, IDC_REMOVE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_RESTOREDEFAULTS));
	MakeEditDark(GetDlgItem(hDialog, IDC_APPS));
	MakeTabsDark(GetDlgItem(hDialog, IDC_TABS));
	_SetWindowTheme(hTabs[0], L"Explorer", NULL);
	SendMessage(hTabs[0], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[0], IDC_VIDMODE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_COLORDEPTH));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_SCALE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_EXTRAMODES));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_ASPECT));
	SendMessage(GetDlgItem(hTabs[0], IDC_ASPECT), CB_SETEDITSEL, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[0], IDC_SORTMODES));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_DPISCALE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_VSYNC));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_FULLMODE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_FIXEDSCALEX));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_FIXEDSCALEY));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_CUSTOMMODE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_WINDOWSCALE));
	SendMessage(GetDlgItem(hTabs[0], IDC_WINDOWSCALE), CB_SETEDITSEL, 0, 0);
	MakeButtonDark(GetDlgItem(hTabs[0], IDC_SETMODE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_DARKMODE));
	MakeEditDark(GetDlgItem(hTabs[0], IDC_WINDOWCORNER));
	MakeCheckboxDark(GetDlgItem(hTabs[0], IDC_COLOR));
	MakeCheckboxDark(GetDlgItem(hTabs[0], IDC_SINGLEBUFFER));
	MakeCheckboxDark(GetDlgItem(hTabs[0], IDC_SETDISPLAYCONFIG));
	_SetWindowTheme(hTabs[1], L"Explorer", NULL);
	SendMessage(hTabs[1], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[1], IDC_POSTSCALE));
	MakeEditDark(GetDlgItem(hTabs[1], IDC_POSTSCALESIZE));
	//MakeEditDark(GetDlgItem(hTabs[1], IDC_SHADER));
	//MakeButtonDark(GetDlgItem(hTabs[1], IDC_BROWSESHADER));
	MakeEditDark(GetDlgItem(hTabs[1], IDC_PRIMARYSCALE));
	MakeEditDark(GetDlgItem(hTabs[1], IDC_BLTFILTER));
	MakeEditDark(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEX));
	MakeEditDark(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEY));
	// FIXME:  Blt threshold slider
	//MakeEditDark(GetDlgItem(hTabs[1], IDC_BLTTHRESHOLD));
	_SetWindowTheme(hTabs[2], L"Explorer", NULL);
	SendMessage(hTabs[2], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[2], IDC_TEXFILTER));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_ANISO));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_MSAA));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_ASPECT3D));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_LOWCOLORRENDER));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_DITHERING));
	MakeEditDark(GetDlgItem(hTabs[2], IDC_LIMITTEXFORMATS));
	_SetWindowTheme(hTabs[3], L"Explorer", NULL);
	SendMessage(hTabs[3], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[3], IDC_TEXTUREFORMAT));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_TEXUPLOAD));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_WINDOWPOS));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_REMEMBERWINDOWPOS));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_REMEMBERWINDOWSIZE));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_WINDOWX));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_WINDOWY));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_WINDOWWIDTH));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_WINDOWHEIGHT));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_WINDOWMAXIMIZED));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_NOAUTOSIZE));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_CAPTUREMOUSE));
	MakeEditDark(GetDlgItem(hTabs[3], IDC_PROFILEPATH));
	MakeCheckboxDark(GetDlgItem(hTabs[3], IDC_COMREG));
	MakeButtonDark(GetDlgItem(hTabs[3], IDC_WRITEINI));
	_SetWindowTheme(hTabs[4], L"Explorer", NULL);
	SendMessage(hTabs[4], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[4], IDC_DEBUGLIST));
	MakeEditDark(GetDlgItem(hTabs[4], IDC_GLVERSION));
	_SetWindowTheme(hTabs[5], L"Explorer", NULL);
	SendMessage(hTabs[5], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[5], IDC_HACKSDROPDOWN));
	MakeEditDark(GetDlgItem(hTabs[5], IDC_HACKSEDIT));
	MakeEditDark(GetDlgItem(hTabs[5], IDC_HACKSLIST));
	MakeButtonDark(GetDlgItem(hTabs[5], IDC_HACKSBTNRESET));
	MakeButtonDark(GetDlgItem(hTabs[5], IDC_HACKSBTNEDIT));
	_SetWindowTheme(hTabs[6], L"Explorer", NULL);
	SendMessage(hTabs[6], WM_THEMECHANGED, 0, 0);
	MakeButtonDark(GetDlgItem(hTabs[6], IDC_TRACERESET));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGSYSINFO));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGERROR));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGAPI));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGAPIEXTENDED));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGAPIRESULT));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGSHADER));
	MakeCheckboxDark(GetDlgItem(hTabs[6], IDC_LOGMOUSEHOOK));
	_SetWindowTheme(hTabs[7], L"Explorer", NULL);
	SendMessage(hTabs[7], WM_THEMECHANGED, 0, 0);
	MakeGroupBoxDark(GetDlgItem(hTabs[7], IDC_GRPSELECT));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_TESTLIST));
	MakeGroupBoxDark(GetDlgItem(hTabs[7], IDC_GRPRESOLUTION));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_VIDMODES));
	MakeGroupBoxDark(GetDlgItem(hTabs[7], IDC_GRPDISPLAYMODE));
	MakeCheckboxDark(GetDlgItem(hTabs[7], IDC_WINDOWED));
	MakeCheckboxDark(GetDlgItem(hTabs[7], IDC_FULLSCREEN));
	MakeCheckboxDark(GetDlgItem(hTabs[7], IDC_RESIZABLE));
	MakeCheckboxDark(GetDlgItem(hTabs[7], IDC_TESTVSYNC));
	MakeCheckboxDark(GetDlgItem(hTabs[7], IDC_SOFTD3D));
	MakeEditDark(GetDlgItem(hTabs[7], IDC_APIVER));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_SPINAPI));
	MakeEditDark(GetDlgItem(hTabs[7], IDC_BUFFERS));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_SPINBACK));
	MakeEditDark(GetDlgItem(hTabs[7], IDC_FRAMERATE));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_SPINFRAME));
	MakeEditDark(GetDlgItem(hTabs[7], IDC_FILTER));
	MakeEditDark(GetDlgItem(hTabs[7], IDC_FSAA));
	MakeButtonDark(GetDlgItem(hTabs[7], IDC_TEST));
	_SetWindowTheme(hTabs[8], L"Explorer", NULL);
	SendMessage(hTabs[8], WM_THEMECHANGED, 0, 0);
	MakeEditDark(GetDlgItem(hTabs[8], IDC_DDTYPE));
	MakeEditDark(GetDlgItem(hTabs[8], IDC_DDVER));
	MakeButtonDark(GetDlgItem(hTabs[8], IDC_WINUIOPTIN));
	MakeButtonDark(GetDlgItem(hTabs[8], IDC_DXDIAG));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForModeListDialog(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeButtonDark(GetDlgItem(hDialog, IDC_MODELIST));
	MakeButtonDark(GetDlgItem(hDialog, IDCANCEL));
	MakeButtonDark(GetDlgItem(hDialog, IDOK));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForWriteINIDialog(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPINIOPTIONS));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_NOWRITEREGISTRY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_OVERRIDEREGISTRY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_NOOVERWRITE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_SAVESHA256));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_NOUNINSTALL));
	MakeButtonDark(GetDlgItem(hDialog, IDOK));
	MakeButtonDark(GetDlgItem(hDialog, IDCANCEL));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForAffinityDialog(HWND hDialog)
{
	int i;
	if (!SetDarkMode(hDialog)) return;
	for (i = 0; i < 64; i++)
		MakeCheckboxDark(GetDlgItem(hDialog, IDC_CPU0 + i));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SINGLECORE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_ALLCORES));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SINGLEECORE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_ALLPCORES));
	MakeButtonDark(GetDlgItem(hDialog, IDC_ALLECORES));
	MakeButtonDark(GetDlgItem(hDialog, IDOK));
	MakeButtonDark(GetDlgItem(hDialog, IDCANCEL));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForTextureShaderTest(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPTEXSTAGE));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXSTAGE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPINSTAGE));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXCOLORKEY));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SETTEXCOLORKEY));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXTURE));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXTUREFILE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_TEXTUREBROWSE));
	MakeEditDark(GetDlgItem(hDialog, IDC_CARG1));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_CARG1INV));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_CARG1A));
	MakeEditDark(GetDlgItem(hDialog, IDC_CARG2));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_CARG2INV));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_CARG2A));
	MakeEditDark(GetDlgItem(hDialog, IDC_COLOROP));
	MakeEditDark(GetDlgItem(hDialog, IDC_AARG1));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_AARG1INV));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_AARG1A));
	MakeEditDark(GetDlgItem(hDialog, IDC_AARG2));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_AARG2INV));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_AARG2A));
	MakeEditDark(GetDlgItem(hDialog, IDC_ALPHAOP));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPCOLORS));
	MakeEditDark(GetDlgItem(hDialog, IDC_DIFFUSE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_DIFFUSESELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_SPECULAR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPECULARSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_FACTOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_FACTORSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGCOLOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_FOGCOLORSELECT));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPALPHA));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_ALPHABLEND));
	MakeEditDark(GetDlgItem(hDialog, IDC_SRCBLEND));
	MakeEditDark(GetDlgItem(hDialog, IDC_DESTBLEND));
	MakeEditDark(GetDlgItem(hDialog, IDC_ALPHAREF));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPINALPHAREF));
	MakeEditDark(GetDlgItem(hDialog, IDC_ALPHAFUNC));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_ALPHASTIPPLE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_ALPHATEST));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_COLORKEY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_COLORKEYBLEND));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPFOG));
	MakeEditDark(GetDlgItem(hDialog, IDC_VERTEXFOGMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_PIXELFOGMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGSTART));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGEND));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGDENSITY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_RANGEBASEDFOG));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_FOGENABLE));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPSTIPPLE));
	MakeEditDark(GetDlgItem(hDialog, IDC_LINESTIPPLEPATTERN));
	MakeEditDark(GetDlgItem(hDialog, IDC_LINESTIPPLEREPEAT));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPINLINEREPEAT));
	MakeEditDark(GetDlgItem(hDialog, IDC_FILLSTIPPLETYPE));
	MakeEditDark(GetDlgItem(hDialog, IDC_FILLSTIPPLEFILE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_FILLSTIPPLEBROWSE));
	MakeEditDark(GetDlgItem(hDialog, IDC_BGCOLOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BGCOLORSELECT));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForVertexShaderTest(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPTEXTURE));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXTURE));
	MakeEditDark(GetDlgItem(hDialog, IDC_TEXTUREFILE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_TEXTUREBROWSE));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPFOG));
	MakeEditDark(GetDlgItem(hDialog, IDC_VERTEXFOGMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_PIXELFOGMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGSTART));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGEND));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGDENSITY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_RANGEBASEDFOG));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_FOGENABLE));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPCOLORS));
	MakeEditDark(GetDlgItem(hDialog, IDC_DIFFUSE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_DIFFUSESELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_SPECULAR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPECULARSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_FACTOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_FACTORSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_FOGCOLOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_FOGCOLORSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_BGCOLOR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BGCOLORSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_AMBIENT));
	MakeButtonDark(GetDlgItem(hDialog, IDC_AMBIENTSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_EMISSIVE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_EMISSIVESELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_MATAMBIENT));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MATAMBIENTSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_MATDIFFUSE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MATDIFFUSESELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_MATSPECULAR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MATSPECULARSELECT));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPSETTINGS));
	MakeEditDark(GetDlgItem(hDialog, IDC_FILLMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_SHADEMODE));
	MakeEditDark(GetDlgItem(hDialog, IDC_CULLMODE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_ENABLELIGHT));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_ENABLESPECULAR));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_VERTEXCOLOR));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_LOCALVIEWER));
	MakeEditDark(GetDlgItem(hDialog, IDC_DETAIL));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPINDETAIL));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPVERTEXCOLOR));
	MakeEditDark(GetDlgItem(hDialog, IDC_DIFFUSESOURCE));
	MakeEditDark(GetDlgItem(hDialog, IDC_AMBIENTSOURCE));
	MakeEditDark(GetDlgItem(hDialog, IDC_SPECULARSOURCE));
	MakeEditDark(GetDlgItem(hDialog, IDC_EMISSIVESOURCE));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPLIGHTS));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTNUMBER));
	MakeButtonDark(GetDlgItem(hDialog, IDC_SPINLIGHT));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTDIFFUSE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_LIGHTDIFFUSESELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTAMBIENT));
	MakeButtonDark(GetDlgItem(hDialog, IDC_LIGHTAMBIENTSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTTYPE));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTSPECULAR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_LIGHTSPECULARSELECT));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTRANGE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_LIGHTENABLED));
	MakeEditDark(GetDlgItem(hDialog, IDC_POWER));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTFALLOFF));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTATTEN0));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTATTEN1));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTATTEN2));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTTHETA));
	MakeEditDark(GetDlgItem(hDialog, IDC_LIGHTPHI));
	InvalidateRect(hDialog, NULL, TRUE);
}

void EnableDarkModeForWindowStyleTest(HWND hDialog)
{
	if (!SetDarkMode(hDialog)) return;
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPSTYLE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSMAXIMIZEBOX));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSMINIMIZEBOX));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSTHICKFRAME));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSSYSMENU));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSHSCROLL));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSVSCROLL));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSDLGFRAME));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSBORDER));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSCAPTION));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSMAXIMIZE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSCLIPCHILDREN));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSCLIPSIBLINGS));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSDISABLED));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSVISIBLE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSMINIMIZE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSCHILD));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSPOPUP));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSOVERLAPPEDWINDOW));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSPOPUPWINDOW));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_MENUBAR));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNMINIMIZE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNMAXIMIZE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNRESTORE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNSHOW));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNHIDE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNDISABLE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_BTNENABLE));
	MakeGroupBoxDark(GetDlgItem(hDialog, IDC_GRPEXSTYLE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXDLGMODALFRAME));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXNOPARENTNOTIFY));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXTOPMOST));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXACCEPTFILES));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXTRANSPARENT));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXMDICHILD));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXTOOLWINDOW));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXWINDOWEDGE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXCLIENTEDGE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXCONTEXTHELP));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXRIGHT));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXRTLREADING));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXLEFTSCROLLBAR));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXCONTROLPARENT));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXSTATICEDGE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXAPPWINDOW));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXLAYERED));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXNOINHERITLAYOUT));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXNOREDIRECTIONBITMAP));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXLAYOUTRTL));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXCOMPOSITED));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXNOACTIVATE));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXOVERLAPPEDWINDOW));
	MakeCheckboxDark(GetDlgItem(hDialog, IDC_WSEXPALETTEWINDOW));
	MakeEditDark(GetDlgItem(hDialog, IDC_WINDOWSTATUS));
	MakeEditDark(GetDlgItem(hDialog, IDC_WINDOWRESIZEX));
	MakeEditDark(GetDlgItem(hDialog, IDC_WINDOWRESIZEY));
	MakeButtonDark(GetDlgItem(hDialog, IDC_RESIZEWINDOW));
	MakeButtonDark(GetDlgItem(hDialog, IDC_RESIZECLIENT));
	MakeEditDark(GetDlgItem(hDialog, IDC_WINDOWMOVEX));
	MakeEditDark(GetDlgItem(hDialog, IDC_WINDOWMOVEY));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MOVEWINDOW));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MOVECLIENT));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MOVESIZE));
	MakeButtonDark(GetDlgItem(hDialog, IDC_MOVESIZECLIENT));
	InvalidateRect(hDialog, NULL, TRUE);
}

TCHAR exe_filter[] = _T("Program Files\0*.exe\0All Files\0*.*\0\0");

TCHAR strdefault[] = _T("(global default)");
TCHAR strdefaultshort[] = _T("(default)");
static unsigned int tabopen;

static const TCHAR *colormodes[32] = {
	_T("None"),
	_T("8-bit"),
	_T("15-bit"),
	_T("8/15-bit"),
	_T("16-bit"),
	_T("8/16-bit"),
	_T("15/16-bit"),
	_T("8/15/16-bit"),
	_T("24-bit"),
	_T("8/24-bit"),
	_T("15/24-bit"),
	_T("8/15/24-bit"),
	_T("16/24-bit"),
	_T("8/16/24-bit"),
	_T("15/16/24-bit"),
	_T("8/15/16/24-bit"),
	_T("32-bit"),
	_T("8/32-bit"),
	_T("15/32-bit"),
	_T("8/15/32-bit"),
	_T("16/32-bit"),
	_T("8/16/32-bit"),
	_T("15/16/32-bit"),
	_T("8/15/16/32-bit"),
	_T("24/32-bit"),
	_T("8/24/32-bit"),
	_T("15/24/32-bit"),
	_T("8/15/24/32-bit"),
	_T("16/24/32-bit"),
	_T("8/16/24/32-bit"),
	_T("15/16/24/32-bit"),
	_T("8/15/16/24/32-bit")
};

static const TCHAR *colormodedropdown[5] = {
	_T("8-bit"),
	_T("15-bit"),
	_T("16-bit"),
	_T("24-bit"),
	_T("32-bit")
};

static const TCHAR *extramodes[8] = {
	_T("Common low resolutions"),
	_T("Uncommon low resolutions"),
	_T("Uncommon SD resolutions"),
	_T("High Definition resolutions"),
	_T("Ultra-HD resolutions"),
	_T("Ultra-HD above 4k"),
	_T("Very uncommon resolutions"),
	_T("Common SVGA resolutions")
};

DWORD AddApp(LPCTSTR path, BOOL copyfile, BOOL admin, BOOL force, HWND hwnd)
{
	BOOL installed = FALSE;
	BOOL dxgl_installdir = FALSE;
	BOOL old_dxgl = TRUE;
	BOOL backupped = FALSE;
	TCHAR command[MAX_PATH + 37];
	SHELLEXECUTEINFO shex;
	DWORD exitcode;
	app_ini_options inioptions;
	HMODULE hmod;
	HANDLE exefile;
	LPCTSTR errmsg;
	DWORD fileptr;
	DWORD bytesread;
	BYTE header[24];
	BYTE *headerptr;
	BYTE *optionalheader;
	WORD optionalheadersize;
	#ifdef _M_X64
	const WORD machine = 0x8664;
	#else
	const WORD machine = 0x014c;
	#endif
	exefile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL, NULL);
	if (exefile == INVALID_HANDLE_VALUE)
	{
		exitcode = GetLastError();
		_tcscpy(command, _T("Failed to open file:\r\n"));
		FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
			NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
			command+_tcslen(command), MAX_PATH, NULL);
		MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
		return exitcode;
	}
	else
	{
		if (SetFilePointer(exefile, 0x3C, NULL, FILE_BEGIN) != 0x3C)
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		if (!ReadFile(exefile, &fileptr, 4, &bytesread, NULL))
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		if (SetFilePointer(exefile, fileptr, NULL, FILE_BEGIN) != fileptr)
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		if (!ReadFile(exefile,header,24,&bytesread,NULL))
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		headerptr = header;
		if (*(DWORD*)headerptr != 0x4550)
		{
			CloseHandle(exefile);
			MessageBox(hwnd, _T("Selected program is not a Windows PE executable."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			return ERROR_INVALID_PARAMETER;
		}
		headerptr = header + 4;
		if (*(WORD*)headerptr != machine)
		{
			CloseHandle(exefile);
			#ifdef _M_X64
			MessageBox(hwnd, _T("Platform of selected program is not x64 or ARM64EC.  Please use the 32-bit version of DXGL to add 32-bit programs."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			#else
			MessageBox(hwnd, _T("Platform of selected program is not x86.  Please use the 64-bit version of DXGL to add 64-bit programs."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			#endif
			return ERROR_INVALID_PARAMETER;
		}
		headerptr = header + 22;
		if ((*(WORD*)headerptr & IMAGE_FILE_SYSTEM) || (*(WORD*)headerptr & IMAGE_FILE_DLL) ||
			!(*(WORD*)headerptr & IMAGE_FILE_EXECUTABLE_IMAGE))
		{
			MessageBox(hwnd, _T("Incorrect program type detected.  Please only select program files."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			return ERROR_INVALID_PARAMETER;
		}
		headerptr = header + 20;
		optionalheadersize = *(WORD*)headerptr;
		if (!optionalheadersize)
		{
			MessageBox(hwnd, _T("File is not a valid executable.  No COFF optional header found."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			return ERROR_INVALID_PARAMETER;
		}
		optionalheader = (BYTE*)malloc(optionalheadersize);
		if (!optionalheader) return ERROR_OUTOFMEMORY;
		if (SetFilePointer(exefile, fileptr + 24, NULL, FILE_BEGIN) != fileptr + 24)
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		if (!ReadFile(exefile, optionalheader, optionalheadersize, &bytesread, NULL))
		{
			exitcode = GetLastError();
			CloseHandle(exefile);
			_tcscpy(command, _T("Read error:\r\n"));
			FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_FROM_SYSTEM,
				NULL, exitcode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
				command + _tcslen(command), MAX_PATH, NULL);
			MessageBox(hwnd, command, _T("Error"), MB_OK | MB_ICONSTOP);
			return exitcode;
		}
		if ((*(WORD*)optionalheader != 0x10b) && (*(WORD*)optionalheader != 0x20b))
		{
			MessageBox(hwnd, _T("Only PE32 or PE32+ executables are supported."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			return ERROR_INVALID_PARAMETER;
		}
		headerptr = optionalheader + 68;
		if((*(WORD*)headerptr != IMAGE_SUBSYSTEM_WINDOWS_GUI) && (*(WORD*)headerptr != IMAGE_SUBSYSTEM_WINDOWS_CUI))
		{
			MessageBox(hwnd, _T("Program is not a valid Win32 executable."),
				_T("Invalid EXE"), MB_OK | MB_ICONSTOP);
			return ERROR_INVALID_PARAMETER;
		}
		free(optionalheader);
		CloseHandle(exefile);
	}
	if (copyfile)
	{
		DWORD sizeout = (MAX_PATH + 1) * sizeof(TCHAR);
		TCHAR installpath[MAX_PATH + 1];
		TCHAR srcpath[MAX_PATH + 1];
		TCHAR inipath[MAX_PATH + 1];
		TCHAR backuppath[MAX_PATH + 1];
		TCHAR destpath[MAX_PATH + 1];
		HKEY hKeyInstall;
		LONG error = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("Software\\DXGL"), 0, KEY_READ, &hKeyInstall);
		if (error == ERROR_SUCCESS)
		{
			dxgl_installdir = TRUE;
			error = RegQueryValueEx(hKeyInstall, installdir, NULL, NULL, (LPBYTE)installpath, &sizeout);
			if (error == ERROR_SUCCESS) installed = TRUE;
		}
		if (hKeyInstall) RegCloseKey(hKeyInstall);
		if (!installed)
		{
			GetModuleFileName(NULL, installpath, MAX_PATH + 1);
		}
		if (dxgl_installdir) _tcscat(installpath, _T("\\"));
		else (_tcsrchr(installpath, _T('\\')))[1] = 0;
		_tcsncpy(srcpath, installpath, MAX_PATH + 1);
		_tcscat(srcpath, _T("ddraw.dll"));
		_tcsncpy(destpath, path, MAX_PATH + 1);
		(_tcsrchr(destpath, _T('\\')))[1] = 0;
		_tcscat(destpath, _T("ddraw.dll"));
		_tcsncpy(backuppath, path, MAX_PATH + 1);
		(_tcsrchr(backuppath, _T('\\')))[1] = 0;
		_tcscat(backuppath, _T("ddraw.dll.dxgl-backup"));
		_tcsncpy(inipath, path, MAX_PATH + 1);
		(_tcsrchr(inipath, _T('\\')))[1] = 0;
		// Check for DXGL ini file and existing ddraw.dll
		ReadAppINIOptions(inipath, &inioptions);
		error = CopyFile(srcpath, destpath, TRUE);
	error_loop:
		if (!error)
		{
			error = GetLastError();
			if (error == ERROR_FILE_EXISTS)
			{
				if (inioptions.NoOverwrite)
				{
					MessageBox(hwnd, _T("Cannot install DXGL.  An INI file has \
been placed in your game folder prohibiting overwriting the existing DirectDraw \
library.\r\n\r\nIf you want to install DXGL, edit the dxgl.ini file in your game \
folder and set the NoOverwite value to false.\r\n\r\n\
A profile will still be created for your game but may not be compatible with the \
DirectDraw library in your game folder."), _T("Error"), MB_OK | MB_ICONERROR);
					return 0; // Continue to install registry key anyway
				}
				if ((inioptions.sha256[0] != 0) && !memcmp(inioptions.sha256, inioptions.sha256comp, 64))
					// Detected original ddraw matches INI hash
				{
					error = CopyFile(destpath, backuppath, FALSE);
					if (!error)
					{
						error = GetLastError();
						if ((error == ERROR_ACCESS_DENIED) && !admin)
						{
							_tcscpy(command, _T(" install "));
							_tcscat(command, path);
							ZeroMemory(&shex, sizeof(SHELLEXECUTEINFO));
							shex.cbSize = sizeof(SHELLEXECUTEINFO);
							shex.lpVerb = _T("runas");
							shex.fMask = SEE_MASK_NOCLOSEPROCESS;
							_tcscat(installpath, _T("\\dxglcfg.exe"));
							shex.lpFile = installpath;
							shex.lpParameters = command;
							ShellExecuteEx(&shex);
							WaitForSingleObject(shex.hProcess, INFINITE);
							GetExitCodeProcess(shex.hProcess, &exitcode);
							return exitcode;
						}
					}
					else backupped = TRUE;
				}
				error = SetErrorMode(SEM_FAILCRITICALERRORS);
				SetErrorMode(error | SEM_FAILCRITICALERRORS);
				hmod = LoadLibrary(destpath);
				SetErrorMode(error);
				if(hmod)
				{
					if(GetProcAddress(hmod,"IsDXGLDDraw") || force) old_dxgl = TRUE;
					else old_dxgl = FALSE;
					FreeLibrary(hmod);
				}
				else
				{
					if (force) old_dxgl = TRUE;
					else old_dxgl = FALSE;
				}
				if(old_dxgl)
				{
					error = CopyFile(srcpath,destpath,FALSE);
					goto error_loop;
				}
				else
				{
					// Prompt to overwrite
					if (MessageBox(hwnd, _T("A custom DirectDraw library has been detected in \
your game folder.  Would you like to replace it with DXGL?\r\n\r\n\
Warning:  Installing DXGL will remove any customizations that the existing custom DirectDraw \
library may have."), dxglcfgname, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
					{
						error = CopyFile(srcpath, destpath, FALSE);
						goto error_loop;
					}
					else
					{
						if (backupped) DeleteFile(backuppath);
					}
				}
			}
			if((error == ERROR_ACCESS_DENIED) && !admin)
			{
				if(old_dxgl) _tcscpy(command,_T(" install "));
				else _tcscpy(command, _T(" forceinstall "));
				_tcscat(command,path);
				ZeroMemory(&shex,sizeof(SHELLEXECUTEINFO));
				shex.cbSize = sizeof(SHELLEXECUTEINFO);
				shex.lpVerb = _T("runas");
				shex.fMask = SEE_MASK_NOCLOSEPROCESS;
				_tcscat(installpath,_T("\\dxglcfg.exe"));
				shex.lpFile = installpath;
				shex.lpParameters = command;
				ShellExecuteEx(&shex);
				WaitForSingleObject(shex.hProcess,INFINITE);
				GetExitCodeProcess(shex.hProcess,&exitcode);
				return exitcode;
			}
			return error;
		}
	}
	return 0;
}

DWORD DelApp(LPCTSTR path, BOOL admin, HWND hwnd)
{
	BOOL installed = FALSE;
	TCHAR command[MAX_PATH + 32];
	BOOL old_dxgl = TRUE;
	DWORD sizeout = (MAX_PATH+1)*sizeof(TCHAR);
	TCHAR installpath[MAX_PATH+1];
	TCHAR inipath[MAX_PATH + 1];
	TCHAR backuppath[MAX_PATH + 1];
	HKEY hKeyInstall;
	HMODULE hmod;
	SHELLEXECUTEINFO shex;
	DWORD exitcode;
	HANDLE exists;
	app_ini_options inioptions;
	LONG error = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("Software\\DXGL"), 0, KEY_READ, &hKeyInstall);
	if(error == ERROR_SUCCESS)
	{
		error = RegQueryValueEx(hKeyInstall,installdir,NULL,NULL,(LPBYTE)installpath,&sizeout);
		if(error == ERROR_SUCCESS) installed = TRUE;
	}
	if(hKeyInstall) RegCloseKey(hKeyInstall);
	if(!installed)
	{
		GetModuleFileName(NULL,installpath,MAX_PATH+1);
	}
	_tcsncpy(inipath, path, MAX_PATH + 1);
	(_tcsrchr(inipath, _T('\\')))[1] = 0;
	_tcsncpy(backuppath, path, MAX_PATH + 1);
	(_tcsrchr(backuppath, _T('\\')))[1] = 0;
	_tcscat(backuppath, _T("ddraw.dll.dxgl-backup"));
	// Check for DXGL ini file and existing ddraw.dll
	ReadAppINIOptions(inipath, &inioptions);
	if (inioptions.NoOverwrite || inioptions.NoUninstall)
	{
		MessageBox(hwnd,_T("DXGL has not been removed from your game folder.  \
An INI file has been found in your game folder prohibiting the DirectDraw \
library in your game folder from being deleted.\r\n\r\n\
If this is in error, you will have to manually delete ddraw.dll from your \
game folder.  If your game was distributed by Steam or a similar service \
please verify your game files after removing the file, in case the game \
shipped with a custom DirectDraw library."), _T("Warning"), MB_OK | MB_ICONWARNING);
		return 0;  // Continue to delete registry profile.
	}
	error = SetErrorMode(SEM_FAILCRITICALERRORS);
	SetErrorMode(error | SEM_FAILCRITICALERRORS);
	hmod = LoadLibrary(path);
	SetErrorMode(error);
	if(hmod)
	{
		if(!GetProcAddress(hmod,"IsDXGLDDraw")) old_dxgl = FALSE;
		FreeLibrary(hmod);
	}
	else old_dxgl = FALSE;
	if(!old_dxgl) return 0;
	if(!DeleteFile(path))
	{
		error = GetLastError();
		if((error == ERROR_ACCESS_DENIED) && !admin)
		{
			_tcscpy(command,_T(" remove "));
			_tcscat(command,path);
			ZeroMemory(&shex,sizeof(SHELLEXECUTEINFO));
			shex.cbSize = sizeof(SHELLEXECUTEINFO);
			shex.lpVerb = _T("runas");
			shex.fMask = SEE_MASK_NOCLOSEPROCESS;
			_tcscat(installpath,_T("\\dxglcfg.exe"));
			shex.lpFile = installpath;
			shex.lpParameters = command;
			ShellExecuteEx(&shex);
			WaitForSingleObject(shex.hProcess,INFINITE);
			GetExitCodeProcess(shex.hProcess,&exitcode);
			return exitcode;
		}
		else if (error != ERROR_FILE_NOT_FOUND) return error;
	}
	exists = CreateFile(backuppath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	if (exists == INVALID_HANDLE_VALUE) return 0;
	else
	{
		CloseHandle(exists);
		error = MoveFile(backuppath, path);
		if (!error)
		{
			error = GetLastError();
			if ((error == ERROR_ACCESS_DENIED) && !admin)
			{
				_tcscpy(command, _T(" remove "));
				_tcscat(command, path);
				ZeroMemory(&shex, sizeof(SHELLEXECUTEINFO));
				shex.cbSize = sizeof(SHELLEXECUTEINFO);
				shex.lpVerb = _T("runas");
				shex.fMask = SEE_MASK_NOCLOSEPROCESS;
				_tcscat(installpath, _T("\\dxglcfg.exe"));
				shex.lpFile = installpath;
				shex.lpParameters = command;
				ShellExecuteEx(&shex);
				WaitForSingleObject(shex.hProcess, INFINITE);
				GetExitCodeProcess(shex.hProcess, &exitcode);
				return exitcode;
			}
			else return error;
		}
	}
	return 0;
}

void SaveChanges(HWND hWnd)
{
	int i;
	if(cfgdata.apps[0].dirty) SetGlobalConfig(&cfgdata.apps[0].cfg, &cfgdata.apps[0].mask);
	for(i = 1; i < cfgdata.appcount; i++)
	{
		if(cfgdata.apps[i].dirty) SetConfig(&cfgdata.apps[i].cfg,&cfgdata.apps[i].mask, cfgdata.apps[i].regkey);
	}
	EnableWindow(GetDlgItem(hWnd,IDC_APPLY),FALSE);
}

void DisableApplyButton(HWND hWnd)
{
	int i;
	for (i = 0; i < cfgdata.appcount; i++)
	{
		cfgdata.apps[i].dirty = FALSE;
	}
	EnableWindow(GetDlgItem(hWnd,IDC_APPLY),FALSE);
}

void FloatToAspect(float f, LPTSTR aspect)
{
	float integer;
	float dummy;
	float fract;
	TCHAR denominator[5];
	int i;
	if (_isnan(f)) f = 0.0f; //Handle NAN condition
	if (f >= 1000.0f)  // Clamp ridiculously wide aspects
	{
		_tcscpy(aspect, _T("1000:1"));
		return;
	}
	if (f < 0.001f)   // Exclude ridiculously tall aspects, zero, and negative
	{
		_tcscpy(aspect, _T("Default"));
		return;
	}
	// Handle common aspects
	if (fabsf(f - 1.25f) < 0.0001f)
	{
		_tcscpy(aspect, _T("5:4"));
		return;
	}
	if (fabsf(f - 1.3333333f) < 0.0001f)
	{
		_tcscpy(aspect, _T("4:3"));
		return;
	}
	if (fabsf(f - 1.6f) < 0.0001f)
	{
		_tcscpy(aspect, _T("16:10"));
		return;
	}
	if (fabsf(f - 1.7777777f) < 0.0001f)
	{
		_tcscpy(aspect, _T("16:9"));
		return;
	}
	if (fabsf(f - 1.9333333f) < 0.0001f)
	{
		_tcscpy(aspect, _T("256:135"));
		return;
	}
	fract = modff(f, &integer);
	if (fract < 0.0001f)  //Handle integer aspects
	{
		_itot((int)integer, aspect, 10);
		_tcscat(aspect, _T(":1"));
		return;
	}
	// Finally try from 2 to 1000
	for (i = 2; i < 1000; i++)
	{
		if (fabsf(modff(fract*i, &dummy)) < 0.0001f)
		{
			_itot((int)((f*(float)i) + .5f), aspect, 10);
			_itot(i, denominator, 10);
			_tcscat(aspect, _T(":"));
			_tcscat(aspect, denominator);
			return;
		}
	}
	// Cannot find a reasonable fractional aspect, so display as decimal.
#ifdef _UNICODE
	swprintf(aspect, 31, L"%.6g", f);
#else
	sprintf(aspect,"%.6g", f);
#endif
}

void FloatToScale(float x, float y, LPTSTR scale, float defaultvalue)
{
	TCHAR numberx[8];
	TCHAR numbery[8];
	if (_isnan(x)) x = defaultvalue; //Handle NAN condition
	if (_isnan(y)) y = defaultvalue;
	// Too low number, round to "Auto"
	if (x < 0.25f) x = defaultvalue;
	if (y < 0.25f) y = defaultvalue;
	// Too high number, round to 16
	if (x > 16.0f) x = 16.0f;
	if (y > 16.0f) y = 16.0f;
	// Test if either scale is zero
	if ((x == 0) || (y == 0))
	{
		_tcscpy(scale, _T("Auto"));
		return;
	}
	// Write numbers
#ifdef _UNICODE
	swprintf(numberx, 7, L"%.4g", x);
	swprintf(numbery, 7, L"%.4g", y);
#else
	sprintf(numberx, "%.4g", x);
	sprintf(numbery, "%.4g", y);
#endif
	// Fill out string
	_tcscpy(scale, numberx);
	_tcscat(scale, _T("x"));
	if (x != y) _tcscat(scale, numbery);
}

void SetCheck(HWND hWnd, int DlgItem, BOOL value, BOOL mask, BOOL tristate)
{
	if(tristate && !mask)
		SendDlgItemMessage(hWnd,DlgItem,BM_SETCHECK,BST_INDETERMINATE,0);
	else
	{
		if(value) SendDlgItemMessage(hWnd,DlgItem,BM_SETCHECK,BST_CHECKED,0);
		else SendDlgItemMessage(hWnd,DlgItem,BM_SETCHECK,BST_UNCHECKED,0);
	}
}

void SetCombo(HWND hWnd, int DlgItem, DWORD value, DWORD mask, BOOL tristate)
{
	if(tristate && !mask)
		SendDlgItemMessage(hWnd,DlgItem,CB_SETCURSEL,
		SendDlgItemMessage(hWnd,DlgItem,CB_FINDSTRING,-1,(LPARAM)strdefault),0);
	else
		SendDlgItemMessage(hWnd,DlgItem,CB_SETCURSEL,value,0);
}

void SetGLCombo(HWND hWnd, int DlgItem, DWORD *major, DWORD *minor, DWORD *majormask, DWORD *minormask, DWORD tristate, HWND hDialog)
{
	BOOL badversion = FALSE;
	int position;
	if (tristate && (!majormask || !minormask))
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
		SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
	else
	{
		switch (*major)
		{
		case 0:
			position = 0;
			break;
		case 2:
			switch (*minor)
			{
			case 0:
				position = 1;
				break;
			case 1:
				position = 2;
				break;
			default:
				badversion = TRUE;
				break;
			}
			break;
		case 3:
			switch (*minor)
			{
			case 0:
				position = 3;
				break;
			case 1:
				position = 4;
				break;
			case 2:
				position = 5;
				break;
			case 3:
				position = 6;
				break;
			default:
				badversion = TRUE;
				break;
			}
			break;
		case 4:
			switch (*minor)
			{
			case 0:
				position = 7;
				break;
			case 1:
				position = 8;
				break;
			case 2:
				position = 9;
				break;
			case 3:
				position = 10;
				break;
			case 4:
				position = 11;
				break;
			case 5:
				position = 12;
				break;
			case 6:
				position = 13;
				break;
			default:
				badversion = TRUE;
				break;
			}
			break;
		default:
			badversion = TRUE;
			break;
		}
		if (badversion)
		{
			*major = 0;
			*minor = 0;
			if (tristate)
			{
				position = (int)SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault);
				*majormask = 0;
				*minormask = 0;
			}
			else position = 0;
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
		}
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL, position, 0);
	}
}

void SetRGBHex(HWND hWnd, int DlgItem, DWORD value, DWORD mask)
{
	TCHAR number[32];
	if (mask) _sntprintf(number, 31, _T("%06X"), value);
	else _tcscpy(number, strdefault);
	EditInterlock = TRUE;
	SendDlgItemMessage(hWnd, DlgItem, WM_SETTEXT, 0, (LPARAM)number);
	EditInterlock = FALSE;
}

void SetFloat3place(HWND hWnd, int DlgItem, float value, float mask)
{
	TCHAR number[32];
	if(mask) _sntprintf(number, 31, _T("%.4g"), value);
	else _tcscpy(number, strdefaultshort);
	EditInterlock = TRUE;
	SendDlgItemMessage(hWnd, DlgItem, WM_SETTEXT, 0, (LPARAM)number);
	EditInterlock = FALSE;
}

void SetInteger(HWND hWnd, int DlgItem, int value, int mask)
{
	TCHAR number[32];
	if (mask) _itot(value, number, 10);
	else _tcscpy(number, strdefaultshort);
	EditInterlock = TRUE;
	SendDlgItemMessage(hWnd, DlgItem, WM_SETTEXT, 0, (LPARAM)number);
	EditInterlock = FALSE;
}

void SetResolution(HWND hWnd, int DlgItem, const DXGLCFG *cfg, const DXGLCFG *cfgmask)
{
	TCHAR output[104];
	TCHAR *ptr;
	ptr = output;
	if (!cfgmask->CustomResolutionX) _tcscpy(output, strdefault);
	else
	{
		_itot(cfg->CustomResolutionX, ptr, 10);
		_tcscat(ptr, _T("x"));
		ptr = _tcschr(ptr, 0);
		_itot(cfg->CustomResolutionY, ptr, 10);
		if (cfgmask->CustomRefresh)
		{
			_tcscat(ptr, _T(", "));
			ptr = _tcschr(ptr, 0);
			_itot(cfg->CustomRefresh, ptr, 10);
			_tcscat(ptr, _T("Hz"));
		}
	}
	EditInterlock = TRUE;
	SendDlgItemMessage(hWnd, DlgItem, WM_SETTEXT, 0, (LPARAM)output);
	EditInterlock = FALSE;
}

__inline DWORD EncodePrimaryScale(DWORD scale)
{
	switch (scale)
	{
	case 0:
		return 2;
	case 1:
		return 0;
	case 2:
		return 1;
	default:
		return scale;
	}
}

void SetPrimaryScaleCombo(HWND hWnd, int DlgItem, DWORD value, DWORD mask, BOOL tristate)
{
	if (tristate && !mask)
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
		SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
	else
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL, EncodePrimaryScale(value), 0);
}

void SetAspectCombo(HWND hWnd, int DlgItem, float value, DWORD mask, BOOL tristate)
{
	TCHAR buffer[32];
	if (tristate && !mask)
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
	else
	{
		FloatToAspect(value, buffer);
		SendDlgItemMessage(hWnd,DlgItem,CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)buffer), 0);
		SetDlgItemText(hWnd, DlgItem, buffer);
	}
}

void SetWindowScaleCombo(HWND hWnd, int DlgItem, float x, float y, DWORD maskx, DWORD masky, BOOL tristate)
{
	TCHAR buffer[32];
	if (tristate && !maskx && !masky)
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
	else
	{
		FloatToScale(x, y, buffer, 1.0f);
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)buffer), 0);
		SetDlgItemText(hWnd, DlgItem, buffer);
	}
}

void SetPostScaleCombo(HWND hWnd, int DlgItem, float x, float y, DWORD maskx, DWORD masky, BOOL tristate)
{
	TCHAR buffer[32];
	if (tristate && !maskx && !masky)
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
	else
	{
		FloatToScale(x, y, buffer, 0.0f);
		SendDlgItemMessage(hWnd, DlgItem, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)buffer), 0);
		SetDlgItemText(hWnd, DlgItem, buffer);
	}
}

void SetText(HWND hWnd, int DlgItem, TCHAR *value, TCHAR *mask, BOOL tristate)
{
	if(tristate && (mask[0] == 0))
		SetWindowText(GetDlgItem(hWnd,DlgItem),_T(""));
	else SetWindowText(GetDlgItem(hWnd,DlgItem),value);
}

BOOL GetCheck(HWND hWnd, int DlgItem, BOOL *mask)
{
	int check = (int)SendDlgItemMessage(hWnd,DlgItem,BM_GETCHECK,0,0);
	switch(check)
	{
	case BST_CHECKED:
		if(mask) *mask = TRUE;
		return TRUE;
	case BST_UNCHECKED:
		if(mask) *mask = TRUE;
		return FALSE;
	case BST_INDETERMINATE:
	default:
		if(mask) *mask = FALSE;
		return FALSE;
	}
}

DWORD GetCombo(HWND hWnd, int DlgItem, DWORD *mask)
{
	int value = (int)SendDlgItemMessage(hWnd,DlgItem,CB_GETCURSEL,0,0);
	if(value == SendDlgItemMessage(hWnd,DlgItem,CB_FINDSTRING,-1,(LPARAM)strdefault))
	{
		*mask = 0;
		return 0;
	}
	else
	{
		*mask = 1;
		return value;
	}
}

void GetGLCombo(HWND hWnd, int DlgItem, DWORD *major, DWORD *minor, DWORD *majormask, DWORD *minormask)
{
	int value = (int)SendDlgItemMessage(hWnd, DlgItem, CB_GETCURSEL, 0, 0);
	if (value == SendDlgItemMessage(hWnd, DlgItem, CB_FINDSTRING, -1, (LPARAM)strdefault))
	{
		*majormask = 0;
		*minormask = 0;
		*major = 0;
		*minor = 0;
		return;
	}
	else
	{
		*majormask = 1;
		*minormask = 1;
		switch (value)
		{
		case 0:
			*major = 0;
			*minor = 0;
			break;
		case 1:
			*major = 2;
			*minor = 0;
			break;
		case 2:
			*major = 2;
			*minor = 1;
			break;
		case 3:
			*major = 3;
			*minor = 0;
			break;
		case 4:
			*major = 3;
			*minor = 1;
			break;
		case 5:
			*major = 3;
			*minor = 2;
			break;
		case 6:
			*major = 3;
			*minor = 3;
			break;
		case 7:
			*major = 4;
			*minor = 0;
			break;
		case 8:
			*major = 4;
			*minor = 1;
			break;
		case 9:
			*major = 4;
			*minor = 2;
			break;
		case 10:
			*major = 4;
			*minor = 3;
			break;
		case 11:
			*major = 4;
			*minor = 4;
			break;
		case 12:
			*major = 4;
			*minor = 5;
			break;
		case 13:
			*major = 4;
			*minor = 6;
			break;
		}
		return;
	}
}

DWORD GetRGBHex(HWND hWnd, int dlgitem, DWORD *mask)
{
	TCHAR buffer[32];
	SendDlgItemMessage(hWnd, dlgitem, WM_GETTEXT, 32, (LPARAM)buffer);
	if ((buffer[0] == 0) || (!_tcsicmp(buffer, strdefaultshort)) || (!_tcsicmp(buffer, strdefault)))
	{
		if (!cfgdata.current_app)
		{
			*mask = 1;
			return 1;
		}
		else
		{
			*mask = 0;
			return 0;
		}
	}
	else
	{
		*mask = 1;
		return _tcstol(buffer, NULL, 16) & 0xFFFFFF;
	}
}

float GetFloat(HWND hWnd, int dlgitem, float *mask)
{
	TCHAR buffer[32];
	SendDlgItemMessage(hWnd, dlgitem, WM_GETTEXT, 32, (LPARAM)buffer);
	if ((buffer[0] == 0) || (!_tcsicmp(buffer, strdefaultshort)) || (!_tcsicmp(buffer, strdefault)))
	{
		if (!cfgdata.current_app)
		{
			*mask = 1.0f;
			return 1.0f;
		}
		else
		{
			*mask = 0.0f;
			return 0.0f;
		}
	}
	else
	{
		*mask = 1.0f;
		return (float)_ttof(buffer);
	}
}

int GetInteger(HWND hWnd, int dlgitem, int *mask, int defaultnum, BOOL usemask)
{
	TCHAR buffer[32];
	SendDlgItemMessage(hWnd, dlgitem, WM_GETTEXT, 32, (LPARAM)buffer);
	if ((buffer[0] == 0) || (!_tcsicmp(buffer, strdefaultshort)) || (!_tcsicmp(buffer, strdefault)))
	{
		if (!usemask)
		{
			*mask = 1;
			return defaultnum;
		}
		else
		{
			*mask = 0;
			return defaultnum;
		}
	}
	else
	{
		*mask = 1;
		return _ttoi(buffer);
	}
}

void ProcessResolutionString(LPTSTR input)
{
	TCHAR buffer[32];
	size_t ptr;
	int number[3];
	size_t length;
	size_t i;
	BOOL found = FALSE;
	BOOL skip = FALSE;
	length = _tcslen(input);
	for (i = 0; i < length; i++)
	{
		if (_istdigit(input[i]))
		{
			found = TRUE;
			ptr = i;
			break;
		}
	}
	if (!found) // Totally invalid, no numbers
	{
		if (cfgdata.current_app)
		{
			cfgdata.selectedmask->CustomResolutionX = 0;
			cfgdata.selectedmask->CustomResolutionY = 0;
			cfgdata.selectedmask->CustomRefresh = 0;
		}
		return;
	}
	found = FALSE;
	for (i = ptr; i < length; i++)
	{
		if (!(_istdigit(input[i])))
		{
			found = TRUE;
			memset(buffer, 0, 32 * sizeof(TCHAR));
			_tcsncpy(buffer, &input[ptr], i - ptr);
			number[0] = _ttoi(buffer);
			ptr = i;
			break;
		}
	}
	if (!found) // No separating character found
	{
		if (cfgdata.current_app)
		{
			cfgdata.selectedmask->CustomResolutionX = 0;
			cfgdata.selectedmask->CustomResolutionY = 0;
			cfgdata.selectedmask->CustomRefresh = 0;
		}
		return;
	}
	found = FALSE;
	for (i = ptr; i < length; i++)
	{
		if (_istdigit(input[i]))
		{
			found = TRUE;
			ptr = i;
			break;
		}
	}
	if (!found) // Needs two numbers
	{
		if (cfgdata.current_app)
		{
			cfgdata.selectedmask->CustomResolutionX = 0;
			cfgdata.selectedmask->CustomResolutionY = 0;
			cfgdata.selectedmask->CustomRefresh = 0;
		}
		return;
	}
	found = FALSE;
	for (i = ptr; i < length; i++)
	{
		if (!(_istdigit(input[i])))
		{
			found = TRUE;
			memset(buffer, 0, 32 * sizeof(TCHAR));
			_tcsncpy(buffer, &input[ptr], i - ptr);
			number[1] = _ttoi(buffer);
			ptr = i;
			break;
		}
	}
	if (!found)
	{
		number[1] = _ttoi(&input[ptr]);
		skip = TRUE;
	}
	found = FALSE;
	if (!skip)
	{
		for (i = ptr; i < length; i++)
		{
			if (_istdigit(input[i]))
			{
				found = TRUE;
				ptr = i;
				break;
			}
		}
	}
	if (!found)  // Found two numbers
	{
		cfgdata.selectedcfg->CustomResolutionX = number[0];
		cfgdata.selectedcfg->CustomResolutionY = number[1];
		cfgdata.selectedmask->CustomResolutionX = 1;
		cfgdata.selectedmask->CustomResolutionY = 1;
		if (cfgdata.current_app) cfgdata.selectedmask->CustomRefresh = 0;
		return;
	}
	found = FALSE;
	for (i = ptr; i < length; i++)
	{
		if (!(_istdigit(input[i])))
		{
			found = TRUE;
			memset(buffer, 0, 32 * sizeof(TCHAR));
			_tcsncpy(buffer, &input[ptr], i - ptr);
			number[2] = _ttoi(buffer);
			ptr = i;
			break;
		}
	}
	if (!found)	number[2] = _ttoi(&input[ptr]);
	// Found the refresh rate too.
	cfgdata.selectedcfg->CustomResolutionX = number[0];
	cfgdata.selectedcfg->CustomResolutionY = number[1];
	cfgdata.selectedcfg->CustomRefresh = number[2];
	cfgdata.selectedmask->CustomResolutionX = 1;
	cfgdata.selectedmask->CustomResolutionY = 1;
	cfgdata.selectedmask->CustomRefresh = 1;
}

void GetResolution(HWND hWnd, int dlgitem, DXGLCFG *cfg, DXGLCFG *cfgmask)
{
	TCHAR input[104];
	SendDlgItemMessage(hWnd, dlgitem, WM_GETTEXT, 104, (LPARAM)input);
	ProcessResolutionString(input);
}

void GetWindowScaleCombo(HWND hWnd, int DlgItem, float *x, float *y, float *maskx, float *masky)
{
	TCHAR buffer[32];
	TCHAR *ptr;
	GetDlgItemText(hWnd, DlgItem, buffer, 31);
	buffer[31] = 0;
	if (!_tcscmp(buffer, strdefault))
	{
		*maskx = 0.0f;
		*masky = 0.0f;
		*x = 0.0f;
		*y = 0.0f;
		return;
	}
	else
	{
		*maskx = 1.0f;
		*masky = 1.0f;
		// Check for certain characters
		ptr = _tcsstr(buffer, _T("x"));
		if (!ptr) ptr = _tcsstr(buffer, _T("X"));
		if (!ptr) ptr = _tcsstr(buffer, _T(","));
		if (!ptr) ptr = _tcsstr(buffer, _T("-"));
		if (!ptr) ptr = _tcsstr(buffer, _T(":"));
		if (ptr)
		{
			*ptr = 0;
			*x = (float)_ttof(buffer);
			*y = (float)_ttof(ptr + 1);
			if ((*x >= 0.25f) && (*y < 0.25f)) *y = *x;
			return;
		}
		else
		{
			*x = (float)_ttof(buffer);
			*y = (float)_ttof(buffer);
			return;
		}
	}
}

void GetPostScaleCombo(HWND hWnd, int DlgItem, float *x, float *y, float *maskx, float *masky)
{
	TCHAR buffer[32];
	TCHAR *ptr;
	GetDlgItemText(hWnd, DlgItem, buffer, 31);
	buffer[31] = 0;
	if (!_tcscmp(buffer, strdefault))
	{
		*maskx = 0.0f;
		*masky = 0.0f;
		*x = 0.0f;
		*y = 0.0f;
		return;
	}
	else
	{
		*maskx = 1.0f;
		*masky = 1.0f;
		// Check for Auto
		if (!_tcsicmp(buffer, _T("Auto)")))
		{
			*x = 0.0f;
			*y = 0.0f;
			return;
		}
		else
		{
			// Check for certain characters
			ptr = _tcsstr(buffer, _T("x"));
			if (!ptr) ptr = _tcsstr(buffer, _T("X"));
			if (!ptr) ptr = _tcsstr(buffer, _T(","));
			if (!ptr) ptr = _tcsstr(buffer, _T("-"));
			if (!ptr) ptr = _tcsstr(buffer, _T(":"));
			if (ptr)
			{
				*ptr = 0;
				*x = (float)_ttof(buffer);
				*y = (float)_ttof(ptr + 1);
				if ((*x >= 0.25f) && (*y < 0.25f)) *y = *x;
				return;
			}
			else
			{
				*x = (float)_ttof(buffer);
				*y = (float)_ttof(buffer);
				return;
			}
		}
	}
}

float GetAspectCombo(HWND hWnd, int DlgItem, float *mask)
{
	TCHAR buffer[32];
	TCHAR *ptr;
	float numerator, denominator;
	GetDlgItemText(hWnd, DlgItem, buffer, 31);
	buffer[31] = 0;
	if (!_tcscmp(buffer, strdefault))
	{
		*mask = 0.0f;
		return 0.0f;
	}
	else
	{
		*mask = 1.0f;
		if (!_tcsicmp(buffer, _T("Default"))) return 0.0f;
		else
		{
			// Check for colon
			ptr = _tcsstr(buffer, _T(":"));
			if (ptr)
			{
				*ptr = 0;
				numerator = (float)_ttof(buffer);
				denominator = (float)_ttof(ptr + 1);
				return numerator / denominator;
			}
			else return (float)_ttof(buffer);
		}
	}
}

void GetText(HWND hWnd, int DlgItem, TCHAR *str, TCHAR *mask)
{
	GetDlgItemText(hWnd,DlgItem,str,MAX_PATH+1);
	if(str[0] == 0) mask[0] = 0;
	else mask[0] = (TCHAR)0xff;
}

void DrawCheck(HDC hdc, BOOL selected, BOOL checked, BOOL grayed, BOOL tristate, RECT *r)
{
	if (grayed)
	{
		if (checked)
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDDISABLED, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDDISABLED, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_CHECKED | DFCS_INACTIVE | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_CHECKED | DFCS_INACTIVE);
			}
		}
		else if (tristate)
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_MIXEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_MIXEDDISABLED, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_MIXEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_MIXEDDISABLED, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTON3STATE | DFCS_CHECKED | DFCS_INACTIVE | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTON3STATE | DFCS_CHECKED | DFCS_INACTIVE);
			}
		}
		else
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDDISABLED, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDDISABLED, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_INACTIVE | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_INACTIVE);
			}
		}
	}
	else
	{
		if (checked)
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDNORMAL, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_CHECKEDNORMAL, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_CHECKED | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_CHECKED);
			}
		}
		else if (tristate)
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_MIXEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_MIXEDNORMAL, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_MIXEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_MIXEDNORMAL, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTON3STATE | DFCS_CHECKED | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTON3STATE | DFCS_CHECKED);
			}
		}
		else
		{
			if (usedarkmode && hThemeChecks)
			{
				if (selected)
					_DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeChecks, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDNORMAL, r, NULL);
			}
			else if (hThemeDisplay)
			{
				if (selected)
					_DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDHOT, r, NULL);
				else _DrawThemeBackground(hThemeDisplay, hdc, BS_AUTOCHECKBOX, CBS_UNCHECKEDNORMAL, r, NULL);
			}
			else
			{
				if (selected)
					DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK | DFCS_HOT);
				else DrawFrameControl(hdc, r, DFC_BUTTON, DFCS_BUTTONCHECK);
			}
		}
	}
}

static int CompareMode(const void *a, const void *b)
{
	DEVMODE *modea, *modeb;
	modea = (DEVMODE*)a;
	modeb = (DEVMODE*)b;
	if (modea->dmPelsWidth < modeb->dmPelsWidth) return -1;
	else if (modea->dmPelsWidth > modeb->dmPelsWidth) return 1;
	if (modea->dmPelsHeight < modeb->dmPelsHeight) return -1;
	else if (modea->dmPelsHeight > modeb->dmPelsHeight) return 1;
	if (modea->dmDisplayFrequency < modeb->dmDisplayFrequency) return -1;
	else if (modea->dmDisplayFrequency > modeb->dmDisplayFrequency) return 1;
	return 0;
}

void DiscardDuplicateModes(DEVMODE **array, DWORD *count)
{
	DEVMODE *newarray = (DEVMODE *)malloc(sizeof(DEVMODE)*(*count));
	if (!newarray) return;
	DWORD newcount = 0;
	bool match;
	for (DWORD x = 0; x < (*count); x++)
	{
		match = false;
		memcpy(&newarray[newcount], &(*array)[x], sizeof(DEVMODE));
		for (int y = newcount; y > 0; y--)
		{
			if ((*array)[x].dmDisplayFrequency == newarray[y - 1].dmDisplayFrequency &&
				(*array)[x].dmPelsWidth == newarray[y - 1].dmPelsWidth &&
				(*array)[x].dmPelsHeight == newarray[y - 1].dmPelsHeight)
			{
				match = true;
				break;
			}
		}
		if (!match) newcount++;
	}
	DEVMODE *newarray2 = (DEVMODE*)realloc(newarray, sizeof(DEVMODE)*newcount);
	if (newarray2) newarray = newarray2;
	free(*array);
	*array = newarray;
	*count = newcount;
}

LRESULT CALLBACK ModeListCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	DEVMODE mode;
	DEVMODE *modes;
	DEVMODE *tmpmodes;
	DWORD modenum;
	DWORD modemax;
	TCHAR str[64];
	TCHAR *ptr;
	DWORD i;
	RECT r;
	switch (Msg)
	{
	case WM_INITDIALOG:
		EnableDarkModeForModeListDialog(hWnd);
		modenum = 0;
		modemax = 128;
		modes = (DEVMODE*)malloc(128 * sizeof(DEVMODE));
		while (EnumDisplaySettings(NULL, modenum++, &mode))
		{
			modes[modenum - 1] = mode;
			if (modenum >= modemax)
			{
				modemax += 128;
				tmpmodes = (DEVMODE*)realloc(modes, modemax * sizeof(DEVMODE));
				if (tmpmodes == NULL)
				{
					free(modes);
					MessageBox(hWnd, _T("Out of memory!"), _T("Fatal error"), MB_OK | MB_ICONSTOP);
					ExitProcess(ERROR_NOT_ENOUGH_MEMORY);
				}
				modes = tmpmodes;
			}
		}
		DiscardDuplicateModes(&modes, &modenum);
		qsort(modes, modenum-1, sizeof(DEVMODE), CompareMode);
		for (i = 0; i < modenum-1; i++)
		{
			ptr = str;
			_itot(modes[i].dmPelsWidth, ptr, 10);
			_tcscat(ptr, _T("x"));
			ptr = _tcschr(ptr, 0);
			_itot(modes[i].dmPelsHeight, ptr, 10);
			_tcscat(ptr, _T(", "));
			ptr = _tcschr(ptr, 0);
			_itot(modes[i].dmDisplayFrequency, ptr, 10);
			_tcscat(ptr, _T("Hz"));
			SendDlgItemMessage(hWnd, IDC_MODELIST, LB_ADDSTRING, 0, (LPARAM)str);
		}
		free(modes);
		return TRUE;
	case WM_CLOSE:
		EndDialog(hWnd, 0);
		return TRUE;
	case WM_SETTINGCHANGE:
		if (lParam)
		{
			if (!_tcscmp((TCHAR*)lParam, _T("ImmersiveColorSet")))
			{
				EnableDarkModeForModeListDialog(hWnd);
				return TRUE;
			}
		}
		return FALSE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkBackground) return (LRESULT)hbrDarkBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darkbackground);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darkbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkBackground);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_MODELIST:
			if ((HIWORD(wParam) == LBN_SELCHANGE))
				EnableWindow(GetDlgItem(hWnd, IDOK), TRUE);
			break;
		case IDOK:
			SendDlgItemMessage(hWnd, IDC_MODELIST, LB_GETTEXT,
				SendDlgItemMessage(hWnd, IDC_MODELIST, LB_GETCURSEL, 0, 0), (LPARAM)str);
			ProcessResolutionString(str);
			EndDialog(hWnd, 1);
			return TRUE;
		case IDCANCEL:
			EndDialog(hWnd, 0);
			return TRUE;
		default:
			break;
		}
		return TRUE;
	default:
		return FALSE;
	}
	return 0;
}

LRESULT CALLBACK DisplayTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	DRAWITEMSTRUCT* drawitem;
	COLORREF OldTextColor, OldBackColor;
	RECT r;
	TCHAR combotext[64];
	TCHAR buttontext[256];
	DWORD cursel;
	HDC hdc;
	HFONT font1, font2;
	SIZE size;
	LPNMCUSTOMDRAW customdraw;
	int i;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (uxtheme) hThemeDisplay = _OpenThemeData(hWnd, L"Button");
		else hThemeDisplay = NULL;
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return FALSE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE);
			hdc = GetDC(hWnd);
			font1 = (HFONT)SendMessage(hWnd, WM_GETFONT, 0, 0);
			font2 = (HFONT)SelectObject(hdc, font1);
			GetTextExtentPoint(hdc, _T(" "), 1, &size);
			SelectObject(hdc, font2);
			ReleaseDC(hWnd, hdc);
			SendDlgItemMessage(hWnd, IDC_COLORDEPTH, CB_SETITEMHEIGHT, -1, size.cy + 2);
			SendDlgItemMessage(hWnd, IDC_EXTRAMODES, CB_SETITEMHEIGHT, -1, size.cy + 2);
			SendDlgItemMessage(hWnd, IDC_COLORDEPTH, CB_SETITEMHEIGHT, 0, _GetSystemMetricsForDpi(SM_CYMENUCHECK, windowdpi));
			SendDlgItemMessage(hWnd, IDC_EXTRAMODES, CB_SETITEMHEIGHT, 0, _GetSystemMetricsForDpi(SM_CYMENUCHECK, windowdpi));
		}
		break;
	case WM_MEASUREITEM:
		switch (wParam)
		{
		case IDC_COLORDEPTH:
		case IDC_EXTRAMODES:
			if (((LPMEASUREITEMSTRUCT)lParam)->itemID == -1)
			{
				hdc = GetDC(hWnd);
				font1 = (HFONT)SendMessage(hWnd, WM_GETFONT, 0, 0);
				font2 = (HFONT)SelectObject(hdc, font1);
				GetTextExtentPoint(hdc, _T(" "), 1, &size);
				SelectObject(hdc, font2);
				ReleaseDC(hWnd, hdc);
				((LPMEASUREITEMSTRUCT)lParam)->itemHeight = size.cy + 2;
			}
			else
			{
				((LPMEASUREITEMSTRUCT)lParam)->itemHeight = _GetSystemMetricsForDpi(SM_CYMENUCHECK,windowdpi);
				((LPMEASUREITEMSTRUCT)lParam)->itemWidth = _GetSystemMetricsForDpi(SM_CXMENUCHECK,windowdpi);
			}
			break;
		default:
			break;
		}
	case WM_NOTIFY:
		if (!usedarkmode) return DefWindowProc(hWnd, Msg, wParam, lParam);
		customdraw = (LPNMCUSTOMDRAW)lParam;
		if (customdraw->hdr.code == NM_CUSTOMDRAW)
		{
			if ((customdraw->hdr.idFrom == IDC_COLOR) || (customdraw->hdr.idFrom == IDC_SINGLEBUFFER) ||
				(customdraw->hdr.idFrom == IDC_SETDISPLAYCONFIG))
			{
				switch(customdraw->dwDrawStage)
				{
				case CDDS_PREERASE:
					r = customdraw->rc;
					r.left += dpiscale(16);
					FillRect(customdraw->hdc, &r, hbrDarkTabBackground);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_NOTIFYPOSTERASE);
					return TRUE;
				case CDDS_PREPAINT:
					if(_wine_get_version) return DefWindowProc(hWnd, Msg, wParam, lParam);
					SetTextColor(customdraw->hdc, RGB(255, 255, 255));
					SetBkMode(customdraw->hdc, TRANSPARENT);
					GetWindowText(customdraw->hdr.hwndFrom, buttontext, 256);
					r = customdraw->rc;
					r.left += dpiscale(16);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
					if ((customdraw->uItemState & CDIS_FOCUS) && (customdraw->uItemState & CDIS_SHOWKEYBOARDCUES))
						DrawFocusRect(customdraw->hdc, &r);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
					return TRUE;
				default:
					break;
				}
			}
		}
		break;
	case WM_DRAWITEM:
		if(createdialoglock) break;
		drawitem = (DRAWITEMSTRUCT*)lParam;
		switch (wParam)
		{
		case IDC_COLOR:
		case IDC_SINGLEBUFFER:
		case IDC_SETDISPLAYCONFIG:
			FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkTabBackground);
			break;
		case IDC_COLORDEPTH:
			OldTextColor = GetTextColor(drawitem->hDC);
			OldBackColor = GetBkColor(drawitem->hDC);
			if ((drawitem->itemState & ODS_SELECTED) && !(drawitem->itemState & ODS_COMBOBOXEDIT))
			{
				SetTextColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
				SetBkColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHT));
				FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_HIGHLIGHT + 1));
			}
			else ExtTextOut(drawitem->hDC, 0, 0, ETO_OPAQUE, &drawitem->rcItem, NULL, 0, NULL);
			memcpy(&r, &drawitem->rcItem, sizeof(RECT));
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
			{
				r.left = r.left + 2;
				r.right = r.left + _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi);
				if (drawitem->itemID == 5)
				{
					if(!cfgdata.selectedmask->AddColorDepths)
						DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, TRUE, FALSE, FALSE, &r);
					else DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, FALSE, FALSE, FALSE, &r);
				}
				else
				{
					if ((cfgdata.selectedcfg->AddColorDepths >> drawitem->itemID) & 1)
						DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, TRUE, !cfgdata.selectedmask->AddColorDepths, FALSE, &r);
					else DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, FALSE, !cfgdata.selectedmask->AddColorDepths, FALSE, &r);
				}
				drawitem->rcItem.left += _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi) + 5;
			}
			combotext[0] = 0;
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
				SendDlgItemMessage(hWnd, IDC_COLORDEPTH, CB_GETLBTEXT, drawitem->itemID, (LPARAM)combotext);
			else
			{
				if(!cfgdata.selectedmask->AddColorDepths) _tcscpy(combotext, strdefault);
				else _tcscpy(combotext, colormodes[cfgdata.selectedcfg->AddColorDepths & 31]);
			}
			DrawText(drawitem->hDC, combotext, (int)_tcslen(combotext), &drawitem->rcItem,
				DT_LEFT | DT_SINGLELINE | DT_VCENTER);
			SetTextColor(drawitem->hDC, OldTextColor);
			SetBkColor(drawitem->hDC, OldBackColor);
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
				drawitem->rcItem.left -= _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi) + 5;
			if (drawitem->itemState & ODS_FOCUS) DrawFocusRect(drawitem->hDC, &drawitem->rcItem);
			DefWindowProc(hWnd, Msg, wParam, lParam);
			break;
		case IDC_EXTRAMODES:
			OldTextColor = GetTextColor(drawitem->hDC);
			OldBackColor = GetBkColor(drawitem->hDC);
			if ((drawitem->itemState & ODS_SELECTED) && !(drawitem->itemState & ODS_COMBOBOXEDIT))
			{
				SetTextColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
				SetBkColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHT));
				FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_HIGHLIGHT + 1));
			}
			else ExtTextOut(drawitem->hDC, 0, 0, ETO_OPAQUE, &drawitem->rcItem, NULL, 0, NULL);
			memcpy(&r, &drawitem->rcItem, sizeof(RECT));
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
			{
				r.left = r.left + 2;
				r.right = r.left + _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi);
				if (drawitem->itemID == 8)
				{
					if (!cfgdata.selectedmask->AddModes)
						DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, TRUE, FALSE, FALSE, &r);
					else DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, FALSE, FALSE, FALSE, &r);
				}
				else
				{
					if ((cfgdata.selectedcfg->AddModes >> drawitem->itemID) & 1)
						DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, TRUE, !cfgdata.selectedmask->AddModes, FALSE, &r);
					else DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, FALSE, !cfgdata.selectedmask->AddModes, FALSE, &r);
				}
				drawitem->rcItem.left += _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi) + 5;
			}
			combotext[0] = 0;
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
				SendDlgItemMessage(hWnd, IDC_EXTRAMODES, CB_GETLBTEXT, drawitem->itemID, (LPARAM)combotext);
			else
			{
				if (!cfgdata.selectedmask->AddModes) _tcscpy(combotext, strdefault);
				else
				{
					switch (cfgdata.selectedcfg->AddModes)
					{
					case 0:
						_tcscpy(combotext, _T("None"));
						break;
					case 1:
						_tcscpy(combotext, extramodes[0]);
						break;
					case 2:
						_tcscpy(combotext, extramodes[1]);
						break;
					case 4:
						_tcscpy(combotext, extramodes[2]);
						break;
					case 8:
						_tcscpy(combotext, extramodes[3]);
						break;
					case 16:
						_tcscpy(combotext, extramodes[4]);
						break;
					case 32:
						_tcscpy(combotext, extramodes[5]);
						break;
					case 64:
						_tcscpy(combotext, extramodes[6]);
						break;
					case 128:
						_tcscpy(combotext, extramodes[7]);
					break;
					default:
						_tcscpy(combotext, _T("Multiple selections"));
					}
				}
			}
			DrawText(drawitem->hDC, combotext, (int)_tcslen(combotext), &drawitem->rcItem,
				DT_LEFT | DT_SINGLELINE | DT_VCENTER);
			SetTextColor(drawitem->hDC, OldTextColor);
			SetBkColor(drawitem->hDC, OldBackColor);
			if (drawitem->itemID != -1 && !(drawitem->itemState & ODS_COMBOBOXEDIT))
				drawitem->rcItem.left -= _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi) + 5;
			if (drawitem->itemState & ODS_FOCUS) DrawFocusRect(drawitem->hDC, &drawitem->rcItem);
			DefWindowProc(hWnd, Msg, wParam, lParam);
			break;
		default:
			break;
		}
	case WM_THEMECHANGED:
		if (uxtheme)
		{
			if (hThemeDisplay) _CloseThemeData(hThemeDisplay);
			hThemeDisplay = _OpenThemeData(hWnd, L"Button");
		}
		break;
	case WM_COMMAND:
	{
		switch (LOWORD(wParam))
		{
		case IDC_COLORDEPTH:
			if (HIWORD(wParam) == CBN_SELENDOK)
			{
				if (ColorDepth_Dropdown)
				{
					cursel = (DWORD)SendDlgItemMessage(hWnd, IDC_COLORDEPTH, CB_GETCURSEL, 0, 0);
					if (cursel == 5)
					{
						if (cfgdata.selectedmask->AddColorDepths) cfgdata.selectedmask->AddColorDepths = 0;
						else cfgdata.selectedmask->AddColorDepths = 1;
					}
					else
					{
						if (!cfgdata.selectedmask->AddColorDepths) cfgdata.selectedmask->AddColorDepths = 1;
						i = ((cfgdata.selectedcfg->AddColorDepths >> cursel) & 1);
						if (i) cfgdata.selectedcfg->AddColorDepths &= ~(1 << cursel);
						else cfgdata.selectedcfg->AddColorDepths |= 1 << cursel;
					}
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
					cfgdata.modelistdirty = TRUE;
				}
			}
			if (HIWORD(wParam) == CBN_DROPDOWN)
			{
				ColorDepth_Dropdown = TRUE;
			}
			if (HIWORD(wParam) == CBN_CLOSEUP)
			{
				ColorDepth_Dropdown = FALSE;
			}
			break;
		case IDC_EXTRAMODES:
			if (HIWORD(wParam) == CBN_SELENDOK)
			{
				if (ExtraModes_Dropdown)
				{
					cursel = (DWORD)SendDlgItemMessage(hWnd, IDC_EXTRAMODES, CB_GETCURSEL, 0, 0);
					if (cursel == 8)
					{
						if (cfgdata.selectedmask->AddModes) cfgdata.selectedmask->AddModes = 0;
						else cfgdata.selectedmask->AddModes = 1;
					}
					else
					{
						if (!cfgdata.selectedmask->AddModes) cfgdata.selectedmask->AddModes = 1;
						i = ((cfgdata.selectedcfg->AddModes >> cursel) & 1);
						if (i) cfgdata.selectedcfg->AddModes &= ~(1 << cursel);
						else cfgdata.selectedcfg->AddModes |= 1 << cursel;
					}
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
					cfgdata.modelistdirty = TRUE;
				}
			}
			if (HIWORD(wParam) == CBN_DROPDOWN)
			{
				ExtraModes_Dropdown = TRUE;
			}
			if (HIWORD(wParam) == CBN_CLOSEUP)
			{
				ExtraModes_Dropdown = FALSE;
			}
			break;
		case IDC_VIDMODE:
			cfgdata.selectedcfg->scaler = GetCombo(hWnd, IDC_VIDMODE, &cfgdata.selectedmask->scaler);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			cfgdata.modelistdirty = TRUE;
			if (cfgdata.selectedcfg->scaler == 8)
			{
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABEL), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABELX), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABELY), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALEX), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALEY), TRUE);
			}
			else
			{
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABEL), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABELX), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALELABELY), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALEX), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_FIXEDSCALEY), FALSE);
			}
			if ((cfgdata.selectedcfg->scaler == 9) || (cfgdata.selectedcfg->scaler == 10))
			{
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMMODELABEL), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMMODE), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_SETMODE), TRUE);
			}
			else
			{
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMMODELABEL), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMMODE), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_SETMODE), FALSE);
			}
			break;
		case IDC_FIXEDSCALEX:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->DisplayMultiplierX = GetFloat(hWnd, IDC_FIXEDSCALEX, &cfgdata.selectedmask->DisplayMultiplierX);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetFloat3place(hWnd, IDC_FIXEDSCALEX, cfgdata.selectedcfg->DisplayMultiplierX, cfgdata.selectedmask->DisplayMultiplierX);
			}
			break;
		case IDC_FIXEDSCALEY:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->DisplayMultiplierY = GetFloat(hWnd, IDC_FIXEDSCALEY, &cfgdata.selectedmask->DisplayMultiplierY);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetFloat3place(hWnd, IDC_FIXEDSCALEY, cfgdata.selectedcfg->DisplayMultiplierY, cfgdata.selectedmask->DisplayMultiplierY);
			}
			break;
		case IDC_CUSTOMMODE:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					GetResolution(hWnd, IDC_CUSTOMMODE, cfgdata.selectedcfg, cfgdata.selectedmask);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetResolution(hWnd, IDC_CUSTOMMODE, cfgdata.selectedcfg, cfgdata.selectedmask);
			}
			break;
		case IDC_SETMODE:
		{
			if (DialogBox(hinstance, MAKEINTRESOURCE(IDD_MODELIST), hWnd, (DLGPROC)ModeListCallback))
				SetResolution(hWnd, IDC_CUSTOMMODE, cfgdata.selectedcfg, cfgdata.selectedmask);
		}
		case IDC_SCALE:
			cfgdata.selectedcfg->scalingfilter = GetCombo(hWnd, IDC_SCALE, &cfgdata.selectedmask->scalingfilter);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_ASPECT:
			if (HIWORD(wParam) == CBN_KILLFOCUS)
			{
				cfgdata.selectedcfg->aspect = GetAspectCombo(hWnd, IDC_ASPECT, &cfgdata.selectedmask->aspect);
				SetAspectCombo(hWnd, IDC_ASPECT, cfgdata.selectedcfg->aspect, (DWORD)cfgdata.selectedmask->aspect, cfgdata.tristate);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
			}
			else if (HIWORD(wParam) == CBN_SELCHANGE)
			{
				cfgdata.selectedcfg->aspect = GetAspectCombo(hWnd, IDC_ASPECT, &cfgdata.selectedmask->aspect);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
			}
			break;
		case IDC_SORTMODES:
			cfgdata.selectedcfg->SortModes = GetCombo(hWnd, IDC_SORTMODES, &cfgdata.selectedmask->SortModes);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			cfgdata.modelistdirty = TRUE;
			break;
		case IDC_DPISCALE:
			cfgdata.selectedcfg->DPIScale = GetCombo(hWnd, IDC_DPISCALE, &cfgdata.selectedmask->DPIScale);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_VSYNC:
			cfgdata.selectedcfg->vsync = GetCombo(hWnd, IDC_VSYNC, &cfgdata.selectedmask->vsync);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_FULLMODE:
			cfgdata.selectedcfg->fullmode = GetCombo(hWnd, IDC_FULLMODE, &cfgdata.selectedmask->fullmode);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_WINDOWSCALE:
			if (HIWORD(wParam) == CBN_KILLFOCUS)
			{
				GetWindowScaleCombo(hWnd, IDC_WINDOWSCALE, &cfgdata.selectedcfg->WindowScaleX, &cfgdata.selectedcfg->WindowScaleY,
					&cfgdata.selectedmask->WindowScaleX, &cfgdata.selectedmask->WindowScaleY);
				SetWindowScaleCombo(hWnd, IDC_WINDOWSCALE, cfgdata.selectedcfg->WindowScaleX, cfgdata.selectedcfg->WindowScaleY,
					(DWORD)cfgdata.selectedmask->WindowScaleX, (DWORD)cfgdata.selectedmask->WindowScaleY, cfgdata.tristate);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				cfgdata.modelistdirty = TRUE;
			}
			else if (HIWORD(wParam) == CBN_SELCHANGE)
			{
				GetWindowScaleCombo(hWnd, IDC_WINDOWSCALE, &cfgdata.selectedcfg->WindowScaleX, &cfgdata.selectedcfg->WindowScaleY,
					&cfgdata.selectedmask->WindowScaleX, &cfgdata.selectedmask->WindowScaleY);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				cfgdata.modelistdirty = TRUE;
			}
			break;
		case IDC_DARKMODE:
			cfgdata.selectedcfg->DarkMode = GetCombo(hWnd, IDC_DARKMODE, &cfgdata.selectedmask->DarkMode);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_WINDOWCORNER:
			cfgdata.selectedcfg->WindowCorner = GetCombo(hWnd, IDC_WINDOWCORNER, &cfgdata.selectedmask->WindowCorner);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_COLOR:
			cfgdata.selectedcfg->colormode = GetCheck(hWnd, IDC_COLOR, &cfgdata.selectedmask->colormode);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_SINGLEBUFFER:
			cfgdata.selectedcfg->SingleBufferDevice = GetCheck(hWnd, IDC_SINGLEBUFFER, &cfgdata.selectedmask->SingleBufferDevice);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_SETDISPLAYCONFIG:
			cfgdata.selectedcfg->UseSetDisplayConfig = GetCheck(hWnd, IDC_SETDISPLAYCONFIG, &cfgdata.selectedmask->UseSetDisplayConfig);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		default:
			break;
		}
	}
	default:
		return FALSE;
	}
	return FALSE;
}

LRESULT CALLBACK EffectsTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return TRUE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
		}
		break;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_POSTSCALE:
			cfgdata.selectedcfg->postfilter = GetCombo(hWnd, IDC_POSTSCALE, &cfgdata.selectedmask->postfilter);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_POSTSCALESIZE:
			if (HIWORD(wParam) == CBN_KILLFOCUS)
			{
				GetPostScaleCombo(hWnd, IDC_POSTSCALESIZE, &cfgdata.selectedcfg->postsizex, &cfgdata.selectedcfg->postsizey,
					&cfgdata.selectedmask->postsizex, &cfgdata.selectedmask->postsizey);
				SetPostScaleCombo(hWnd, IDC_POSTSCALESIZE, cfgdata.selectedcfg->postsizex, cfgdata.selectedcfg->postsizey,
					(DWORD)cfgdata.selectedmask->postsizex, (DWORD)cfgdata.selectedmask->postsizey, cfgdata.tristate);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				cfgdata.modelistdirty = TRUE;
			}
			else if (HIWORD(wParam) == CBN_SELCHANGE)
			{
				GetPostScaleCombo(hWnd, IDC_POSTSCALESIZE, &cfgdata.selectedcfg->postsizex, &cfgdata.selectedcfg->postsizey,
					&cfgdata.selectedmask->postsizex, &cfgdata.selectedmask->postsizey);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				cfgdata.modelistdirty = TRUE;
			}
			break;
		case IDC_PRIMARYSCALE:
			cfgdata.selectedcfg->primaryscale = GetCombo(hWnd, IDC_PRIMARYSCALE, &cfgdata.selectedmask->primaryscale);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			if (cfgdata.selectedcfg->primaryscale == 12)
			{
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABEL), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABELX), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALEX), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABELY), TRUE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALEY), TRUE);
			}
			else
			{
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABEL), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABELX), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALEX), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALELABELY), FALSE);
				EnableWindow(GetDlgItem(hWnd, IDC_CUSTOMSCALEY), FALSE);
			}
			break;
		case IDC_CUSTOMSCALEX:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->primaryscalex = GetFloat(hWnd, IDC_CUSTOMSCALEX, &cfgdata.selectedmask->primaryscalex);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetFloat3place(hWnd, IDC_CUSTOMSCALEX, cfgdata.selectedcfg->primaryscalex, cfgdata.selectedmask->primaryscalex);
			}
			break;
		case IDC_CUSTOMSCALEY:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->primaryscaley = GetFloat(hWnd, IDC_CUSTOMSCALEY, &cfgdata.selectedmask->primaryscaley);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetFloat3place(hWnd, IDC_CUSTOMSCALEY, cfgdata.selectedcfg->primaryscaley, cfgdata.selectedmask->primaryscaley);
			}
			break;
		// Removed for DXGL 0.5.13 release
		/*case IDC_BLTTHRESHOLD:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->BltThreshold = GetInteger(hWnd, IDC_BLTTHRESHOLD, (int*)&cfgdata.selectedmask->BltThreshold, 127, cfgdata.current_app);
					if (cfgdata.selectedcfg->BltThreshold > 255) cfgdata.selectedcfg->BltThreshold = 255;
					SendDlgItemMessage(hWnd, IDC_BLTTHRESHOLDSLIDER, TBM_SETPOS, TRUE, cfgdata.selectedcfg->BltThreshold);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetInteger(hWnd, IDC_BLTTHRESHOLD, cfgdata.selectedcfg->BltThreshold, cfgdata.selectedmask->BltThreshold);
			}
			break;*/
		case IDC_SHADER:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				GetText(hWnd, IDC_SHADER, cfgdata.selectedcfg->shaderfile, cfgdata.selectedmask->shaderfile);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
			}
			break;
		case IDC_BLTFILTER:
			cfgdata.selectedcfg->BltScale = GetCombo(hWnd, IDC_BLTFILTER, &cfgdata.selectedmask->BltScale);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		default:
			break;
		}
	// Removed for DXGL 0.5.13 release
	/* case WM_HSCROLL:
		switch (LOWORD(wParam))
		{
		case TB_ENDTRACK:
		case TB_THUMBTRACK:
		case TB_THUMBPOSITION:
		case TB_BOTTOM:
		case TB_TOP:
		case TB_LINEDOWN:
		case TB_LINEUP:
		case TB_PAGEDOWN:
		case TB_PAGEUP:
			cfgdata.selectedmask->BltThreshold = 1;
			cfgdata.selectedcfg->BltThreshold = SendDlgItemMessage(hWnd, IDC_BLTTHRESHOLDSLIDER, TBM_GETPOS, 0, 0);
			SetInteger(hWnd, IDC_BLTTHRESHOLD, cfgdata.selectedcfg->BltThreshold, cfgdata.selectedmask->BltThreshold);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		default:
			break;
		}
		break;*/
	default:
		return FALSE;
	}
	return TRUE;
}

LRESULT CALLBACK Tab3DCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return TRUE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
		}
		break;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_TEXFILTER:
			cfgdata.selectedcfg->texfilter = GetCombo(hWnd, IDC_TEXFILTER, &cfgdata.selectedmask->texfilter);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_ANISO:
			cfgdata.selectedcfg->anisotropic = GetCombo(hWnd, IDC_ANISO, &cfgdata.selectedmask->anisotropic);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_MSAA:
			cfgdata.selectedcfg->msaa = GetCombo(hWnd, IDC_MSAA, &cfgdata.selectedmask->msaa);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_ASPECT3D:
			cfgdata.selectedcfg->aspect3d = GetCombo(hWnd, IDC_ASPECT3D, &cfgdata.selectedmask->aspect3d);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOWCOLORRENDER:
			cfgdata.selectedcfg->LowColorRendering = GetCombo(hWnd, IDC_LOWCOLORRENDER, &cfgdata.selectedmask->LowColorRendering);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_DITHERING:
			cfgdata.selectedcfg->EnableDithering = GetCombo(hWnd, IDC_DITHERING, &cfgdata.selectedmask->EnableDithering);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LIMITTEXFORMATS:
			cfgdata.selectedcfg->LimitTextureFormats = GetCombo(hWnd, IDC_LIMITTEXFORMATS, &cfgdata.selectedmask->LimitTextureFormats);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;

		default:
			break;
		}
	default:
		return FALSE;
	}
	return TRUE;
}

LRESULT CALLBACK SaveINICallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r;
	BOOL unused;
	DWORD error;
	TCHAR errormsg[2048+MAX_PATH];
	TCHAR buttontext[256];
	LPNMCUSTOMDRAW customdraw;
	switch(Msg)
	{
	case WM_INITDIALOG:
		EnableDarkModeForWriteINIDialog(hWnd);
		SendDlgItemMessage(hWnd, IDC_NOWRITEREGISTRY, BM_SETCHECK, BST_CHECKED, 0);
		SendDlgItemMessage(hWnd, IDC_OVERRIDEREGISTRY, BM_SETCHECK, BST_UNCHECKED, 0);
		SendDlgItemMessage(hWnd, IDC_NOOVERWRITE, BM_SETCHECK, BST_UNCHECKED, 0);
		SendDlgItemMessage(hWnd, IDC_SAVESHA256, BM_SETCHECK, BST_CHECKED, 0);
		SendDlgItemMessage(hWnd, IDC_NOUNINSTALL, BM_SETCHECK, BST_UNCHECKED, 0);
		return TRUE;
	case WM_NOTIFY:
		if (!usedarkmode) return DefWindowProc(hWnd, Msg, wParam, lParam);
		customdraw = (LPNMCUSTOMDRAW)lParam;
		if (customdraw->hdr.code == NM_CUSTOMDRAW)
		{
			if ((customdraw->hdr.idFrom == IDC_NOWRITEREGISTRY) || (customdraw->hdr.idFrom == IDC_OVERRIDEREGISTRY) ||
				(customdraw->hdr.idFrom == IDC_NOOVERWRITE) || (customdraw->hdr.idFrom == IDC_SAVESHA256) ||
				(customdraw->hdr.idFrom == IDC_NOUNINSTALL))
			{
				switch (customdraw->dwDrawStage)
				{
				case CDDS_PREERASE:
					r = customdraw->rc;
					r.left += dpiscale(16);
					FillRect(customdraw->hdc, &r, hbrDarkTabBackground);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_NOTIFYPOSTERASE);
					return TRUE;
				case CDDS_PREPAINT:
					if (_wine_get_version) return DefWindowProc(hWnd, Msg, wParam, lParam);
					SetTextColor(customdraw->hdc, RGB(255, 255, 255));
					SetBkMode(customdraw->hdc, TRANSPARENT);
					GetWindowText(customdraw->hdr.hwndFrom, buttontext, 256);
					r = customdraw->rc;
					r.left += dpiscale(16);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
					if ((customdraw->uItemState & CDIS_FOCUS) && (customdraw->uItemState & CDIS_SHOWKEYBOARDCUES))
						DrawFocusRect(customdraw->hdc, &r);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
					return TRUE;
				default:
					break;
				}
			}
		}
		break;
	case WM_SETTINGCHANGE:
		if (lParam)
		{
			if (!_tcscmp((TCHAR*)lParam, _T("ImmersiveColorSet")))
			{
				EnableDarkModeForWriteINIDialog(hWnd);
				return TRUE;
			}
		}
		return FALSE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkBackground) return (LRESULT)hbrDarkBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darkbackground);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darkbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkBackground);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDOK:
			cfgdata.selectedcfg->NoWriteRegistry = GetCheck(hWnd, IDC_NOWRITEREGISTRY, &unused);
			cfgdata.selectedcfg->OverrideDefaults = GetCheck(hWnd, IDC_OVERRIDEREGISTRY, &unused);
			cfgdata.selectedcfg->NoOverwrite = GetCheck(hWnd, IDC_NOOVERWRITE, &unused);
			cfgdata.selectedcfg->SaveSHA256 = GetCheck(hWnd, IDC_SAVESHA256, &unused);
			cfgdata.selectedcfg->NoUninstall = GetCheck(hWnd, IDC_NOUNINSTALL, &unused);
			error = WriteINI(cfgdata.selectedcfg, cfgdata.selectedmask, cfgdata.apps[cfgdata.current_app].path, hWnd);
			if (error == ERROR_ACCESS_DENIED)
			{
				MessageBox(hWnd, _T("Access denied error writing .ini file.  Please re-launch DXGL Config as Administrator and try again."),
					_T("Error"), MB_OK | MB_ICONWARNING);
			}
			else if (error != ERROR_SUCCESS)
			{
				_tcscpy(errormsg, _T("Error writing .ini file:\r\n"));
				FormatMessage(FORMAT_MESSAGE_FROM_SYSTEM, NULL, error, 0, errormsg + _tcslen(errormsg),
					(DWORD)(2048 - _tcslen(errormsg)), NULL);
				MessageBox(hWnd, errormsg, _T("Error"), MB_OK | MB_ICONERROR);
			}
			else
			{
				_tcscpy(errormsg, _T("Saved dxgl.ini to "));
				_tcscat(errormsg, cfgdata.apps[cfgdata.current_app].path);
				_tcscat(errormsg, _T("\\dxgl.ini"));
				MessageBox(hWnd, errormsg, _T("Notice"), MB_OK | MB_ICONINFORMATION);
			}
			EndDialog(hWnd, IDOK);
			return TRUE;
		case IDCANCEL:
			EndDialog(hWnd, IDCANCEL);
			return TRUE;
		default:
			break;
		}
		return FALSE;
	default:
		return FALSE;
	}
	return TRUE;
}

LRESULT CALLBACK AdvancedTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r;
	LPNMCUSTOMDRAW customdraw;
	TCHAR buttontext[256];
	int result;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return TRUE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
		}
		break;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_NOTIFY:
		if (!usedarkmode) return DefWindowProc(hWnd, Msg, wParam, lParam);
		customdraw = (LPNMCUSTOMDRAW)lParam;
		if (customdraw->hdr.code == NM_CUSTOMDRAW)
		{
			if ((customdraw->hdr.idFrom == IDC_REMEMBERWINDOWPOS) || (customdraw->hdr.idFrom == IDC_REMEMBERWINDOWSIZE) ||
				(customdraw->hdr.idFrom == IDC_WINDOWMAXIMIZED) || (customdraw->hdr.idFrom == IDC_NOAUTOSIZE) ||
				(customdraw->hdr.idFrom == IDC_CAPTUREMOUSE) || (customdraw->hdr.idFrom == IDC_COMREG))
			{
				switch (customdraw->dwDrawStage)
				{
				case CDDS_PREERASE:
					r = customdraw->rc;
					r.left += dpiscale(16);
					FillRect(customdraw->hdc, &r, hbrDarkTabBackground);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_NOTIFYPOSTERASE);
					return TRUE;
				case CDDS_PREPAINT:
					if (_wine_get_version) return DefWindowProc(hWnd, Msg, wParam, lParam);
					SetTextColor(customdraw->hdc, RGB(255, 255, 255));
					SetBkMode(customdraw->hdc, TRANSPARENT);
					GetWindowText(customdraw->hdr.hwndFrom, buttontext, 256);
					r = customdraw->rc;
					r.left += dpiscale(16);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
					if ((customdraw->uItemState & CDIS_FOCUS) && (customdraw->uItemState & CDIS_SHOWKEYBOARDCUES))
						DrawFocusRect(customdraw->hdc, &r);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
					return TRUE;
				default:
					break;
				}
			}
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_TEXTUREFORMAT:
			cfgdata.selectedcfg->TextureFormat = GetCombo(hWnd, IDC_TEXTUREFORMAT, &cfgdata.selectedmask->TextureFormat);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_TEXUPLOAD:
			cfgdata.selectedcfg->TexUpload = GetCombo(hWnd, IDC_TEXUPLOAD, &cfgdata.selectedmask->TexUpload);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_WINDOWPOS:
			cfgdata.selectedcfg->WindowPosition = GetCombo(hWnd, IDC_WINDOWPOS, &cfgdata.selectedmask->WindowPosition);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_REMEMBERWINDOWPOS:
			cfgdata.selectedcfg->RememberWindowPosition = GetCheck(hWnd, IDC_REMEMBERWINDOWPOS, &cfgdata.selectedmask->RememberWindowPosition);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_REMEMBERWINDOWSIZE:
			cfgdata.selectedcfg->RememberWindowSize = GetCheck(hWnd, IDC_REMEMBERWINDOWSIZE, &cfgdata.selectedmask->RememberWindowSize);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_WINDOWX:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->WindowX = GetInteger(hWnd, IDC_WINDOWX, (int*)&cfgdata.selectedmask->WindowX, 0, TRUE);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetInteger(hWnd, IDC_WINDOWX, cfgdata.selectedcfg->WindowX, cfgdata.selectedmask->WindowX);
			}
			break;
		case IDC_WINDOWY:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->WindowY = GetInteger(hWnd, IDC_WINDOWY, (int*)&cfgdata.selectedmask->WindowY, 0, TRUE);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetInteger(hWnd, IDC_WINDOWY, cfgdata.selectedcfg->WindowY, cfgdata.selectedmask->WindowY);
			}
			break;
		case IDC_WINDOWWIDTH:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->WindowWidth = GetInteger(hWnd, IDC_WINDOWWIDTH, (int*)&cfgdata.selectedmask->WindowWidth, 0, TRUE);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetInteger(hWnd, IDC_WINDOWWIDTH, cfgdata.selectedcfg->WindowWidth, cfgdata.selectedmask->WindowWidth);
			}
			break;
		case IDC_WINDOWHEIGHT:
			if (HIWORD(wParam) == EN_CHANGE)
			{
				if (!EditInterlock)
				{
					cfgdata.selectedcfg->WindowHeight = GetInteger(hWnd, IDC_WINDOWHEIGHT, (int*)&cfgdata.selectedmask->WindowHeight, 0, TRUE);
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
			}
			if (HIWORD(wParam) == EN_KILLFOCUS)
			{
				SetInteger(hWnd, IDC_WINDOWHEIGHT, cfgdata.selectedcfg->WindowHeight, cfgdata.selectedmask->WindowHeight);
			}
			break;
		case IDC_WINDOWMAXIMIZED:
			cfgdata.selectedcfg->WindowMaximized = GetCheck(hWnd, IDC_WINDOWMAXIMIZED, &cfgdata.selectedmask->WindowMaximized);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_NOAUTOSIZE:
			cfgdata.selectedcfg->NoResizeWindow = GetCheck(hWnd, IDC_NOAUTOSIZE, &cfgdata.selectedmask->NoResizeWindow);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_CAPTUREMOUSE:
			cfgdata.selectedcfg->CaptureMouse = GetCheck(hWnd, IDC_CAPTUREMOUSE, &cfgdata.selectedmask->CaptureMouse);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_COMREG:
			if (comlevel == 3)
			{
				result = MessageBox(hWnd, _T("Custom settings have been detected for COM registration.  \
Continuing will overwrite the settings.  Would you like to continue?"), _T("Warning"), MB_ICONEXCLAMATION | MB_YESNO);
			}
			else result = IDYES;
			if (result == IDNO) break;
			if (comlevel > 1)
			{
				comlevel = 1;
				SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETSTYLE, BS_AUTOCHECKBOX, TRUE);
				SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETCHECK, BST_CHECKED, 0);
			}
			else
			{
				result = (int)SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_GETCHECK, 0, 0);
				if (result == BST_CHECKED) comlevel = 1;
				else if (result == BST_UNCHECKED) comlevel = 0;
			}
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_WRITEINI:
			DialogBox(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_SAVEINI), hWnd, (DLGPROC)SaveINICallback);
			break;
		default:
			break;
		}
	default:
		return FALSE;
	}
	return TRUE;
}

void ReadDebugItem(int item, BOOL *value, BOOL *mask)
{
	switch (item)
	{
	case 0:
		*value = cfgdata.selectedcfg->DebugNoExtFramebuffer;
		*mask = cfgdata.selectedmask->DebugNoExtFramebuffer;
		break;
	case 1:
		*value = cfgdata.selectedcfg->DebugNoArbFramebuffer;
		*mask = cfgdata.selectedmask->DebugNoArbFramebuffer;
		break;
	case 2:
		*value = cfgdata.selectedcfg->DebugNoES2Compatibility;
		*mask = cfgdata.selectedmask->DebugNoES2Compatibility;
		break;
	case 3:
		*value = cfgdata.selectedcfg->DebugNoExtDirectStateAccess;
		*mask = cfgdata.selectedmask->DebugNoExtDirectStateAccess;
		break;
	case 4:
		*value = cfgdata.selectedcfg->DebugNoArbDirectStateAccess;
		*mask = cfgdata.selectedmask->DebugNoArbDirectStateAccess;
		break;
	case 5:
		*value = cfgdata.selectedcfg->DebugNoSamplerObjects;
		*mask = cfgdata.selectedmask->DebugNoSamplerObjects;
		break;
	case 6:
		*value = cfgdata.selectedcfg->DebugNoGpuShader4;
		*mask = cfgdata.selectedmask->DebugNoGpuShader4;
		break;
	case 7:
		*value = cfgdata.selectedcfg->DebugNoGLSL130;
		*mask = cfgdata.selectedmask->DebugNoGLSL130;
		break;
	case 8:
		*value = cfgdata.selectedcfg->DebugUploadAfterUnlock;
		*mask = cfgdata.selectedmask->DebugUploadAfterUnlock;
		break;
	case 9:
		*value = cfgdata.selectedcfg->DebugNoMouseHooks;
		*mask = cfgdata.selectedmask->DebugNoMouseHooks;
		break;
	case 10:
		*value = cfgdata.selectedcfg->DebugNoPaletteRedraw;
		*mask = cfgdata.selectedmask->DebugNoPaletteRedraw;
		break;
	case 11:
		*value = cfgdata.selectedcfg->DebugBlendDestColorKey;
		*mask = cfgdata.selectedmask->DebugBlendDestColorKey;
		break;
	/*case 12:
		*value = cfgdata.selectedcfg->DebugDisableErrors;
		*mask = cfgdata.selectedmask->DebugDisableErrors;
		break;*/
	default:
		*value = FALSE;
		*mask = FALSE;
		break;
	}
}

void WriteDebugItem(int item, BOOL value, BOOL mask)
{
	switch (item)
	{
	case 0:
		cfgdata.selectedcfg->DebugNoExtFramebuffer = value;
		cfgdata.selectedmask->DebugNoExtFramebuffer = mask;
		break;
	case 1:
		cfgdata.selectedcfg->DebugNoArbFramebuffer = value;
		cfgdata.selectedmask->DebugNoArbFramebuffer = mask;
		break;
	case 2:
		cfgdata.selectedcfg->DebugNoES2Compatibility = value;
		cfgdata.selectedmask->DebugNoES2Compatibility = mask;
		break;
	case 3:
		cfgdata.selectedcfg->DebugNoExtDirectStateAccess = value;
		cfgdata.selectedmask->DebugNoExtDirectStateAccess = mask;
		break;
	case 4:
		cfgdata.selectedcfg->DebugNoArbDirectStateAccess = value;
		cfgdata.selectedmask->DebugNoArbDirectStateAccess = mask;
		break;
	case 5:
		cfgdata.selectedcfg->DebugNoSamplerObjects = value;
		cfgdata.selectedmask->DebugNoSamplerObjects = mask;
		break;
	case 6:
		cfgdata.selectedcfg->DebugNoGpuShader4 = value;
		cfgdata.selectedmask->DebugNoGpuShader4 = mask;
		break;
	case 7:
		cfgdata.selectedcfg->DebugNoGLSL130 = value;
		cfgdata.selectedmask->DebugNoGLSL130 = mask;
		break;
	case 8:
		cfgdata.selectedcfg->DebugUploadAfterUnlock = value;
		cfgdata.selectedmask->DebugUploadAfterUnlock = mask;
		break;
	case 9:
		cfgdata.selectedcfg->DebugNoMouseHooks = value;
		cfgdata.selectedmask->DebugNoMouseHooks = mask;
		break;
	case 10:
		cfgdata.selectedcfg->DebugNoPaletteRedraw = value;
		cfgdata.selectedmask->DebugNoPaletteRedraw = mask;
		break;
	case 11:
		cfgdata.selectedcfg->DebugBlendDestColorKey = value;
		cfgdata.selectedmask->DebugBlendDestColorKey = mask;
		break;
	/*case 12:
		cfgdata.selectedcfg->DebugDisableErrors = value;
		cfgdata.selectedmask->DebugDisableErrors = mask;
		break;*/
	default:
		break;
	}
}
LRESULT CALLBACK DebugListCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	WNDPROC oldproc;
	BOOL debugvalue, debugmask;
	DWORD item;
	oldproc = (WNDPROC)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	if (Msg == WM_KEYDOWN)
	{
		if (wParam == VK_SPACE)
		{
			item = (DWORD)SendMessage(hWnd, LB_GETCURSEL, 0, 0);
			ReadDebugItem(item, &debugvalue, &debugmask);
			if (cfgdata.tristate)
			{
				if (debugvalue && debugmask)
				{
					debugvalue = FALSE;
					debugmask = FALSE;
				}
				else if (!debugmask)
				{
					debugvalue = FALSE;
					debugmask = TRUE;
				}
				else
				{
					debugvalue = TRUE;
					debugmask = TRUE;
				}
			}
			else
			{
				if (debugvalue)
					debugvalue = FALSE;
				else debugvalue = TRUE;
			}
			WriteDebugItem(item, debugvalue, debugmask);
			RedrawWindow(hWnd, NULL, NULL, RDW_INVALIDATE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
		}
		return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
	}
	else return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
}

LRESULT CALLBACK DebugTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	TCHAR str[64];
	RECT r;
	DRAWITEMSTRUCT* drawitem;
	COLORREF OldTextColor, OldBackColor;
	BOOL debugvalue, debugmask;
	DWORD item;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_DEBUGLIST), GWLP_USERDATA,
			(LONG_PTR)GetWindowLongPtr(GetDlgItem(hWnd, IDC_DEBUGLIST), GWLP_WNDPROC));
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_DEBUGLIST), GWLP_WNDPROC, (LONG_PTR)DebugListCallback);
		return TRUE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_MEASUREITEM:
		switch (wParam)
		{
		case IDC_DEBUGLIST:
			((LPMEASUREITEMSTRUCT)lParam)->itemHeight = _GetSystemMetricsForDpi(SM_CYMENUCHECK, windowdpi);
			((LPMEASUREITEMSTRUCT)lParam)->itemWidth = _GetSystemMetricsForDpi(SM_CXMENUCHECK, windowdpi);
			break;
		default:
			break;
		}
		break;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
			SendDlgItemMessage(hWnd, IDC_DEBUGLIST, LB_SETITEMHEIGHT, 0, _GetSystemMetricsForDpi(SM_CYMENUCHECK, windowdpi));
			SendDlgItemMessage(hWnd, IDC_DEBUGLIST, WM_VSCROLL, SB_ENDSCROLL, 0);
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_DEBUGLIST:
			if ((HIWORD(wParam) == LBN_SELCHANGE) || (HIWORD(wParam) == LBN_DBLCLK))
			{
				if((GetAsyncKeyState(VK_UP) & 0x8000) || (GetAsyncKeyState(VK_DOWN) & 0x8000) || 
					(GetAsyncKeyState(VK_PRIOR) & 0x8000) || (GetAsyncKeyState(VK_NEXT) & 0x8000) || 
					(GetAsyncKeyState(VK_HOME) & 0x8000) || (GetAsyncKeyState(VK_END) & 0x8000)) break;
				item = (DWORD)SendDlgItemMessage(hWnd, IDC_DEBUGLIST, LB_GETCURSEL, 0, 0);
				ReadDebugItem(item, &debugvalue, &debugmask);
				if (cfgdata.tristate)
				{
					if (debugvalue && debugmask)
					{
						debugvalue = FALSE;
						debugmask = FALSE;
					}
					else if (!debugmask)
					{
						debugvalue = FALSE;
						debugmask = TRUE;
					}
					else
					{
						debugvalue = TRUE;
						debugmask = TRUE;
					}
				}
				else
				{
					if (debugvalue)
						debugvalue = FALSE;
					else debugvalue = TRUE;
				}
				WriteDebugItem(item, debugvalue, debugmask);
				RedrawWindow(GetDlgItem(hWnd, IDC_DEBUGLIST), NULL, NULL, RDW_INVALIDATE);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
			}
			break;
		case IDC_GLVERSION:
			GetGLCombo(hWnd, IDC_GLVERSION, &cfgdata.selectedcfg->DebugMaxGLVersionMajor, &cfgdata.selectedcfg->DebugMaxGLVersionMinor,
				&cfgdata.selectedmask->DebugMaxGLVersionMajor, &cfgdata.selectedmask->DebugMaxGLVersionMinor);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		default:
			break;
		}
	case WM_DRAWITEM:
		drawitem = (DRAWITEMSTRUCT*)lParam;
		switch (wParam)
		{
		case IDC_DEBUGLIST:
			OldTextColor = GetTextColor(drawitem->hDC);
			OldBackColor = GetBkColor(drawitem->hDC);
			if((drawitem->itemState & ODS_SELECTED))
			{
				if (usedarkmode)
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darkhighlight);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkHighlight);
				}
				else
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHT));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_HIGHLIGHT + 1));
				}
			}
			else
			{
				if (usedarkmode)
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darktabbackground);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkTabBackground);
				}
				else
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_WINDOWTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_WINDOW));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_WINDOW + 1));
				}
			}
			memcpy(&r, &drawitem->rcItem, sizeof(RECT));
			r.left = r.left + 2;
			r.right = r.left + GetSystemMetrics(SM_CXMENUCHECK);
			ReadDebugItem(drawitem->itemID, &debugvalue, &debugmask);
			DrawCheck(drawitem->hDC, drawitem->itemState & ODS_SELECTED, debugvalue, FALSE, !debugmask, &r);
			drawitem->rcItem.left += GetSystemMetrics(SM_CXSMICON)+5;
			SendDlgItemMessage(hWnd, IDC_DEBUGLIST, LB_GETTEXT, drawitem->itemID, (LPARAM)str);
			DrawText(drawitem->hDC, str, (int)_tcslen(str), &drawitem->rcItem,
				DT_LEFT | DT_SINGLELINE | DT_VCENTER);
			drawitem->rcItem.left -= GetSystemMetrics(SM_CXSMICON)+5;
			if (drawitem->itemState & ODS_FOCUS) DrawFocusRect(drawitem->hDC, &drawitem->rcItem);
			SetTextColor(drawitem->hDC,OldTextColor);
			SetBkColor(drawitem->hDC,OldBackColor);
			DefWindowProc(hWnd,Msg,wParam,lParam);
			break;
		default:
			break;
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

LPCTSTR strDisabled = _T("Disabled");
LPCTSTR strEnabled = _T("Enabled");
LPCTSTR strExpandViewport[] =
{
	_T("512x448 to 640x480"),
	_T("512x480 to 640x480")
};
LPCTSTR strViewportCompare[] =
{
	_T("Match color"),
	_T("Color less than or equal"),
	_T("Color greater than or equal"),
	_T("Match palette entry"),
	_T("Palette less than or equal"),
	_T("Palette greater than or equal"),
	_T("Match 3 palette entries (8-bit only)")
};
LPCTSTR strUnknown = _T("Unknown");

void UpdateHacksControl(HWND hWnd, int DlgItem, int item)
{
	switch (item)
	{
	case 0:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strDisabled);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strEnabled);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackCrop640480to640400, cfgdata.selectedmask->HackCrop640480to640400, cfgdata.tristate);
		break;
	case 1:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strDisabled);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strExpandViewport[0]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strExpandViewport[1]);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackAutoExpandViewport, cfgdata.selectedmask->HackAutoExpandViewport, cfgdata.tristate);
		break;
	case 2:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[0]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[1]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[2]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[3]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[4]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[5]);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strViewportCompare[6]);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackAutoExpandViewportCompare, cfgdata.selectedmask->HackAutoExpandViewportCompare, cfgdata.tristate);
		break;
	case 3:
		SetRGBHex(hWnd, DlgItem, cfgdata.selectedcfg->HackAutoExpandViewportValue, cfgdata.selectedmask->HackAutoExpandViewportValue);
		break;
	case 4:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strDisabled);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strEnabled);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackNoTVRefresh, cfgdata.selectedmask->HackNoTVRefresh, cfgdata.tristate);
		break;
	case 5:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strDisabled);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strEnabled);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackSetCursor, cfgdata.selectedmask->HackSetCursor, cfgdata.tristate);
		break;
	case 6:
		SetInteger(hWnd, DlgItem, cfgdata.selectedcfg->HackPaletteDelay, cfgdata.selectedmask->HackPaletteDelay);
		break;
	case 7:
		SendDlgItemMessage(hWnd, DlgItem, CB_RESETCONTENT, 0, 0);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strDisabled);
		SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strEnabled);
		if (cfgdata.tristate) SendDlgItemMessage(hWnd, DlgItem, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SetCombo(hWnd, DlgItem, cfgdata.selectedcfg->HackPaletteVsync, cfgdata.selectedmask->HackPaletteVsync, cfgdata.tristate);
		break;
	default:
		break;
	}
}

static ULONGLONG getcoremask(int cores)
{
	if (cores > 64) return 0xFFFFFFFFFFFFFFFFi64;
	return (ULONGLONG)0xFFFFFFFFFFFFFFFFi64 >> (64-cores);
}

static int popcount(ULONGLONG value)
{
	int count = 0;
	while (value > 0)
	{
		value &= (value - 1);
		count++;
	}
	return (int)count;
}

void DrawHacksItemText(HDC hdc, RECT *r, int item)
{
	int cores;
	ULONGLONG coremask;
	LPCTSTR str = strUnknown;
	TCHAR buffer[33];
	switch (item)
	{
	case 0:
		if (!cfgdata.selectedmask->HackCrop640480to640400) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackCrop640480to640400) str = strEnabled;
			else str = strDisabled;
		}
		break;
	case 1:
		if (!cfgdata.selectedmask->HackAutoExpandViewport) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackAutoExpandViewport > 2) str = strUnknown;
			else if (cfgdata.selectedcfg->HackAutoExpandViewport == 0) str = strDisabled;
			else str = strExpandViewport[cfgdata.selectedcfg->HackAutoExpandViewport-1];
		}
		break;
	case 2:
		if (!cfgdata.selectedmask->HackAutoExpandViewportCompare) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackAutoExpandViewportCompare > 6) str = strUnknown;
			else str = strViewportCompare[cfgdata.selectedcfg->HackAutoExpandViewportCompare];
		}
		break;
	case 3:
		if (!cfgdata.selectedmask->HackAutoExpandViewportValue) str = strdefault;
		else
		{
			_sntprintf(buffer, 32, _T("%06X"), cfgdata.selectedcfg->HackAutoExpandViewportValue);
			str = buffer;
		}
		break;
	case 4:
		if (!cfgdata.selectedmask->HackNoTVRefresh) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackNoTVRefresh) str = strEnabled;
			else str = strDisabled;
		}
		break;
	case 5:
		if (!cfgdata.selectedmask->HackSetCursor) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackSetCursor) str = strEnabled;
			else str = strDisabled;
		}
		break;
	case 6:
		if (!cfgdata.selectedmask->HackPaletteDelay) str = strdefault;
		else
		{
			_itot(cfgdata.selectedcfg->HackPaletteDelay, buffer, 10);
			str = buffer;
		}
		break;
	case 7:
		if (!cfgdata.selectedmask->HackPaletteVsync) str = strdefault;
		else
		{
			if (cfgdata.selectedcfg->HackPaletteVsync) str = strEnabled;
			else str = strDisabled;
		}
		break;
	case 8:
		if (!cfgdata.selectedmask->HackAffinityMask) str = strdefault;
		else
		{
			coremask = getcoremask(corecount);
			if (((cfgdata.selectedcfg->HackAffinityMask & coremask) == coremask) || !cfgdata.selectedcfg->HackAffinityMask)
				str = _T("All cores");
			else if (popcount(cfgdata.selectedcfg->HackAffinityMask & coremask) == 1)
				str = _T("One core");
			else str = _T("Multiple cores");
		}
		break;
	default:
		str = strUnknown;
	}
	DrawText(hdc, str, (int)_tcslen(str), r, DT_LEFT | DT_SINGLELINE | DT_VCENTER);
}

LRESULT CALLBACK HacksListCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	WNDPROC oldproc;
	POINT p;
	RECT r;
	oldproc = (WNDPROC)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	if (Msg == WM_NCHITTEST)
	{
		p.x = GET_X_LPARAM(lParam);
		p.y = GET_Y_LPARAM(lParam);
		ScreenToClient(hWnd, &p);
		switch (hackstabitem)
		{
		case 0:
		case 1:
		case 2:
		case 4:
		case 5:
		case 7:
			GetWindowRect(GetDlgItem(hTabs[5], IDC_HACKSDROPDOWN), &r);
			MapWindowPoints(HWND_DESKTOP, hWnd, (LPPOINT)&r, 2);
			if (PtInRect(&r, p)) return HTTRANSPARENT;
			break;
		case 3:
		case 6:
			GetWindowRect(GetDlgItem(hTabs[5], IDC_HACKSEDIT), &r);
			MapWindowPoints(HWND_DESKTOP, hWnd, (LPPOINT)&r, 2);
			if (PtInRect(&r, p)) return HTTRANSPARENT;
			break;
		case 8:
			GetWindowRect(GetDlgItem(hTabs[5], IDC_HACKSBTNEDIT), &r);
			MapWindowPoints(HWND_DESKTOP, hWnd, (LPPOINT)&r, 2);
			if (PtInRect(&r, p)) return HTTRANSPARENT;
			if (cfgdata.tristate)
			{
				GetWindowRect(GetDlgItem(hTabs[5], IDC_HACKSBTNRESET), &r);
				MapWindowPoints(HWND_DESKTOP, hWnd, (LPPOINT)&r, 2);
				if (PtInRect(&r, p)) return HTTRANSPARENT;
			}
		default:
			return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
		}
		return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
	}
	else return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
}

int hottab = -1;

LRESULT CALLBACK TabControlCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	WNDPROC oldproc;
	RECT r, r2;
	POINT p;
	HDC hdc;
	HPEN oldpen;
	HFONT tabfont;
	HFONT oldfont;
	int i;
	int tabcount;
	int activetab;
	int state;
	TRACKMOUSEEVENT tme;
	TCHAR tabtext[256];
	TCITEM tabitem;
	oldproc = (WNDPROC)GetWindowLongPtr(hWnd, GWLP_USERDATA);
	switch (Msg)
	{
	case WM_MOUSEMOVE:
		p.x = GET_X_LPARAM(lParam);
		p.y = GET_Y_LPARAM(lParam);
		tabcount = TabCtrl_GetItemCount(hWnd);
		activetab = -1;
		for (i = 0; i < tabcount; i++)
		{
			TabCtrl_GetItemRect(hWnd, i, &r);
			if (PtInRect(&r, p))
			{
				activetab = i;
				break;
			}
		}
		if (hottab != activetab)
		{
			if (hottab != -1)
			{
				TabCtrl_GetItemRect(hWnd, hottab, &r);
				InvalidateRect(hWnd, &r, FALSE);
			}
			hottab = activetab;
			TabCtrl_GetItemRect(hWnd, hottab, &r);
			InvalidateRect(hWnd, &r, FALSE);
		}
		if (__TrackMouseEvent)
		{
			tme.cbSize = sizeof(TRACKMOUSEEVENT);
			tme.dwFlags = TME_LEAVE;
			tme.dwHoverTime = 0;
			tme.hwndTrack = hWnd;
			TrackMouseEvent(&tme);
		}
		return TRUE;
		break;
	case WM_MOUSELEAVE:
		if (hottab != -1)
		{
			TabCtrl_GetItemRect(hWnd, hottab, &r);
			InvalidateRect(hWnd, &r, FALSE);
		}
		hottab = -1;
		return TRUE;
		break;
	case WM_PAINT:
		if (usedarkmode)
		{
			hdc = BeginPaint(hWnd, &ps);
			GetClientRect(hWnd, &r);
			FillRect(hdc, &r, hbrDarkBackground);
			TabCtrl_AdjustRect(hWnd, FALSE, &r);
			r.left -= dpiscale(4);
			r.right += dpiscale(3);
			r.top -= dpiscale(2);
			r.bottom += dpiscale(3);
			FillRect(hdc, &r, hbrDarkTabBackground);
			FrameRect(hdc, &r, hbrDarkTabBorder);
			tabcount = TabCtrl_GetItemCount(hWnd);
			activetab = TabCtrl_GetCurSel(hWnd);
			SetTextColor(hdc, darkmodetext);
			tabfont = (HFONT)SendMessage(hWnd, WM_GETFONT, 0, 0);
			if (!tabfont) tabfont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
			oldfont = (HFONT)SelectObject(hdc, tabfont);
			for (i = 0; i < tabcount; i++)
			{
				if (i == activetab) continue;
				TabCtrl_GetItemRect(hWnd, i, &r);
				if (i == hottab) state = TIS_HOT;
				else state = TIS_NORMAL;
				switch (state)
				{
				case TIS_HOT:
					if (tabstripthemed) _DrawThemeBackground(hThemeTabs, hdc, TABP_TABITEM, state, &r, NULL);
					else FillRect(hdc, &r, hbrDarkTabHot);
					SetBkColor(hdc, darktabhot);
					break;
				case TIS_NORMAL:
					if (tabstripthemed) _DrawThemeBackground(hThemeTabs, hdc, TABP_TABITEM, state, &r, NULL);
					else FillRect(hdc, &r, hbrDarkBackground);
					SetBkColor(hdc, darkbackground);
				}
				if (!i && tabstripthemed)
				{
					oldpen = (HPEN)SelectObject(hdc, hpenDarkTabBorder);
					MoveToEx(hdc, r.left, r.bottom - 1, NULL);
					LineTo(hdc, r.left, r.top);
					SelectObject(hdc, oldpen);
				}
				if (!tabstripthemed)
				{
					oldpen = (HPEN)SelectObject(hdc, hpenDarkTabBorder);
					MoveToEx(hdc, r.left, r.bottom - 1, NULL);
					LineTo(hdc, r.left, r.top);
					LineTo(hdc, r.right, r.top);
					LineTo(hdc, r.right, r.bottom);
					SelectObject(hdc, oldpen);
				}
				ZeroMemory(&tabitem, sizeof(TCITEM));
				tabitem.mask = TCIF_TEXT;
				tabitem.pszText = tabtext;
				tabitem.cchTextMax = 256;
				TabCtrl_GetItem(hWnd, i, &tabitem);
				TextOut(hdc, r.left+dpiscale(6), r.top+dpiscale(3), tabtext, _tcslen(tabtext));
			}
			// Now draw the active tab
			TabCtrl_GetItemRect(hWnd, activetab, &r);
			r.top -= dpiscale(2);
			r.left -= dpiscale(2);
			r.right += dpiscale(2);
			r.bottom += dpiscale(1);
			if (tabstripthemed)
			{
				_DrawThemeBackground(hThemeTabs, hdc, TABP_TABITEM, TIS_SELECTED, &r, NULL);
				if (!activetab)
				{
					oldpen = (HPEN)SelectObject(hdc, hpenDarkTabBorder);
					MoveToEx(hdc, r.left, r.bottom - 1, NULL);
					LineTo(hdc, r.left, r.top);
					SelectObject(hdc, oldpen);
				}
			}
			else FillRect(hdc, &r, hbrDarkTabBackground);
			if (!tabstripthemed)
			{
				oldpen = (HPEN)SelectObject(hdc, hpenDarkTabBorder);
				MoveToEx(hdc, r.left, r.bottom - 1, NULL);
				LineTo(hdc, r.left, r.top);
				LineTo(hdc, r.right, r.top);
				LineTo(hdc, r.right, r.bottom);
				SelectObject(hdc, oldpen);
			}
			r.left += dpiscale(2);
			ZeroMemory(&tabitem, sizeof(TCITEM));
			tabitem.mask = TCIF_TEXT;
			tabitem.pszText = tabtext;
			tabitem.cchTextMax = 256;
			TabCtrl_GetItem(hWnd, activetab, &tabitem);
			SetBkColor(hdc, darktabbackground);
			r.left += dpiscale(6);
			r.top += dpiscale(3);
			DrawText(hdc, tabtext, _tcslen(tabtext), &r, DT_LEFT | DT_SINGLELINE);
			TabCtrl_GetItemRect(hWnd, activetab, &r);
			if ((hWnd == GetFocus()) && !(SendMessage(hWnd, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS))
				DrawFocusRect(hdc, &r);
			SelectObject(hdc, oldfont);
			EndPaint(hWnd, &ps);
			return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
		}
		else return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkBackground);
			return 1;
		}
		else return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
		break;
	default:
		return CallWindowProc(oldproc, hWnd, Msg, wParam, lParam);
		break;
	}
}

LRESULT CALLBACK AffinityDlgCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r1, r2;
	int checkspacing;
	int resizecount;
	int i;
	int checkstate;
	ULONGLONG coremask;
	ULONGLONG coremaskcmp;
	LPNMCUSTOMDRAW customdraw;
	TCHAR buttontext[256];
	switch (Msg)
	{
	case WM_INITDIALOG:
		EnableDarkModeForAffinityDialog(hWnd);
		GetWindowRect(GetDlgItem(hWnd, IDC_CPU0), &r1);
		GetWindowRect(GetDlgItem(hWnd, IDC_CPU8), &r2);
		checkspacing = r2.top - r1.top;
		if (corecount < 1) corecount = 1;
		if (corecount > 64) corecount = 64;
		if (corecount < 64)
		{
			for (i = 63; i >= corecount; i--)
				DestroyWindow(GetDlgItem(hWnd, IDC_CPU0 + i));
		}
		// FIXME:  Add P/E cores
		DestroyWindow(GetDlgItem(hWnd, IDC_ALLPCORES));
		DestroyWindow(GetDlgItem(hWnd, IDC_ALLECORES));
		DestroyWindow(GetDlgItem(hWnd, IDC_SINGLEECORE));
		resizecount = 8 - (((corecount-1) / 8) + 1);
		if (resizecount)
		{
			checkspacing *= resizecount;
			for (i = IDC_SINGLECORE; i <= IDC_COREDLGSPACER; i++)
			{
				GetWindowRect(GetDlgItem(hWnd, i), &r1);
				ScreenToClient(hWnd, (LPPOINT)&r1.left);
				r1.top -= checkspacing;
				SetWindowPos(GetDlgItem(hWnd, i), 0, r1.left, r1.top, 0, 0,
					SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOZORDER | SWP_NOACTIVATE);
			}
			GetWindowRect(GetDlgItem(hWnd, IDOK), &r1);
			ScreenToClient(hWnd, (LPPOINT)&r1.left);
			r1.top -= checkspacing;
			SetWindowPos(GetDlgItem(hWnd, IDOK), 0, r1.left, r1.top, 0, 0,
				SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOZORDER | SWP_NOACTIVATE);
			GetWindowRect(GetDlgItem(hWnd, IDCANCEL), &r1);
			ScreenToClient(hWnd, (LPPOINT)&r1.left);
			r1.top -= checkspacing;
			SetWindowPos(GetDlgItem(hWnd, IDCANCEL), 0, r1.left, r1.top, 0, 0,
				SWP_NOSIZE | SWP_SHOWWINDOW | SWP_NOZORDER | SWP_NOACTIVATE);
			GetWindowRect(hWnd, &r1);
			r1.bottom -= checkspacing;
			SetWindowPos(hWnd, 0, r1.left, r1.top, r1.right - r1.left, r1.bottom - r1.top,
				SWP_SHOWWINDOW | SWP_NOZORDER | SWP_NOACTIVATE);
			SetWindowLongPtr(hWnd, GWLP_USERDATA, lParam);
			coremask = *(ULONGLONG*)lParam;
			if (!coremask) coremask = (ULONGLONG)0xFFFFFFFFFFFFFFFFi64;
			for (i = 0; i < corecount; i++)
			{
				if (coremask & 1) SendDlgItemMessage(hWnd, IDC_CPU0 + i, BM_SETCHECK, BST_CHECKED, 0);
				else SendDlgItemMessage(hWnd, IDC_CPU0 + i, BM_SETCHECK, BST_UNCHECKED, 0);
				coremask >>= 1i64;
			}
		}
		return TRUE;
	case WM_NOTIFY:
		if (!usedarkmode) return DefWindowProc(hWnd, Msg, wParam, lParam);
		customdraw = (LPNMCUSTOMDRAW)lParam;
		if (customdraw->hdr.code == NM_CUSTOMDRAW)
		{
			if ((customdraw->hdr.idFrom >= IDC_CPU0) && (customdraw->hdr.idFrom <= IDC_CPU63))
			{
				switch (customdraw->dwDrawStage)
				{
				case CDDS_PREERASE:
					r1 = customdraw->rc;
					r1.left += dpiscale(16);
					FillRect(customdraw->hdc, &r1, hbrDarkTabBackground);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_NOTIFYPOSTERASE);
					return TRUE;
				case CDDS_PREPAINT:
					if (_wine_get_version) return DefWindowProc(hWnd, Msg, wParam, lParam);
					SetTextColor(customdraw->hdc, RGB(255, 255, 255));
					SetBkMode(customdraw->hdc, TRANSPARENT);
					GetWindowText(customdraw->hdr.hwndFrom, buttontext, 256);
					r1 = customdraw->rc;
					r1.left += dpiscale(16);
					DrawText(customdraw->hdc, buttontext, -1, &r1, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
					DrawText(customdraw->hdc, buttontext, -1, &r1, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
					if ((customdraw->uItemState & CDIS_FOCUS) && (customdraw->uItemState & CDIS_SHOWKEYBOARDCUES))
						DrawFocusRect(customdraw->hdc, &r1);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
					return TRUE;
				default:
					break;
				}
			}
		}
		break;
	case WM_SETTINGCHANGE:
		if (lParam)
		{
			if (!_tcscmp((TCHAR*)lParam, _T("ImmersiveColorSet")))
			{
				EnableDarkModeForAffinityDialog(hWnd);
				return TRUE;
			}
		}
		return FALSE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkBackground) return (LRESULT)hbrDarkBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darkbackground);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darkbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r1);
			FillRect((HDC)wParam, &r1, hbrDarkBackground);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDOK:
		case IDCANCEL:
			EndDialog(hWnd, wParam);
			return TRUE;
		case IDC_SINGLECORE:
			coremask = 1;
			*(ULONGLONG*)GetWindowLongPtr(hWnd, GWLP_USERDATA) = coremask;
			for (i = 0; i < corecount; i++)
			{
				if (coremask & 1) SendDlgItemMessage(hWnd, IDC_CPU0 + i, BM_SETCHECK, BST_CHECKED, 0);
				else SendDlgItemMessage(hWnd, IDC_CPU0 + i, BM_SETCHECK, BST_UNCHECKED, 0);
				coremask >>= 1i64;
			}
			return TRUE;
		case IDC_ALLCORES:
			coremask = 0;
			*(ULONGLONG*)GetWindowLongPtr(hWnd, GWLP_USERDATA) = coremask;
			for (i = 0; i < corecount; i++)
				SendDlgItemMessage(hWnd, IDC_CPU0 + i, BM_SETCHECK, BST_CHECKED, 0);
			return TRUE;
		default:
			if ((LOWORD(wParam) >= IDC_CPU0) && (LOWORD(wParam) <= IDC_CPU63))
			{
				coremask = *(ULONGLONG*)GetWindowLongPtr(hWnd, GWLP_USERDATA);
				if (!coremask)
				{
					if(corecount < 64) coremask = ((1i64 << corecount) - 1);
					else coremask = (ULONGLONG)0xFFFFFFFFFFFFFFFFi64;
				}
				checkstate = SendDlgItemMessage(hWnd, LOWORD(wParam), BM_GETCHECK, 0, 0);
				if (checkstate) coremask |= 1i64 << (LOWORD(wParam) - IDC_CPU0);
				else coremask &= ~(1i64 << (LOWORD(wParam) - IDC_CPU0));
				if(corecount < 64) coremaskcmp = ((1i64 << corecount) - 1);
				else coremaskcmp = (ULONGLONG)0xFFFFFFFFFFFFFFFFi64;
				if (coremask == coremaskcmp) coremask = 0;
				*(ULONGLONG*)GetWindowLongPtr(hWnd, GWLP_USERDATA) = coremask;
				return TRUE;
			}
			return FALSE;
		}
	default:
		return FALSE;
	}

}

LRESULT CALLBACK HacksTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	TCHAR str[64];
	RECT r, r2;
	DWORD x;
	DRAWITEMSTRUCT* drawitem;
	COLORREF OldTextColor, OldBackColor;
	WNDPROC tmp;
	ULONGLONG coremaskedit;
	INT_PTR dlgresult;
	HFONT dlgfont;
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		ShowWindow(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), SW_HIDE);
		ShowWindow(GetDlgItem(hWnd, IDC_HACKSEDIT), SW_HIDE);
		ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNRESET), SW_HIDE);
		ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNEDIT), SW_HIDE);
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_HACKSLIST), GWLP_USERDATA,
			(LONG_PTR)GetWindowLongPtr(GetDlgItem(hWnd, IDC_HACKSLIST), GWLP_WNDPROC));
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_HACKSLIST), GWLP_WNDPROC, (LONG_PTR)HacksListCallback);
		return TRUE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
			dlgfont = (HFONT)SendMessage(hWnd, WM_GETFONT, 0, 0);
			SendDlgItemMessage(hWnd, IDC_HACKSDROPDOWN, WM_SETFONT, (WPARAM)dlgfont, TRUE);
			SendDlgItemMessage(hWnd, IDC_HACKSEDIT, WM_SETFONT, (WPARAM)dlgfont, TRUE);
			SendDlgItemMessage(hWnd, IDC_HACKSBTNRESET, WM_SETFONT, (WPARAM)dlgfont, TRUE);
			SendDlgItemMessage(hWnd, IDC_HACKSBTNEDIT, WM_SETFONT, (WPARAM)dlgfont, TRUE);
			r.left = 186; r.top = 17; r.right = 146; r.bottom = 80;
			MapDialogRect(hWnd, &r);
			SetWindowPos(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), NULL,
				r.left, r.top, r.right, r.bottom, SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOZORDER);
			r.left = 186; r.top = 32; r.right = 146; r.bottom = 14;
			MapDialogRect(hWnd, &r);
			SetWindowPos(GetDlgItem(hWnd, IDC_HACKSEDIT), NULL,
				r.left, r.top, r.right, r.bottom, SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOZORDER);
			r.left = 258; r.top = 54; r.right = 36; r.bottom = 12;
			MapDialogRect(hWnd, &r);
			SetWindowPos(GetDlgItem(hWnd, IDC_HACKSBTNRESET), NULL,
				r.left, r.top, r.right, r.bottom, SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOZORDER);
			r.left = 294; r.top = 54; r.right = 36; r.bottom = 12;
			MapDialogRect(hWnd, &r);
			SetWindowPos(GetDlgItem(hWnd, IDC_HACKSBTNEDIT), NULL,
				r.left, r.top, r.right, r.bottom, SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_NOZORDER);
			for (x = 0; x <= 8; x++)
			{
				if (x == 3)	GetWindowRect(GetDlgItem(hWnd, IDC_HACKSEDIT), &r);
				else GetWindowRect(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), &r);
				SendDlgItemMessage(hWnd, IDC_HACKSLIST, LB_SETITEMHEIGHT, x, r.bottom - r.top);
			}
		}
		break;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_MEASUREITEM:
		switch (wParam)
		{
		case IDC_HACKSLIST:
			if(((LPMEASUREITEMSTRUCT)lParam)->itemID == 3)
				GetWindowRect(GetDlgItem(hWnd, IDC_HACKSEDIT), &r);
			else GetWindowRect(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), &r);
			((LPMEASUREITEMSTRUCT)lParam)->itemHeight = r.bottom - r.top;
			((LPMEASUREITEMSTRUCT)lParam)->itemWidth = r.right - r.left;
			break;
		default:
			break;
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_HACKSEDIT:
			switch (hackstabitem)
			{
			case 3:
				if (HIWORD(wParam) == EN_CHANGE)
				{
					if (!EditInterlock)
					{
						cfgdata.selectedcfg->HackAutoExpandViewportValue = GetRGBHex(hWnd, IDC_HACKSEDIT, &cfgdata.selectedmask->HackAutoExpandViewportValue);
						EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
						*cfgdata.dirty = TRUE;
					}
				}
				if (HIWORD(wParam) == EN_KILLFOCUS)
				{
					SetRGBHex(hWnd, IDC_HACKSEDIT, cfgdata.selectedcfg->HackAutoExpandViewportValue, cfgdata.selectedmask->HackAutoExpandViewportValue);
				}
				break;
			case 6:
				if (HIWORD(wParam) == EN_CHANGE)
				{
					if (!EditInterlock)
					{
						cfgdata.selectedcfg->HackPaletteDelay = GetInteger(hWnd, IDC_HACKSEDIT, (int*)&cfgdata.selectedmask->HackPaletteDelay, 20, TRUE);
						EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
						*cfgdata.dirty = TRUE;
					}
				}
				if (HIWORD(wParam) == EN_KILLFOCUS)
				{
					SetInteger(hWnd, IDC_HACKSEDIT, cfgdata.selectedcfg->HackPaletteDelay, cfgdata.selectedmask->HackPaletteDelay);
				}
				break;
			}
			break;
		case IDC_HACKSDROPDOWN:
			switch (hackstabitem)
			{
			case 0:
				cfgdata.selectedcfg->HackCrop640480to640400 = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					(DWORD*)&cfgdata.selectedmask->HackCrop640480to640400);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				break;
			case 1:
				cfgdata.selectedcfg->HackAutoExpandViewport = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					&cfgdata.selectedmask->HackAutoExpandViewport);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				break;
			case 2:
				cfgdata.selectedcfg->HackAutoExpandViewportCompare = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					&cfgdata.selectedmask->HackAutoExpandViewportCompare);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				break;
			case 4:
				cfgdata.selectedcfg->HackNoTVRefresh = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					(DWORD*)&cfgdata.selectedmask->HackNoTVRefresh);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				cfgdata.modelistdirty = TRUE;
				break;
			case 5:
				cfgdata.selectedcfg->HackSetCursor = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					(DWORD*)&cfgdata.selectedmask->HackSetCursor);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				break;
			case 7:
				cfgdata.selectedcfg->HackPaletteVsync = GetCombo(hWnd, IDC_HACKSDROPDOWN,
					(DWORD*)&cfgdata.selectedmask->HackPaletteVsync);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
				break;
			default:
				break;
			}
			break;
		case IDC_HACKSBTNEDIT:
			if (hackstabitem == 8)
			{
				coremaskedit = cfgdata.selectedcfg->HackAffinityMask;
				dlgresult = DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_CORES), GetParent(hWnd), (DLGPROC)AffinityDlgCallback, (LPARAM)&coremaskedit);
				if (dlgresult == IDOK)
				{
					cfgdata.selectedcfg->HackAffinityMask = coremaskedit;
					cfgdata.selectedmask->HackAffinityMask = 1;
					EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
					*cfgdata.dirty = TRUE;
				}
				InvalidateRect(GetDlgItem(hWnd, IDC_HACKSLIST), NULL, TRUE);
			}
			break;
		case IDC_HACKSBTNRESET:
			if (hackstabitem == 8)
			{
				cfgdata.selectedcfg->HackAffinityMask = 0;
				cfgdata.selectedmask->HackAffinityMask = 0;
				InvalidateRect(GetDlgItem(hWnd, IDC_HACKSLIST), NULL, TRUE);
				EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
				*cfgdata.dirty = TRUE;
			}
			break;
		case IDC_HACKSLIST:
			if ((HIWORD(wParam) == LBN_SELCHANGE) || (HIWORD(wParam) == LBN_DBLCLK))
			{
				hackstabitem = (DWORD)SendDlgItemMessage(hWnd, IDC_HACKSLIST, LB_GETCURSEL, 0, 0);
				SendDlgItemMessage(hWnd, IDC_HACKSLIST, LB_GETITEMRECT, hackstabitem, (LPARAM)&r2);
				MapWindowPoints(GetDlgItem(hWnd, IDC_HACKSLIST), hWnd, (LPPOINT)&r2, 2);
				if ((hackstabitem == 3) || (hackstabitem == 6))
				{
					GetWindowRect(GetDlgItem(hWnd, IDC_HACKSEDIT), &r);
					x = r.right - r.left;
					r2.left = r2.right - x;
					SetWindowPos(GetDlgItem(hWnd, IDC_HACKSEDIT),
						0, r2.left, r2.top, x, r2.bottom - r2.top, SWP_SHOWWINDOW | SWP_NOZORDER);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), SW_HIDE);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNEDIT), SW_HIDE);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNRESET), SW_HIDE);
					UpdateHacksControl(hWnd, IDC_HACKSEDIT, hackstabitem);
				}
				else if (hackstabitem == 8)
				{
					GetWindowRect(GetDlgItem(hWnd, IDC_HACKSBTNRESET), &r);
					x = r.right - r.left;
					r2.left = r2.right - (x*2);
					if(cfgdata.tristate) SetWindowPos(GetDlgItem(hWnd, IDC_HACKSBTNRESET),
						0, r2.left, r2.top, x, r2.bottom - r2.top, SWP_SHOWWINDOW | SWP_NOZORDER);
					else SetWindowPos(GetDlgItem(hWnd, IDC_HACKSBTNRESET),
						0, r2.left, r2.top, x, r2.bottom - r2.top, SWP_HIDEWINDOW | SWP_NOZORDER);
					GetWindowRect(GetDlgItem(hWnd, IDC_HACKSBTNEDIT), &r);
					x = r.right - r.left;
					r2.left = r2.right - x;
					SetWindowPos(GetDlgItem(hWnd, IDC_HACKSBTNEDIT),
						0, r2.left, r2.top, x, r2.bottom - r2.top, SWP_SHOWWINDOW | SWP_NOZORDER);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), SW_HIDE);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSEDIT), SW_HIDE);
				}
				else
				{
					GetWindowRect(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), &r);
					x = r.right - r.left;
					r2.left = r2.right - x;
					SetWindowPos(GetDlgItem(hWnd, IDC_HACKSDROPDOWN),
						0, r2.left, r2.top, x, r2.bottom - r2.top, SWP_SHOWWINDOW | SWP_NOZORDER);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSEDIT), SW_HIDE);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNEDIT), SW_HIDE);
					ShowWindow(GetDlgItem(hWnd, IDC_HACKSBTNRESET), SW_HIDE);
					UpdateHacksControl(hWnd, IDC_HACKSDROPDOWN, hackstabitem);
				}
				RedrawWindow(GetDlgItem(hWnd, IDC_HACKSLIST), NULL, NULL, RDW_INVALIDATE);
			}
			 break;
		default:
			break;
		}
	case WM_DRAWITEM:
		drawitem = (DRAWITEMSTRUCT*)lParam;
		switch (wParam)
		{
		case IDC_HACKSLIST:
			OldTextColor = GetTextColor(drawitem->hDC);
			OldBackColor = GetBkColor(drawitem->hDC);
			if ((drawitem->itemState & ODS_SELECTED))
			{
				if (usedarkmode)
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darkhighlight);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkHighlight);
				}
				else
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHT));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_HIGHLIGHT + 1));
				}
			}
			else
			{
				if (usedarkmode)
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darktabbackground);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkTabBackground);
				}
				else
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_WINDOWTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_WINDOW));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_WINDOW + 1));
				}
			}
			memcpy(&r, &drawitem->rcItem, sizeof(RECT));
			r.left = r.left + 2;
			r.right = r.left + GetSystemMetrics(SM_CXMENUCHECK);
			drawitem->rcItem.left += 1;
			SendDlgItemMessage(hWnd, IDC_HACKSLIST, LB_GETTEXT, drawitem->itemID, (LPARAM)str);
			DrawText(drawitem->hDC, str, (int)_tcslen(str), &drawitem->rcItem,
				DT_LEFT | DT_SINGLELINE | DT_VCENTER);
			drawitem->rcItem.left -= 1;
			if ((hackstabitem == 3) || (hackstabitem == 6))
				GetWindowRect(GetDlgItem(hWnd, IDC_HACKSEDIT), &r);
			else GetWindowRect(GetDlgItem(hWnd, IDC_HACKSDROPDOWN), &r);
			memcpy(&r2, &drawitem->rcItem, sizeof(RECT));
			r2.left = r2.right - (r.right - r.left) + 4;
			DrawHacksItemText(drawitem->hDC, &r2, drawitem->itemID);
			if (drawitem->itemState & ODS_FOCUS) DrawFocusRect(drawitem->hDC, &drawitem->rcItem);
			SetTextColor(drawitem->hDC, OldTextColor);
			SetBkColor(drawitem->hDC, OldBackColor);
			if (!_wine_get_version)
			{
				switch (hackstabitem)
				{
				case 0:
				case 1:
				case 2:
				case 4:
				case 5:
				case 7:
					RedrawWindow(GetDlgItem(hWnd, IDC_HACKSDROPDOWN),
						NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
					break;
				case 3:
				case 6:
					RedrawWindow(GetDlgItem(hWnd, IDC_HACKSEDIT),
						NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
					break;
				case 8:
					RedrawWindow(GetDlgItem(hWnd, IDC_HACKSBTNEDIT),
						NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
					if (cfgdata.tristate) RedrawWindow(GetDlgItem(hWnd, IDC_HACKSBTNRESET),
						NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_UPDATENOW);
					break;
				default:
					break;
				}
			}
			DefWindowProc(hWnd, Msg, wParam, lParam);
			break;
		default:
			break;
		}
		break;
	default:
		return FALSE;
	}
	return TRUE;
}

void SetTraceCheckboxes(HWND hWnd, DWORD level, DWORD mask, BOOL tristate)
{
	if (tristate && !mask)
	{
		SendDlgItemMessage(hWnd, IDC_LOGSYSINFO, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGERROR, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPI, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPIEXTENDED, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPIRESULT, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGSHADER, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGMOUSEHOOK, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGSYSINFO, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGERROR, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGAPI, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGAPIEXTENDED, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGAPIRESULT, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGSHADER, BM_SETCHECK, BST_INDETERMINATE, 0);
		SendDlgItemMessage(hWnd, IDC_LOGMOUSEHOOK, BM_SETCHECK, BST_INDETERMINATE, 0);
		EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIEXTENDED), FALSE);
		EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIRESULT), FALSE);
	}
	else
	{
		SendDlgItemMessage(hWnd, IDC_LOGSYSINFO, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGERROR, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPI, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPIEXTENDED, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGAPIRESULT, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGSHADER, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hWnd, IDC_LOGMOUSEHOOK, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SetCheck(hWnd, IDC_LOGSYSINFO, level & 1, mask, tristate);
		SetCheck(hWnd, IDC_LOGERROR, level & 1 << 1, mask, tristate);
		SetCheck(hWnd, IDC_LOGAPI, level & 1 << 2, mask, tristate);
		SetCheck(hWnd, IDC_LOGAPIEXTENDED, level & 1 << 3, mask, tristate);
		SetCheck(hWnd, IDC_LOGSHADER, level & 1 << 4, mask, tristate);
		SetCheck(hWnd, IDC_LOGAPIRESULT, level & 1 << 5, mask, tristate);
		SetCheck(hWnd, IDC_LOGMOUSEHOOK, level & 1 << 16, mask, tristate);
		if (level & 1 << 2)
		{
			EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIEXTENDED), TRUE);
			EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIRESULT), TRUE);
		}
		else
		{
			EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIEXTENDED), FALSE);
			EnableWindow(GetDlgItem(hWnd, IDC_LOGAPIRESULT), FALSE);
		}
	}
}

LRESULT CALLBACK TracingTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	RECT r;
	BOOL tristate;
	LPNMCUSTOMDRAW customdraw;
	TCHAR buttontext[256];
	switch(Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return TRUE;
	case WM_DPICHANGED_AFTERPARENT:
		if (currcfg.DPIScale == 4)
		{
			r.left = r.top = 0;
			r.right = 340;
			r.bottom = 169;
			MapDialogRect(hWnd, &r);
			SetWindowPos(hWnd, NULL, 0, 0, r.right, r.bottom, SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER);
		}
		break;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkTabBackground) return (LRESULT)hbrDarkTabBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darktabbackground);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darktabbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkTabBackground);
			return (LPARAM)hbrDarkTabBackground;
		}
		else return FALSE;
	case WM_NOTIFY:
		if (!usedarkmode) return DefWindowProc(hWnd, Msg, wParam, lParam);
		customdraw = (LPNMCUSTOMDRAW)lParam;
		if (customdraw->hdr.code == NM_CUSTOMDRAW)
		{
			if ((customdraw->hdr.idFrom == IDC_LOGSYSINFO) || (customdraw->hdr.idFrom == IDC_LOGERROR) ||
				(customdraw->hdr.idFrom == IDC_LOGAPI) || (customdraw->hdr.idFrom == IDC_LOGAPIEXTENDED) ||
				(customdraw->hdr.idFrom == IDC_LOGSHADER) || (customdraw->hdr.idFrom == IDC_LOGMOUSEHOOK) ||
				(customdraw->hdr.idFrom == IDC_LOGAPIRESULT))
			{
				if(!IsWindowEnabled(GetDlgItem(hWnd,customdraw->hdr.idFrom)))
					return DefWindowProc(hWnd, Msg, wParam, lParam);
				switch (customdraw->dwDrawStage)
				{
				case CDDS_PREERASE:
					r = customdraw->rc;
					r.left += dpiscale(16);
					FillRect(customdraw->hdc, &r, hbrDarkTabBackground);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_NOTIFYPOSTERASE);
					return TRUE;
				case CDDS_PREPAINT:
					if (_wine_get_version) return DefWindowProc(hWnd, Msg, wParam, lParam);
					SetTextColor(customdraw->hdc, RGB(255, 255, 255));
					SetBkMode(customdraw->hdc, TRANSPARENT);
					GetWindowText(customdraw->hdr.hwndFrom, buttontext, 256);
					r = customdraw->rc;
					r.left += dpiscale(16);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
					DrawText(customdraw->hdc, buttontext, -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_CALCRECT);
					if ((customdraw->uItemState & CDIS_FOCUS) && (customdraw->uItemState & CDIS_SHOWKEYBOARDCUES))
						DrawFocusRect(customdraw->hdc, &r);
					SetWindowLongPtr(hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
					return TRUE;
				default:
					break;
				}
			}
		}
		break;
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDC_TRACERESET:
			if (cfgdata.current_app)
			{
				cfgdata.selectedmask->DebugTraceLevel = 0;
				tristate = TRUE;
			}
			else tristate = FALSE;
			cfgdata.selectedcfg->DebugTraceLevel = 0;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, tristate);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGSYSINFO:
			if (GetCheck(hWnd, IDC_LOGSYSINFO, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~1;
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGERROR:
			if (GetCheck(hWnd, IDC_LOGERROR, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 1;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 1);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGAPI:
			if (GetCheck(hWnd, IDC_LOGAPI, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 2;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 2);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGAPIEXTENDED:
			if (GetCheck(hWnd, IDC_LOGAPIEXTENDED, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 3;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 3);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGAPIRESULT:
			if (GetCheck(hWnd, IDC_LOGAPIRESULT, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 5;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 5);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGSHADER:
			if (GetCheck(hWnd, IDC_LOGSHADER, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 4;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 4);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		case IDC_LOGMOUSEHOOK:
			if (GetCheck(hWnd, IDC_LOGMOUSEHOOK, NULL)) cfgdata.selectedcfg->DebugTraceLevel |= 1 << 16;
			else cfgdata.selectedcfg->DebugTraceLevel &= ~(1 << 16);
			cfgdata.selectedmask->DebugTraceLevel = 1;
			SetTraceCheckboxes(hWnd, cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			break;
		default:
			break;
		}
	default:
		return FALSE;
	}
	return TRUE;
}

LRESULT CALLBACK PathsTabCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	switch (Msg)
	{
	case WM_INITDIALOG:
		if (_EnableThemeDialogTexture) _EnableThemeDialogTexture(hWnd, ETDT_ENABLETAB);
		return TRUE;
	default:
		return FALSE;
	}
	return TRUE;
}

DWORD GetDPISupportLevel()
{
	HMODULE hSHCore = NULL;
	HRESULT(WINAPI *_SetProcessDpiAwareness)(DWORD value) = NULL;
	BOOL(WINAPI *_SetProcessDpiAwarenessContext)(HANDLE value) = NULL;
	DWORD level = 0;
	// Vista or higher - supports DWM and DPI scaling
	if (osver.dwMajorVersion >= 6) level = 1;
	else return level;
	// 8.1 or higher - Supports Per-Monitor scaling
	hSHCore = LoadLibrary(_T("SHCore.dll"));
	if (hSHCore)
	{
		_SetProcessDpiAwareness =
			(HRESULT(WINAPI*)(DWORD))GetProcAddress(hSHCore, "SetProcessDpiAwareness");
		if (_SetProcessDpiAwareness) level = 2;
		else
		{
			FreeLibrary(hSHCore);
			return level;
		}
		FreeLibrary(hSHCore);
	}
	else return level;
	// v1703 or higher - Support Per-Monitor scaling v2
	if(!hUser32) hUser32 = GetModuleHandle(_T("User32.dll"));
	if (hUser32)
	{
		_SetProcessDpiAwarenessContext =
			(BOOL(WINAPI*)(HANDLE))GetProcAddress(hUser32, "SetProcessDpiAwarenessContext");
		if (_SetProcessDpiAwarenessContext) level = 3;
		else return level;
	}
	return level;
}

LRESULT CALLBACK LoadingCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	HWND *hWndReturn = (HWND*)lParam;
	switch (Msg)
	{
	case WM_INITDIALOG:
		*hWndReturn = hWnd;
		return TRUE;
	case WM_USER+1:
		DestroyWindow(hWnd);
		return TRUE;
	default:
		return FALSE;
	}
}

DWORD WINAPI ProgressThread(LPVOID hWndOut)
{
	DialogBoxParam(GetModuleHandle(NULL), MAKEINTRESOURCE(IDD_LOADING), NULL, (DLGPROC)LoadingCallback, (LPARAM)hWndOut);
	ExitThread(0);
	return 0;
}

void RefreshControls(HWND hWnd)
{
	if (cfgdata.current_app)
	{
		EnableWindow(GetDlgItem(hTabs[3], IDC_PATHLABEL), TRUE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_PROFILEPATH), TRUE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_WRITEINI), TRUE);
		SetDlgItemText(hTabs[3], IDC_PROFILEPATH, cfgdata.apps[cfgdata.current_app].path);
		if (cfgdata.apps[cfgdata.current_app].builtin) EnableWindow(GetDlgItem(hWnd, IDC_REMOVE), FALSE);
		else EnableWindow(GetDlgItem(hWnd, IDC_REMOVE), TRUE);
	}
	else
	{
		EnableWindow(GetDlgItem(hTabs[3], IDC_PATHLABEL), FALSE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_PROFILEPATH), FALSE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_WRITEINI), FALSE);
		SetDlgItemText(hTabs[3], IDC_PROFILEPATH, _T(""));
		EnableWindow(GetDlgItem(hWnd, IDC_REMOVE), FALSE);
	}
	// Set 3-state status
	if (cfgdata.current_app && !cfgdata.tristate)
	{
		cfgdata.tristate = TRUE;
		// Display tab
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_COLORDEPTH, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_SCALE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_EXTRAMODES, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_SORTMODES, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_DPISCALE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[0], IDC_COLOR, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hTabs[0], IDC_SINGLEBUFFER, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		SendDlgItemMessage(hTabs[0], IDC_SETDISPLAYCONFIG, BM_SETSTYLE, BS_AUTO3STATE, (LPARAM)TRUE);
		// Effects tab
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 0, (LPARAM)strdefault);
		// 3D tab
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_ASPECT3D, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_ADDSTRING, 0, (LPARAM)strdefault);
		// Advanced tab
		SendDlgItemMessage(hTabs[3], IDC_TEXTUREFORMAT, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[3], IDC_TEXUPLOAD, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_ADDSTRING, 0, (LPARAM)strdefault);
		SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWPOS, BM_SETSTYLE, BS_AUTO3STATE, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWSIZE, BM_SETSTYLE, BS_AUTO3STATE, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_WINDOWMAXIMIZED, BM_SETSTYLE, BS_AUTO3STATE, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_NOAUTOSIZE, BM_SETSTYLE, BS_AUTO3STATE, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_CAPTUREMOUSE, BM_SETSTYLE, BS_AUTO3STATE, TRUE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_COMREG), FALSE);
		// Debug tab
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)strdefault);

		// Update hacks tab if needed
		if (tabopen == 5)
		{
			if (hackstabitem == 8)
			{
				ShowWindow(GetDlgItem(GetDlgItem(hTabs[5], IDC_HACKSLIST), IDC_HACKSBTNRESET), SW_SHOWNA);
			}
		}
	}
	else if (!cfgdata.current_app && cfgdata.tristate)
	{
		cfgdata.tristate = FALSE;
		// Display tab
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_COLORDEPTH, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_COLORDEPTH, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_SCALE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_SCALE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_EXTRAMODES, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_EXTRAMODES, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_SORTMODES, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_SORTMODES, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_DPISCALE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_DPISCALE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[0], IDC_COLOR, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hTabs[0], IDC_SINGLEBUFFER, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		SendDlgItemMessage(hTabs[0], IDC_SETDISPLAYCONFIG, BM_SETSTYLE, BS_AUTOCHECKBOX, (LPARAM)TRUE);
		// Effects tab
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		// 3D tab
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_ASPECT3D, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_ASPECT3D, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		// Advanced tab
		SendDlgItemMessage(hTabs[3], IDC_TEXTUREFORMAT, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[3], IDC_TEXTUREFORMAT, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[3], IDC_TEXUPLOAD, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[3], IDC_TEXUPLOAD, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);
		SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWPOS, BM_SETSTYLE, BS_AUTOCHECKBOX, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWSIZE, BM_SETSTYLE, BS_AUTOCHECKBOX, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_WINDOWMAXIMIZED, BM_SETSTYLE, BS_AUTOCHECKBOX, TRUE);
		SendDlgItemMessage(hTabs[3], IDC_NOAUTOSIZE, BM_SETSTYLE, BS_AUTOCHECKBOX, TRUE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_COMREG), TRUE);
		// Debug tab
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_DELETESTRING,
			SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_FINDSTRING, -1, (LPARAM)strdefault), 0);

		// Update hacks tab if needed
		if (tabopen == 5)
		{
			if (hackstabitem == 8)
			{
				ShowWindow(GetDlgItem(GetDlgItem(hTabs[5], IDC_HACKSLIST), IDC_HACKSBTNRESET), SW_HIDE);
			}
		}
	}
	// Read settings into controls
	// Display tab
	SetCombo(hTabs[0], IDC_VIDMODE, cfgdata.selectedcfg->scaler, cfgdata.selectedmask->scaler, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_COLORDEPTH, 0, 0, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_SCALE, cfgdata.selectedcfg->scalingfilter, cfgdata.selectedmask->scalingfilter, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_EXTRAMODES, 0, 0, cfgdata.tristate);
	SetAspectCombo(hTabs[0], IDC_ASPECT, cfgdata.selectedcfg->aspect, (DWORD)cfgdata.selectedmask->aspect, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_SORTMODES, cfgdata.selectedcfg->SortModes, cfgdata.selectedmask->SortModes, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_DPISCALE, cfgdata.selectedcfg->DPIScale, cfgdata.selectedmask->DPIScale, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_VSYNC, cfgdata.selectedcfg->vsync, cfgdata.selectedmask->vsync, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_FULLMODE, cfgdata.selectedcfg->fullmode, cfgdata.selectedmask->fullmode, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_DARKMODE, cfgdata.selectedcfg->DarkMode, cfgdata.selectedmask->DarkMode, cfgdata.tristate);
	SetCombo(hTabs[0], IDC_WINDOWCORNER, cfgdata.selectedcfg->WindowCorner, cfgdata.selectedmask->WindowCorner, cfgdata.tristate);
	SetCheck(hTabs[0], IDC_COLOR, cfgdata.selectedcfg->colormode, cfgdata.selectedmask->colormode, cfgdata.tristate);
	SetCheck(hTabs[0], IDC_SINGLEBUFFER, cfgdata.selectedcfg->SingleBufferDevice, cfgdata.selectedmask->SingleBufferDevice, cfgdata.tristate);
	SetCheck(hTabs[0], IDC_SETDISPLAYCONFIG, cfgdata.selectedcfg->UseSetDisplayConfig, cfgdata.selectedmask->UseSetDisplayConfig, cfgdata.tristate);
	if (cfgdata.selectedcfg->scaler == 8)
	{
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABEL), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELX), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELY), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEX), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEY), TRUE);
	}
	else
	{
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABEL), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELX), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELY), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEX), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEY), FALSE);
	}
	if ((cfgdata.selectedcfg->scaler == 9) || (cfgdata.selectedcfg->scaler == 10))
	{
		EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODELABEL), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODE), TRUE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_SETMODE), TRUE);
	}
	else
	{
		EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODELABEL), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODE), FALSE);
		EnableWindow(GetDlgItem(hTabs[0], IDC_SETMODE), FALSE);
	}
	SetFloat3place(hTabs[0], IDC_FIXEDSCALEX, cfgdata.selectedcfg->DisplayMultiplierX, cfgdata.selectedmask->DisplayMultiplierX);
	SetFloat3place(hTabs[0], IDC_FIXEDSCALEY, cfgdata.selectedcfg->DisplayMultiplierY, cfgdata.selectedmask->DisplayMultiplierY);
	SetResolution(hTabs[0], IDC_CUSTOMMODE, cfgdata.selectedcfg, cfgdata.selectedmask);
	SetWindowScaleCombo(hTabs[0], IDC_WINDOWSCALE, cfgdata.selectedcfg->WindowScaleX, cfgdata.selectedcfg->WindowScaleY,
		(DWORD)cfgdata.selectedmask->WindowScaleX, (DWORD)cfgdata.selectedmask->WindowScaleY, cfgdata.tristate);
	// Effects tab
	SetCombo(hTabs[1], IDC_POSTSCALE, cfgdata.selectedcfg->postfilter, cfgdata.selectedmask->postfilter, cfgdata.tristate);
	SetPostScaleCombo(hTabs[1], IDC_POSTSCALESIZE, cfgdata.selectedcfg->postsizex, cfgdata.selectedcfg->postsizey,
		(DWORD)cfgdata.selectedmask->postsizex, (DWORD)cfgdata.selectedmask->postsizey, cfgdata.tristate);
	SetCombo(hTabs[1], IDC_PRIMARYSCALE, cfgdata.selectedcfg->primaryscale, cfgdata.selectedmask->primaryscale, cfgdata.tristate);
	if (cfgdata.selectedcfg->primaryscale == 12)
	{
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABEL), TRUE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELX), TRUE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEX), TRUE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELY), TRUE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEY), TRUE);
	}
	else
	{
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABEL), FALSE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELX), FALSE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEX), FALSE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELY), FALSE);
		EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEY), FALSE);
	}
	SetFloat3place(hTabs[1], IDC_CUSTOMSCALEX, cfgdata.selectedcfg->primaryscalex, cfgdata.selectedmask->primaryscalex);
	SetFloat3place(hTabs[1], IDC_CUSTOMSCALEY, cfgdata.selectedcfg->primaryscaley, cfgdata.selectedmask->primaryscaley);
	SetText(hTabs[1], IDC_SHADER, cfgdata.selectedcfg->shaderfile, cfgdata.selectedmask->shaderfile, cfgdata.tristate);
	SetCombo(hTabs[1], IDC_BLTFILTER, cfgdata.selectedcfg->BltScale, cfgdata.selectedmask->BltScale, cfgdata.tristate);
	// Removed until implemented
	/* SetInteger(hTabs[1], IDC_BLTTHRESHOLD, cfgdata.selectedcfg->BltThreshold, cfgdata.selectedmask->BltThreshold);
	if (cfgdata.selectedmask->BltThreshold)
	{
		SendDlgItemMessage(hTabs[1], IDC_BLTTHRESHOLDSLIDER, TBM_SETPOS, TRUE, cfgdata.selectedcfg->BltThreshold);
	}
	else SendDlgItemMessage(hTabs[1], IDC_BLTTHRESHOLDSLIDER, TBM_SETPOS, TRUE, 127);*/
	// 3D tab
	SetCombo(hTabs[2], IDC_TEXFILTER, cfgdata.selectedcfg->texfilter, cfgdata.selectedmask->texfilter, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_ANISO, cfgdata.selectedcfg->anisotropic, cfgdata.selectedmask->anisotropic, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_MSAA, cfgdata.selectedcfg->msaa, cfgdata.selectedmask->msaa, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_ASPECT3D, cfgdata.selectedcfg->aspect3d, cfgdata.selectedmask->aspect3d, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_LOWCOLORRENDER, cfgdata.selectedcfg->LowColorRendering, cfgdata.selectedmask->LowColorRendering, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_DITHERING, cfgdata.selectedcfg->EnableDithering, cfgdata.selectedmask->EnableDithering, cfgdata.tristate);
	SetCombo(hTabs[2], IDC_LIMITTEXFORMATS, cfgdata.selectedcfg->LimitTextureFormats, cfgdata.selectedmask->LimitTextureFormats, cfgdata.tristate);
	// Advanced tab
	SetCombo(hTabs[3], IDC_TEXTUREFORMAT, cfgdata.selectedcfg->TextureFormat, cfgdata.selectedmask->TextureFormat, cfgdata.tristate);
	SetCombo(hTabs[3], IDC_TEXUPLOAD, cfgdata.selectedcfg->TexUpload, cfgdata.selectedmask->TexUpload, cfgdata.tristate);
	SetCombo(hTabs[3], IDC_WINDOWPOS, cfgdata.selectedcfg->WindowPosition, cfgdata.selectedmask->WindowPosition, cfgdata.tristate);
	SetCheck(hTabs[3], IDC_REMEMBERWINDOWPOS, cfgdata.selectedcfg->RememberWindowPosition, cfgdata.selectedmask->RememberWindowPosition, cfgdata.tristate);
	SetCheck(hTabs[3], IDC_REMEMBERWINDOWSIZE, cfgdata.selectedcfg->RememberWindowSize, cfgdata.selectedmask->RememberWindowSize, cfgdata.tristate);
	SetInteger(hTabs[3], IDC_WINDOWX, cfgdata.selectedcfg->WindowX, cfgdata.selectedmask->WindowX);
	SetInteger(hTabs[3], IDC_WINDOWY, cfgdata.selectedcfg->WindowY, cfgdata.selectedmask->WindowY);
	SetInteger(hTabs[3], IDC_WINDOWWIDTH, cfgdata.selectedcfg->WindowWidth, cfgdata.selectedmask->WindowWidth);
	SetInteger(hTabs[3], IDC_WINDOWHEIGHT, cfgdata.selectedcfg->WindowHeight, cfgdata.selectedmask->WindowHeight);
	SetCheck(hTabs[3], IDC_WINDOWMAXIMIZED, cfgdata.selectedcfg->WindowMaximized, cfgdata.selectedmask->WindowMaximized, cfgdata.tristate);
	SetCheck(hTabs[3], IDC_NOAUTOSIZE, cfgdata.selectedcfg->NoResizeWindow, cfgdata.selectedmask->NoResizeWindow, cfgdata.tristate);
	SetCheck(hTabs[3], IDC_CAPTUREMOUSE, cfgdata.selectedcfg->CaptureMouse, cfgdata.selectedmask->CaptureMouse, cfgdata.tristate);
	// Debug tab
	RedrawWindow(GetDlgItem(hTabs[4], IDC_DEBUGLIST), NULL, NULL, RDW_INVALIDATE);
	SetGLCombo(hTabs[4], IDC_GLVERSION, &cfgdata.selectedcfg->DebugMaxGLVersionMajor, &cfgdata.selectedcfg->DebugMaxGLVersionMinor,
		&cfgdata.selectedmask->DebugMaxGLVersionMajor, &cfgdata.selectedmask->DebugMaxGLVersionMinor, cfgdata.tristate, hWnd);
	// Hacks tab
	if((hackstabitem == 3) || (hackstabitem == 6))
		UpdateHacksControl(GetDlgItem(hTabs[5], IDC_HACKSLIST), IDC_HACKSEDIT, hackstabitem);
	else UpdateHacksControl(GetDlgItem(hTabs[5], IDC_HACKSLIST), IDC_HACKSDROPDOWN, hackstabitem);
	RedrawWindow(GetDlgItem(hTabs[5], IDC_HACKSLIST), NULL, NULL, RDW_INVALIDATE);
	// Tracing tab
	SetTraceCheckboxes(hTabs[6], cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, cfgdata.tristate);
}

static void AddFile(LPTSTR filename, HWND hWnd)
{
	LPTSTR regbuffer;
	DWORD regbuffersize;
	DWORD err;
	LONG error;
	DWORD buffersize;
	HKEY hKey;
	LPTSTR path = NULL;
	SHFILEINFO fileinfo;
	DWORD verinfosize;
	BOOL hasname;
	LPTSTR outbuffer;
	UINT outlen;
	void *verinfo;
	TCHAR verpath[64];
	WORD translation[2];
	if (CheckProfileExists(filename))
	{
		MessageBox(hWnd, _T("A profile already exists for this program."),
			_T("Profile already exists"), MB_OK | MB_ICONWARNING);
		return;
	}
	err = AddApp(filename, TRUE, FALSE, FALSE, hWnd);
	if (!err)
	{
		LPTSTR newkey = MakeNewConfig(filename);
		LPTSTR newkey2 = (LPTSTR)malloc((_tcslen(newkey) + 24) * sizeof(TCHAR));
		_tcscpy(newkey2, profilespath2);
		_tcscat(newkey2, newkey);
		cfgdata.appcount++;
		if (cfgdata.appcount > cfgdata.maxapps)
		{
			cfgdata.maxapps += 128;
			cfgdata.apps = (app_setting *)realloc(cfgdata.apps, cfgdata.maxapps * sizeof(app_setting));
		}
		RegOpenKeyEx(HKEY_CURRENT_USER, newkey2, 0, KEY_READ, &hKey);
		RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, NULL, &buffersize);
		regbuffer = (LPTSTR)malloc(buffersize);
		regbuffer[0] = 0;
		error = RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, (LPBYTE)regbuffer, &buffersize);
		cfgdata.apps[cfgdata.appcount - 1].regkey = (LPTSTR)malloc((_tcslen(newkey) + 1) * sizeof(TCHAR));
		_tcscpy(cfgdata.apps[cfgdata.appcount - 1].regkey, newkey);
		GetConfig(&cfgdata.apps[cfgdata.appcount - 1].cfg, &cfgdata.apps[cfgdata.appcount - 1].mask, newkey);
		cfgdata.apps[cfgdata.appcount - 1].dirty = FALSE;
		free(newkey2);
		if ((regbuffer[0] == 0) || error != ERROR_SUCCESS)
		{
			// Default icon
			cfgdata.apps[cfgdata.appcount - 1].icon = LoadIcon(NULL, IDI_APPLICATION);
			cfgdata.apps[cfgdata.appcount - 1].icon_shared = TRUE;
			cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(newkey) + 1) * sizeof(TCHAR));
			_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, newkey);
			return;
		}
		if (_tcsrchr(newkey, _T('-'))) *(_tcsrchr(newkey, _T('-'))) = 0;
		path = (LPTSTR)malloc(((_tcslen(regbuffer) + _tcslen(newkey) + 2)) * sizeof(TCHAR));
		_tcscpy(path, regbuffer);
		_tcscpy(cfgdata.apps[cfgdata.appcount - 1].path, path);
		_tcscat(path, _T("\\"));
		_tcscat(path, newkey);
		if (GetFileAttributes(path) == INVALID_FILE_ATTRIBUTES)
		{
			// Default icon
			cfgdata.apps[cfgdata.appcount - 1].icon = LoadIcon(NULL, IDI_APPLICATION);
			cfgdata.apps[cfgdata.appcount - 1].icon_shared = TRUE;
			cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(newkey) + 1) * sizeof(TCHAR));
			_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, newkey);
			return;
		}
		else
		{
			// Get exe attributes
			error = (LONG)SHGetFileInfo(path, 0, &fileinfo, sizeof(SHFILEINFO), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_ADDOVERLAYS);
			cfgdata.apps[cfgdata.appcount - 1].icon = fileinfo.hIcon;
			cfgdata.apps[cfgdata.appcount - 1].icon_shared = FALSE;
			verinfosize = GetFileVersionInfoSize(path, NULL);
			verinfo = malloc(verinfosize);
			hasname = FALSE;
			if (GetFileVersionInfo(path, 0, verinfosize, verinfo))
			{
				if (VerQueryValue(verinfo, _T("\\VarFileInfo\\Translation"), (LPVOID*)&outbuffer, &outlen))
				{
					memcpy(translation, outbuffer, 4);
					_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\FileDescription"), translation[0], translation[1]);
					if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
					{
						hasname = TRUE;
						cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
						_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
					}
					else
					{
						_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\ProductName"), ((WORD*)outbuffer)[0], ((WORD*)outbuffer)[1]);
						if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
						{
							hasname = TRUE;
							cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
							_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
						}
						else
						{
							_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\InternalName"), ((WORD*)outbuffer)[0], ((WORD*)outbuffer)[1]);
							if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
							{
								hasname = TRUE;
								cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
								_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
							}
						}
					}
				}
			}
			if (!hasname)
			{
				cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(newkey) + 1) * sizeof(TCHAR));
				_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, newkey);
			}
			free(verinfo);
			free(path);
		}
		SendDlgItemMessage(hWnd, IDC_APPS, CB_SETCURSEL,
			SendDlgItemMessage(hWnd, IDC_APPS, CB_ADDSTRING, 0, (LPARAM)cfgdata.apps[cfgdata.appcount - 1].name), 0);
		SendMessage(hWnd, WM_COMMAND, IDC_APPS + 0x10000, 0);
		RegCloseKey(hKey);
		free(regbuffer);
	}
}

static 	TCHAR abouttext[1024];

LRESULT CALLBACK DXGLCfgCallback(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam)
{
	PIXELFORMATDESCRIPTOR pfd =
	    {
			sizeof(PIXELFORMATDESCRIPTOR),
			1,
			PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,    //Flags
			PFD_TYPE_RGBA,            //The kind of framebuffer. RGBA or palette.
			0,                        //Colordepth of the framebuffer.
			0, 0, 0, 0, 0, 0,
			0,
			0,
			0,
			0, 0, 0, 0,
			24,                        //Number of bits for the depthbuffer
			8,                        //Number of bits for the stencilbuffer
			0,                        //Number of Aux buffers in the framebuffer.
			PFD_MAIN_PLANE,
			0,
	        0, 0, 0
	    };
	GLfloat anisotropic;
	HDC dc;
	HGLRC rc;
	GLint maxsamples;
	GLint maxcoverage = 0;
	GLint coveragemodes[64];
	int msaamodes[32];
	int pf;
	int i;
	HKEY hKeyBase;
	HKEY hKey;
	DWORD keysize,keysize2;
	DEVMODE mode;
	LPTSTR keyname;
	LPTSTR regbuffer;
	DWORD regbuffersize;
	DWORD buffersize;
	LONG error;
	TCHAR buffer[64];
	TCHAR subkey[MAX_PATH];
	LPTSTR path = NULL;
	SHFILEINFO fileinfo;
	DWORD verinfosize;
	LPTSTR outbuffer;
	UINT outlen;
	TCHAR verpath[64];
	WORD translation[2];
	DWORD cursel;
	DRAWITEMSTRUCT* drawitem;
	BOOL hasname;
	void *verinfo;
	COLORREF OldTextColor,OldBackColor;
	HANDLE token = NULL;
	HWND hGLWnd;
	OPENFILENAME filename;
	TCHAR selectedfile[MAX_PATH + 1];
	LPTSTR regpath;
	LPTSTR regkey;
	BOOL failed;
	LPTSTR installpath;
	RECT r, r2;
	NMHDR *nm;
	int newtab;
	DWORD dpisupport;
	TCITEM tab;
	HWND hProgressWnd;
	WNDCLASSEX wndclass;
	HWND hTempWnd;
	SYSTEM_INFO sysinfo;
	MINMAXINFO *minmax;
	HDROP hDrop;
	HMODULE hDxglcfg_winui;
	//DWORD threadid;
	switch (Msg)
	{
	case WM_INITDIALOG:
		windowdpi = GetWindowDPI(hWnd);
		hProgressWnd = NULL;
		/*CreateThread(NULL, 0, ProgressThread, &hProgressWnd, 0, &threadid);
		while (hProgressWnd == NULL) Sleep(10);*/
		hDialog = hWnd;
		ZeroMemory(&wndclass, sizeof(WNDCLASSEX));
		wndclass.cbSize = sizeof(WNDCLASSEX);
		wndclass.lpfnWndProc = DefWindowProc;
		wndclass.hInstance = GetModuleHandle(NULL);
		wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
		wndclass.hbrBackground = (HBRUSH)COLOR_WINDOW;
		wndclass.lpszClassName = _T("DXGLConfigDlgPosition");
		RegisterClassEx(&wndclass);
		GetWindowRect(hWnd, &r);
		hTempWnd = CreateWindow(_T("DXGLConfigDlgPosition"), dxglcfgname,
			DS_3DLOOK | DS_CONTEXTHELP | DS_SHELLFONT | WS_CAPTION | WS_SYSMENU,
			CW_USEDEFAULT, CW_USEDEFAULT, r.right-r.left,r.bottom-r.top,NULL,NULL,
			GetModuleHandle(NULL), NULL);
		GetWindowRect(hTempWnd, &r);
		SetWindowPos(hWnd, HWND_TOP,r.left,r.top,0,0, SWP_NOSIZE);
		DestroyWindow(hTempWnd);
		UnregisterClass(_T("DXGLConfigDlgPosition"), GetModuleHandle(NULL));
		cfgdata.tristate = FALSE;
		cfgdata.maxapps = 128;
		cfgdata.apps = (app_setting *)malloc(cfgdata.maxapps*sizeof(app_setting));
		cfgdata.apps[0].name = (TCHAR*)malloc(7 * sizeof(TCHAR));
		_tcscpy(cfgdata.apps[0].name,_T("Global"));
		cfgdata.apps[0].regkey = (TCHAR*)malloc((_tcslen(regglobal)+1) * sizeof(TCHAR));
		_tcscpy(cfgdata.apps[0].regkey,regglobal);
		GetGlobalConfigWithMask(&cfgdata.apps[0].cfg, &cfgdata.apps[0].mask, FALSE);
		cfgdata.selectedcfg = &cfgdata.apps[0].cfg;
		cfgdata.selectedmask = &cfgdata.apps[0].mask;
		cfgdata.dirty = &cfgdata.apps[0].dirty;
		cfgdata.apps[0].dirty = FALSE;
		cfgdata.apps[0].icon = LoadIcon(GetModuleHandle(NULL),MAKEINTRESOURCE(IDI_STAR));
		cfgdata.apps[0].icon_shared = TRUE;
		cfgdata.apps[0].path[0] = 0;
		SetClassLongPtr(hWnd,GCLP_HICON,(LONG)LoadIcon(hinstance,(LPCTSTR)IDI_DXGL));
		SetClassLongPtr(hWnd,GCLP_HICONSM,(LONG)LoadIcon(hinstance,(LPCTSTR)IDI_DXGLSM));
		// Get core count
		GetSystemInfo(&sysinfo);
		corecount = sysinfo.dwNumberOfProcessors;
		// create temporary gl context to get AA and AF settings.
		mode.dmSize = sizeof(DEVMODE);
		EnumDisplaySettings(NULL,ENUM_CURRENT_SETTINGS,&mode);
		pfd.cColorBits = (BYTE)mode.dmBitsPerPel;
		hGLWnd = CreateWindow(_T("STATIC"),NULL,WS_CHILD,0,0,16,16,hWnd,NULL,NULL,NULL);
		dc = GetDC(hGLWnd);
		pf = ChoosePixelFormat(dc,&pfd);
		SetPixelFormat(dc,pf,&pfd);
		rc = wglCreateContext(dc);
		wglMakeCurrent(dc,rc);
		extensions_string = (char*)glGetString(GL_EXTENSIONS);
		if(strstr(extensions_string,"GL_EXT_texture_filter_anisotropic"))
			glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT,&anisotropic);
		else anisotropic = 0;
		if(strstr(extensions_string,"GL_EXT_framebuffer_multisample"))
		{
			glGetIntegerv(GL_MAX_SAMPLES_EXT,&maxsamples);
			if(strstr(extensions_string,"GL_NV_framebuffer_multisample_coverage")) // Supports NVIDIA CSAA
			{
				glGetIntegerv(GL_MAX_MULTISAMPLE_COVERAGE_MODES_NV,&maxcoverage);
				glGetIntegerv(GL_MULTISAMPLE_COVERAGE_MODES_NV,coveragemodes);
				if(maxcoverage) for(i = 0; i < maxcoverage; i++)
				{
					msaamodes[i] = coveragemodes[2*i]+(4096*coveragemodes[(2*i)+1]);
					cfgdata.msaa_available = TRUE;
				}
			}
		}
		wglMakeCurrent(dc,NULL);
		wglDeleteContext(rc);
		ReleaseDC(hGLWnd,dc);
		DestroyWindow(hGLWnd);
		uxtheme = LoadLibrary(_T("uxtheme.dll"));
		if (uxtheme)
		{
			_SetPreferredAppMode = (int(WINAPI*)(int))GetProcAddress(uxtheme, MAKEINTRESOURCEA(135));
			_FlushMenuThemes = (void(WINAPI*)())GetProcAddress(uxtheme, MAKEINTRESOURCEA(136));
			_OpenThemeData = (HTHEME(WINAPI*)(HWND,LPCWSTR))GetProcAddress(uxtheme, "OpenThemeData");
			_CloseThemeData = (HRESULT(WINAPI*)(HTHEME))GetProcAddress(uxtheme, "CloseThemeData");
			_GetThemeColor = (HRESULT(WINAPI*)(HTHEME, int, int, int, COLORREF*)) GetProcAddress(uxtheme, "GetThemeColor");
			_DrawThemeBackground =
				(HRESULT(WINAPI*)(HTHEME, HDC, int, int, const RECT*, const RECT*))
				GetProcAddress(uxtheme, "DrawThemeBackground");
			_EnableThemeDialogTexture = (HRESULT(WINAPI*)(HWND, DWORD))
				GetProcAddress(uxtheme, "EnableThemeDialogTexture");
			_SetWindowTheme = (HRESULT(WINAPI*)(HWND, LPCWSTR, LPCWSTR))
				GetProcAddress(uxtheme, "SetWindowTheme");
			if (!(_OpenThemeData && _CloseThemeData && _DrawThemeBackground && _EnableThemeDialogTexture &&	_SetWindowTheme))
			{
				FreeLibrary(uxtheme);
				uxtheme = NULL;
			}
			if (!_SetWindowTheme) _SetWindowTheme = _SetWindowThemeStub;
			if (!_OpenThemeData) _OpenThemeData = _OpenThemeDataStub;
			if (!_CloseThemeData) _CloseThemeData = _CloseThemeDataStub;
			if (!_GetThemeColor) _GetThemeColor = _GetThemeColorStub;
		}
		dwmapi = LoadLibrary(_T("dwmapi.dll"));
		if (dwmapi)
		{
			_DwmSetWindowAttribute = (HRESULT(WINAPI*)(HWND, DWORD, LPCVOID, DWORD))GetProcAddress(dwmapi, "DwmSetWindowAttribute");
			if (!(_DwmSetWindowAttribute))
			{
				FreeLibrary(dwmapi);
				dwmapi = NULL;
			}
		}
		// Add tabs
		ZeroMemory(&tab, sizeof(TCITEM));
		tab.mask = TCIF_TEXT;
		tab.pszText = _T("Display");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 0, (LPARAM)&tab);
		tab.pszText = _T("Effects");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 1, (LPARAM)&tab);
		tab.pszText = _T("3D Graphics");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 2, (LPARAM)&tab);
		tab.pszText = _T("Advanced");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 3, (LPARAM)&tab);
		tab.pszText = _T("Debug");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 4, (LPARAM)&tab);
		tab.pszText = _T("Hacks");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 5, (LPARAM)&tab);
		tab.pszText = _T("Tracing");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 6, (LPARAM)&tab);
		tab.pszText = _T("Graphics Tests");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 7, (LPARAM)&tab);
		tab.pszText = _T("About");
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_INSERTITEM, 8, (LPARAM)&tab);
		hTab = GetDlgItem(hWnd, IDC_TABS);
		createdialoglock = TRUE;
		hTabs[0] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_DISPLAY), hWnd, (DLGPROC)DisplayTabCallback);
		hTabs[1] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_EFFECTS), hWnd, (DLGPROC)EffectsTabCallback);
		hTabs[2] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_3DGRAPHICS), hWnd, (DLGPROC)Tab3DCallback);
		hTabs[3] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_ADVANCED), hWnd, (DLGPROC)AdvancedTabCallback);
		hTabs[4] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_DEBUG), hWnd, (DLGPROC)DebugTabCallback);
		hTabs[5] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_HACKS), hWnd, (DLGPROC)HacksTabCallback);
		hTabs[6] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_TRACING), hWnd, (DLGPROC)TracingTabCallback);
		hTabs[7] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_TESTGFX), hWnd, (DLGPROC)TestTabCallback);
		hTabs[8] = CreateDialog(hinstance, MAKEINTRESOURCE(IDD_ABOUT), hWnd, (DLGPROC)AboutTabCallback);
		createdialoglock = FALSE;
		DisableApplyButton(hWnd);
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_GETITEMRECT, 0, (LPARAM)&r);
		MapWindowPoints(GetDlgItem(hWnd, IDC_TABS), hWnd, (LPPOINT)&r, 2);
		if (tabopen > 8) tabopen = 0;
		SetWindowPos(hTabs[tabopen], GetDlgItem(hWnd, IDC_TABS), r.left, r.bottom + 3, 0, 0, SWP_SHOWWINDOW | SWP_NOSIZE);
		if (tabopen != 0) ShowWindow(hTabs[0], SW_HIDE);
		if (tabopen != 1) ShowWindow(hTabs[1], SW_HIDE);
		if (tabopen != 2) ShowWindow(hTabs[2], SW_HIDE);
		if (tabopen != 3) ShowWindow(hTabs[3], SW_HIDE);
		if (tabopen != 4) ShowWindow(hTabs[4], SW_HIDE);
		if (tabopen != 5) ShowWindow(hTabs[5], SW_HIDE);
		if (tabopen != 6) ShowWindow(hTabs[6], SW_HIDE);
		if (tabopen != 7) ShowWindow(hTabs[7], SW_HIDE);
		if (tabopen != 8) ShowWindow(hTabs[8], SW_HIDE);
		SendDlgItemMessage(hWnd, IDC_TABS, TCM_SETCURSEL, tabopen, 0);
		// Remove unimplemented controls
		DestroyWindow(GetDlgItem(hTabs[1], IDC_BLTTHRESHOLDLABEL));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_BLTTHRESHOLD));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_BLTTHRESHOLDSLIDER));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_USESHADER));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_SHADER));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_BROWSESHADER));
		DestroyWindow(GetDlgItem(hTabs[1], IDC_SHADEROPTIONSCAPTION));


		// Load global settings.
		// video mode
		_tcscpy(buffer,_T("Change desktop resolution"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("Stretch to screen"));
		SendDlgItemMessage(hTabs[0],IDC_VIDMODE,CB_ADDSTRING,1,(LPARAM)buffer);
		_tcscpy(buffer,_T("Aspect corrected stretch"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 2, (LPARAM)buffer);
		_tcscpy(buffer,_T("Center image on screen"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 3, (LPARAM)buffer);
		_tcscpy(buffer,_T("Stretch if mode not found"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 4, (LPARAM)buffer);
		_tcscpy(buffer,_T("Scale if mode not found"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 5, (LPARAM)buffer);
		_tcscpy(buffer,_T("Center if mode not found"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 6, (LPARAM)buffer);
		_tcscpy(buffer,_T("Crop to screen"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 7, (LPARAM)buffer);
		_tcscpy(buffer, _T("Custom size multiplier"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 8, (LPARAM)buffer);
		_tcscpy(buffer, _T("Custom display mode"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 9, (LPARAM)buffer);
		_tcscpy(buffer, _T("Custom size, centered"));
		SendDlgItemMessage(hTabs[0], IDC_VIDMODE, CB_ADDSTRING, 10, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[0],IDC_VIDMODE,CB_SETCURSEL,cfgdata.selectedcfg->scaler,0);
		if (cfgdata.selectedcfg->scaler == 8)
		{
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABEL), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELX), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELY), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEX), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEY), TRUE);
		}
		else
		{
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABEL), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELX), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALELABELY), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEX), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_FIXEDSCALEY), FALSE);
		}
		if ((cfgdata.selectedcfg->scaler == 9) || (cfgdata.selectedcfg->scaler == 10))
		{
			EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODELABEL), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODE), TRUE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_SETMODE), TRUE);
		}
		else
		{
			EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODELABEL), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_CUSTOMMODE), FALSE);
			EnableWindow(GetDlgItem(hTabs[0], IDC_SETMODE), FALSE);
		}
		// custom scale
		SetFloat3place(hTabs[0], IDC_FIXEDSCALEX, cfgdata.selectedcfg->DisplayMultiplierX, cfgdata.selectedmask->DisplayMultiplierX);
		SetFloat3place(hTabs[0], IDC_FIXEDSCALEY, cfgdata.selectedcfg->DisplayMultiplierY, cfgdata.selectedmask->DisplayMultiplierY);
		// custom resolution
		SetResolution(hTabs[0], IDC_CUSTOMMODE, cfgdata.selectedcfg, cfgdata.selectedmask);
		// window scale
		_tcscpy(buffer, _T("1x"));
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("2x"));
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("3x"));
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("4x"));
		SendDlgItemMessage(hTabs[0], IDC_WINDOWSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		SetWindowScaleCombo(hTabs[0], IDC_WINDOWSCALE, cfgdata.selectedcfg->WindowScaleX, cfgdata.selectedcfg->WindowScaleY,
			(DWORD)cfgdata.selectedmask->WindowScaleX, (DWORD)cfgdata.selectedmask->WindowScaleY, cfgdata.tristate);
		// fullscreen window mode
		_tcscpy(buffer, _T("Exclusive fullscreen"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Non-exclusive fullscreen"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 1, (LPARAM)buffer);
		_tcscpy(buffer, _T("Non-resizable window"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 2, (LPARAM)buffer);
		_tcscpy(buffer, _T("Resizable window"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 3, (LPARAM)buffer);
		_tcscpy(buffer, _T("Borderless window"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 4, (LPARAM)buffer);
		_tcscpy(buffer, _T("Borderless window (scaled)"));
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_ADDSTRING, 5, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[0], IDC_FULLMODE, CB_SETCURSEL, cfgdata.selectedcfg->fullmode, 0);
		// vsync mode
		_tcscpy(buffer, _T("Application default"));
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disabled"));
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_ADDSTRING, 1, (LPARAM)buffer);
		_tcscpy(buffer, _T("Enabled every flip or primary Blt"));
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_ADDSTRING, 2, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[0], IDC_VSYNC, CB_SETCURSEL, cfgdata.selectedcfg->vsync, 0);
		// colormode
		if (cfgdata.selectedcfg->colormode) SendDlgItemMessage(hTabs[0], IDC_COLOR, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[0], IDC_COLOR, BM_SETCHECK, BST_UNCHECKED, 0);
		// single buffer
		if(cfgdata.selectedcfg->SingleBufferDevice) SendDlgItemMessage(hTabs[0], IDC_SINGLEBUFFER, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[0], IDC_SINGLEBUFFER, BM_SETCHECK, BST_UNCHECKED, 0);
		// use SetDisplayConfig
		if (cfgdata.selectedcfg->UseSetDisplayConfig) SendDlgItemMessage(hTabs[0], IDC_SETDISPLAYCONFIG, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[0], IDC_SETDISPLAYCONFIG, BM_SETCHECK, BST_UNCHECKED, 0);
		if ((osver.dwMajorVersion > 6) || ((osver.dwMajorVersion) == 6 && (osver.dwMinorVersion >= 1)))
			EnableWindow(GetDlgItem(hTabs[0], IDC_SETDISPLAYCONFIG), TRUE);
		// postprocess scaling filter
		_tcscpy(buffer, _T("Nearest"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Bilinear"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_ADDSTRING, 1, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALE, CB_SETCURSEL, cfgdata.selectedcfg->postfilter, 0);
		// postprocess scaling sizes
		_tcscpy(buffer, _T("Auto"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("1x"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("2x1"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("2x"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("3x"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("4x"));
		SendDlgItemMessage(hTabs[1], IDC_POSTSCALESIZE, CB_ADDSTRING, 0, (LPARAM)buffer);
		SetPostScaleCombo(hTabs[1], IDC_POSTSCALESIZE, cfgdata.selectedcfg->postsizex, cfgdata.selectedcfg->postsizey,
			(DWORD)cfgdata.selectedmask->postsizex, (DWORD)cfgdata.selectedmask->postsizey, cfgdata.tristate);
		// primary scaling
		_tcscpy(buffer, _T("1x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Scale to screen"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Maximum integer scaling"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("1.5x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("2x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("2.5x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("3x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("4x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("5x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("6x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("7x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("8x scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Custom scale"));
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[1], IDC_PRIMARYSCALE, CB_SETCURSEL, cfgdata.selectedcfg->primaryscale, 0);
		// Primary scaling size
		if (cfgdata.selectedcfg->primaryscale == 12)
		{
			EnableWindow(GetDlgItem(hTabs[1],IDC_CUSTOMSCALELABEL), TRUE);
			EnableWindow(GetDlgItem(hTabs[1],IDC_CUSTOMSCALELABELX), TRUE);
			EnableWindow(GetDlgItem(hTabs[1],IDC_CUSTOMSCALEX), TRUE);
			EnableWindow(GetDlgItem(hTabs[1],IDC_CUSTOMSCALELABELY), TRUE);
			EnableWindow(GetDlgItem(hTabs[1],IDC_CUSTOMSCALEY), TRUE);
		}
		else
		{
			EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABEL), FALSE);
			EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELX), FALSE);
			EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEX), FALSE);
			EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALELABELY), FALSE);
			EnableWindow(GetDlgItem(hTabs[1], IDC_CUSTOMSCALEY), FALSE);
		}
		SetFloat3place(hTabs[1], IDC_CUSTOMSCALEX, cfgdata.selectedcfg->primaryscalex, cfgdata.selectedmask->primaryscalex);
		SetFloat3place(hTabs[1], IDC_CUSTOMSCALEY, cfgdata.selectedcfg->primaryscaley, cfgdata.selectedmask->primaryscaley);
		// scaling filter
		_tcscpy(buffer,_T("Nearest"));
		SendDlgItemMessage(hTabs[0], IDC_SCALE, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("Bilinear"));
		SendDlgItemMessage(hTabs[0],IDC_SCALE,CB_ADDSTRING,1,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[0],IDC_SCALE,CB_SETCURSEL,cfgdata.selectedcfg->scalingfilter,0);
		// Blt scaling filter
		_tcscpy(buffer, _T("Nearest"));
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Bilinear"));
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 1, (LPARAM)buffer);
		/* Temporarily removed until implemented
		_tcscpy(buffer, _T("Bilinear, nearest colorkey"));
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 2, (LPARAM)buffer);
		_tcscpy(buffer, _T("Bilinear, sharp colorkey"));
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 3, (LPARAM)buffer);
		_tcscpy(buffer, _T("Bilinear, soft colorkey"));
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_ADDSTRING, 4, (LPARAM)buffer);
		*/
		SendDlgItemMessage(hTabs[1], IDC_BLTFILTER, CB_SETCURSEL, cfgdata.selectedcfg->BltScale, 0);
		// Removed for DXGL 0.5.13 release
		// Blt scaling threshold
		// SendDlgItemMessage(hTabs[1], IDC_BLTTHRESHOLDSLIDER, TBM_SETRANGE, 0, 0xFE0000);
		// SendDlgItemMessage(hTabs[1], IDC_BLTTHRESHOLDSLIDER, TBM_SETPOS, TRUE, cfgdata.selectedcfg->BltThreshold);
		// SendDlgItemMessage(hTabs[1], IDC_BLTTHRESHOLD, EM_SETLIMITTEXT, 3, 0);
		// SetInteger(hTabs[1], IDC_BLTTHRESHOLD, cfgdata.selectedcfg->BltThreshold, cfgdata.selectedmask->BltThreshold);
		// aspect
		_tcscpy(buffer,_T("Default"));
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("4:3"));
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("16:10"));
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("16:9"));
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("5:4"));
		SendDlgItemMessage(hTabs[0], IDC_ASPECT, CB_ADDSTRING, 0, (LPARAM)buffer);
		SetAspectCombo(hTabs[0], IDC_ASPECT, cfgdata.selectedcfg->aspect, (DWORD)cfgdata.selectedmask->aspect, cfgdata.tristate);
		// texfilter
		_tcscpy(buffer,_T("Application default"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("Nearest"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 1, (LPARAM)buffer);
		_tcscpy(buffer,_T("Bilinear"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 2, (LPARAM)buffer);
		_tcscpy(buffer,_T("Nearest, nearest mipmap"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 3, (LPARAM)buffer);
		_tcscpy(buffer,_T("Nearest, linear mipmap"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 4, (LPARAM)buffer);
		_tcscpy(buffer,_T("Bilinear, nearest mipmap"));
		SendDlgItemMessage(hTabs[2], IDC_TEXFILTER, CB_ADDSTRING, 5, (LPARAM)buffer);
		_tcscpy(buffer,_T("Bilinear, linear mipmap"));
		SendDlgItemMessage(hTabs[2],IDC_TEXFILTER,CB_ADDSTRING,6,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[2],IDC_TEXFILTER,CB_SETCURSEL,cfgdata.selectedcfg->texfilter,0);
		// anisotropic
		if (anisotropic < 2)
		{
			_tcscpy(buffer,_T("Not supported"));
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 0, (LPARAM)buffer);
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_SETCURSEL, 0, 0);
			EnableWindow(GetDlgItem(hTabs[2], IDC_ANISO), FALSE);
			cfgdata.selectedcfg->anisotropic = 0;
		}
		else
		{
			_tcscpy(buffer,_T("Application default"));
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 0, (LPARAM)buffer);
			_tcscpy(buffer,_T("Disabled"));
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 1, (LPARAM)buffer);
			if(anisotropic >= 2)
			{
				_tcscpy(buffer,_T("2x"));
				SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 2, (LPARAM)buffer);
			}
			if(anisotropic >= 4)
			{
				_tcscpy(buffer,_T("4x"));
				SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 4, (LPARAM)buffer);
			}
			if(anisotropic >= 8)
			{
				_tcscpy(buffer,_T("8x"));
				SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 8, (LPARAM)buffer);
			}
			if(anisotropic >= 16)
			{
				_tcscpy(buffer,_T("16x"));
				SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 16, (LPARAM)buffer);
			}
			if(anisotropic >= 32)
			{
				_tcscpy(buffer,_T("32x"));
				SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_ADDSTRING, 4, (LPARAM)buffer);
			}
			SendDlgItemMessage(hTabs[2], IDC_ANISO, CB_SETCURSEL, cfgdata.selectedcfg->anisotropic, 0);
		}
		// msaa
#ifdef _DEBUG
		if(cfgdata.msaa_available)
		{
			_tcscpy(buffer,_T("Application default"));
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 0, (LPARAM)buffer);
			_tcscpy(buffer,_T("Disabled"));
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 1, (LPARAM)buffer);
			if(maxcoverage)
			{
				for(i = 0; i < maxcoverage; i++)
				{
					if((msaamodes[i] & 0xfff) <= 4)
						_sntprintf(buffer,64,_T("%dx"),msaamodes[i] & 0xfff);
					else _sntprintf(buffer,64,_T("%dx coverage, %dx color"),(msaamodes[i] & 0xfff), (msaamodes[i] >> 12));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, msaamodes[i], (LPARAM)buffer);
				}
			}
			else
			{
				if(maxsamples >= 2)
				{
					_tcscpy(buffer,_T("2x"));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 2, (LPARAM)buffer);
				}
				if(maxsamples >= 4)
				{
					_tcscpy(buffer,_T("4x"));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 4, (LPARAM)buffer);
				}
				if(maxsamples >= 8)
				{
					_tcscpy(buffer,_T("8x"));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 8, (LPARAM)buffer);
				}
				if(maxsamples >= 16)
				{
					_tcscpy(buffer,_T("16x"));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 16, (LPARAM)buffer);
				}
				if(maxsamples >= 32)
				{
					_tcscpy(buffer,_T("32x"));
					SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 32, (LPARAM)buffer);
				}
			}
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_SETCURSEL, cfgdata.selectedcfg->msaa, 0);
		}
		else
		{
			_tcscpy(buffer,_T("Not supported"));
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 0, (LPARAM)buffer);
			SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_SETCURSEL, 0, 0);
			EnableWindow(GetDlgItem(hTabs[2], IDC_MSAA), FALSE);
			cfgdata.selectedcfg->msaa = 0;
		}
#else
		_tcscpy(buffer, _T("Not yet implemented"));
		SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[2], IDC_MSAA, CB_SETCURSEL, 0, 0);
		EnableWindow(GetDlgItem(hTabs[2], IDC_MSAA), FALSE);
		cfgdata.selectedcfg->msaa = 0;
#endif
		// aspect3d
		_tcscpy(buffer,_T("Stretch to display"));
		SendDlgItemMessage(hTabs[2], IDC_ASPECT3D, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("Expand viewable area"));
		SendDlgItemMessage(hTabs[2], IDC_ASPECT3D, CB_ADDSTRING, 1, (LPARAM)buffer);
		_tcscpy(buffer,_T("Crop to display"));
		SendDlgItemMessage(hTabs[2],IDC_ASPECT3D,CB_ADDSTRING,2,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[2],IDC_ASPECT3D,CB_SETCURSEL,cfgdata.selectedcfg->aspect3d,0);
		// low color render
		_tcscpy(buffer, _T("Use surface color depth"));
		SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Use 32-bpp color depth"));
		SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[2], IDC_LOWCOLORRENDER, CB_SETCURSEL, cfgdata.selectedcfg->LowColorRendering, 0);
		// Enable dithering
		_tcscpy(buffer, _T("Application defined, low color"));
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disabled"));
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Application defined, all modes"));
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Always enabled, low color"));
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Always enabled, all modes"));
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[2], IDC_DITHERING, CB_SETCURSEL, cfgdata.selectedcfg->EnableDithering, 0);
		// Limit texture formats
		_tcscpy(buffer, _T("Disabled"));
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Enabled for DX5 and below"));
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Enabled always"));
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[2], IDC_LIMITTEXFORMATS, CB_SETCURSEL, cfgdata.selectedcfg->LimitTextureFormats, 0);
		// sort modes
		_tcscpy(buffer,_T("Use system order"));
		SendDlgItemMessage(hTabs[0], IDC_SORTMODES, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer,_T("Group by color depth"));
		SendDlgItemMessage(hTabs[0], IDC_SORTMODES, CB_ADDSTRING, 1, (LPARAM)buffer);
		_tcscpy(buffer,_T("Group by resolution"));
		SendDlgItemMessage(hTabs[0],IDC_SORTMODES,CB_ADDSTRING,2,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[0],IDC_SORTMODES,CB_SETCURSEL,cfgdata.selectedcfg->SortModes,0);
		// color depths
		for (i = 0; i < 5; i++)
		{
			_tcscpy(buffer, colormodedropdown[i]);
			SendDlgItemMessage(hTabs[0], IDC_COLORDEPTH, CB_ADDSTRING, i, (LPARAM)buffer);
		}
		SendDlgItemMessage(hTabs[0], IDC_COLORDEPTH, CB_SETCURSEL, cfgdata.selectedcfg->AddColorDepths, 0);
		for (i = 0; i < 8; i++)
		{
			_tcscpy(buffer, extramodes[i]);
			SendDlgItemMessage(hTabs[0], IDC_EXTRAMODES, CB_ADDSTRING, i, (LPARAM)buffer);
		}
		// Enable shader
		if (cfgdata.selectedcfg->colormode) SendDlgItemMessage(hTabs[1], IDC_USESHADER, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[1], IDC_USESHADER, BM_SETCHECK, BST_UNCHECKED, 0);
		// shader path
		SetText(hTabs[1],IDC_SHADER,cfgdata.selectedcfg->shaderfile,cfgdata.selectedmask->shaderfile,FALSE);
		// texture format
		_tcscpy(buffer,_T("Automatic"));
		SendDlgItemMessage(hTabs[3],IDC_TEXTUREFORMAT,CB_ADDSTRING,0,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[3],IDC_TEXTUREFORMAT,CB_SETCURSEL,cfgdata.selectedcfg->TextureFormat,0);
		// Texture upload
		_tcscpy(buffer,_T("Automatic"));
		SendDlgItemMessage(hTabs[3],IDC_TEXUPLOAD,CB_ADDSTRING,0,(LPARAM)buffer);
		SendDlgItemMessage(hTabs[3],IDC_TEXUPLOAD,CB_SETCURSEL,cfgdata.selectedcfg->TexUpload,0);
		// Default window position
		_tcscpy(buffer, _T("Centered"));
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Saved position"));
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Top left"));
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Windows default"));
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[3], IDC_WINDOWPOS, CB_SETCURSEL, cfgdata.selectedcfg->WindowPosition, 0);
		// Remember window position
		if (cfgdata.selectedcfg->RememberWindowPosition) SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWPOS, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWPOS, BM_SETCHECK, BST_UNCHECKED, 0);
		// Remember window size
		if (cfgdata.selectedcfg->RememberWindowSize) SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWSIZE, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_REMEMBERWINDOWSIZE, BM_SETCHECK, BST_UNCHECKED, 0);
		// Remembered window position
		SetInteger(hTabs[3], IDC_WINDOWX, cfgdata.selectedcfg->WindowX, cfgdata.selectedmask->WindowX);
		SetInteger(hTabs[3], IDC_WINDOWY, cfgdata.selectedcfg->WindowY, cfgdata.selectedmask->WindowY);
		// Remembered window size
		SetInteger(hTabs[3], IDC_WINDOWWIDTH, cfgdata.selectedcfg->WindowWidth, cfgdata.selectedmask->WindowWidth);
		SetInteger(hTabs[3], IDC_WINDOWHEIGHT, cfgdata.selectedcfg->WindowHeight, cfgdata.selectedmask->WindowHeight);
		// Remembered maximize state
		if (cfgdata.selectedcfg->WindowMaximized) SendDlgItemMessage(hTabs[3], IDC_WINDOWMAXIMIZED, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_WINDOWMAXIMIZED, BM_SETCHECK, BST_UNCHECKED, 0);
		// No autosize
		if (cfgdata.selectedcfg->NoResizeWindow) SendDlgItemMessage(hTabs[3], IDC_NOAUTOSIZE, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_NOAUTOSIZE, BM_SETCHECK, BST_UNCHECKED, 0);
		// Capture mouse
		if (cfgdata.selectedcfg->CaptureMouse) SendDlgItemMessage(hTabs[3], IDC_CAPTUREMOUSE, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_CAPTUREMOUSE, BM_SETCHECK, BST_UNCHECKED, 0);
		// COM registration
		comlevel = GetCOMLevel();
		if (comlevel > 1)
		{
			SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETSTYLE, BS_3STATE, TRUE);
			SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETCHECK, BST_INDETERMINATE, 0);
		}
		else if(comlevel == 1) SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETCHECK, BST_CHECKED, 0);
		else SendDlgItemMessage(hTabs[3], IDC_COMREG, BM_SETCHECK, BST_UNCHECKED, 0);
		// DPI
		dpisupport = GetDPISupportLevel();
		_tcscpy(buffer, _T("Disabled"));
		SendDlgItemMessage(hTabs[0],IDC_DPISCALE,CB_ADDSTRING,0,(LPARAM)buffer);
		if (dpisupport >= 2) _tcscpy(buffer, _T("Per-monitor"));
		else _tcscpy(buffer, _T("Enabled"));
		SendDlgItemMessage(hTabs[0],IDC_DPISCALE,CB_ADDSTRING,1,(LPARAM)buffer);
		_tcscpy(buffer, _T("Windows AppCompat"));
		SendDlgItemMessage(hTabs[0],IDC_DPISCALE,CB_ADDSTRING,2,(LPARAM)buffer);
		if (dpisupport >= 2)
		{
			_tcscpy(buffer, _T("System"));
			SendDlgItemMessage(hTabs[0], IDC_DPISCALE, CB_ADDSTRING, 2, (LPARAM)buffer);
		}
		if (dpisupport >= 3)
		{
			_tcscpy(buffer, _T("Per-monitor V2"));
			SendDlgItemMessage(hTabs[0], IDC_DPISCALE, CB_ADDSTRING, 2, (LPARAM)buffer);
		}
		SendDlgItemMessage(hTabs[0],IDC_DPISCALE,CB_SETCURSEL,cfgdata.selectedcfg->DPIScale,0);
		// Dark mode
		_tcscpy(buffer, _T("System default"));
		SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_ADDSTRING, 0, (LPARAM)buffer);
		if (osver.dwBuildNumber >= 17763)
		{
			_tcscpy(buffer, _T("Prefer dark mode"));
			SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_ADDSTRING, 1, (LPARAM)buffer);
			_tcscpy(buffer, _T("Prefer light mode"));
			SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_ADDSTRING, 2, (LPARAM)buffer);
			SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_SETCURSEL, cfgdata.selectedcfg->DarkMode, 0);
		}
		else
		{
			SendDlgItemMessage(hTabs[0], IDC_DARKMODE, CB_SETCURSEL, 0, 0);
			EnableWindow(GetDlgItem(hTabs[0], IDC_DARKMODE), FALSE);
		}
		// Window corners
		_tcscpy(buffer, _T("System default"));
		SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_ADDSTRING, 0, (LPARAM)buffer);
		if (osver.dwBuildNumber >= 22000)
		{
			_tcscpy(buffer, _T("Square corners"));
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_ADDSTRING, 0, (LPARAM)buffer);
			_tcscpy(buffer, _T("Rounded corners"));
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_ADDSTRING, 0, (LPARAM)buffer);
			_tcscpy(buffer, _T("Small rounded corners"));
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_ADDSTRING, 0, (LPARAM)buffer);
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_SETCURSEL, cfgdata.selectedcfg->WindowCorner, 0);
		}
		else
		{
			SendDlgItemMessage(hTabs[0], IDC_WINDOWCORNER, CB_SETCURSEL, 0, 0);
			EnableWindow(GetDlgItem(hTabs[0], IDC_WINDOWCORNER), FALSE);
		}
		// Paths
		EnableWindow(GetDlgItem(hTabs[3], IDC_PATHLABEL), FALSE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_PROFILEPATH), FALSE);
		EnableWindow(GetDlgItem(hTabs[3], IDC_WRITEINI), FALSE);
		// Debug
		_tcscpy(buffer, _T("Disable EXT framebuffers"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable ARB framebuffers"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable GLES2 compatibility extension"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable EXT direct state access"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable ARB direct state access"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable sampler objects"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable EXT_gpu_shader4 extension"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable GLSL 1.30 support (DDraw ROP only)"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Upload surface contents on unlock"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable mouse cursor hooks"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Disable draw on palette change"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("DEBUG: Blend destination color key texture with source"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		/*_tcscpy(buffer, _T("Disable OpenGL errors (OpenGL 4.6+)"));
		SendDlgItemMessage(hTabs[4], IDC_DEBUGLIST, LB_ADDSTRING, 0, (LPARAM)buffer);*/
		// Max OpenGL
		_tcscpy(buffer, _T("Maximum Available"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 2.0"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 2.1"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 3.0"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 3.1"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 3.2"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 3.3"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.0"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.1"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.2"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.3"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.4"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.5"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("OpenGL 4.6"));
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, CB_ADDSTRING, 0, (LPARAM)buffer);
		SendDlgItemMessage(hTabs[4], IDC_GLVERSION, WM_SETTEXT, 0, (LPARAM)buffer);
		SetGLCombo(hTabs[4], IDC_GLVERSION, &cfgdata.selectedcfg->DebugMaxGLVersionMajor, &cfgdata.selectedcfg->DebugMaxGLVersionMinor,
			&cfgdata.selectedmask->DebugMaxGLVersionMajor, &cfgdata.selectedmask->DebugMaxGLVersionMinor, FALSE, hWnd);
		// Hacks
		_tcscpy(buffer, _T("Crop 640x480 to 640x400"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Automatically expand viewport"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Automatic expand comparison method"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Automatic expand comparison value"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Remove TV-compatible refresh rates"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("SetCursor hide visibility"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Palette draw delay (ms)"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Sync palette update to Vsync"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		_tcscpy(buffer, _T("Force core affinity"));
		SendDlgItemMessage(hTabs[5], IDC_HACKSLIST, LB_ADDSTRING, 0, (LPARAM)buffer);
		// Auto expand viewport hack value
		SetRGBHex(GetDlgItem(hTabs[5], IDC_HACKSLIST), IDC_HACKSEDIT, cfgdata.selectedcfg->HackAutoExpandViewportValue, cfgdata.selectedmask->HackAutoExpandViewportValue);
		// Tracing
		SetTraceCheckboxes(hTabs[6], cfgdata.selectedcfg->DebugTraceLevel, cfgdata.selectedmask->DebugTraceLevel, FALSE);
#ifndef _M_X64
		DestroyWindow(GetDlgItem(hTabs[6], IDC_TRACEX64NOTICE));
#endif
		// About text
		_tcscpy(abouttext, _T("DXGL\r\nVersion "));
		_tcscat(abouttext, _T(DXGLVERSTRING));
		_tcscat(abouttext, _T("\r\nCopyright  2011-"));
		_tcscat(abouttext, _T(COPYYEARSTRING));
		_tcscat(abouttext, _T(" William Feely\r\n\r\n\
This library is free software; you can redistribute it and/or\r\n\
modify it under the terms of the GNU Lesser General Public\r\n\
License as published by the Free Software Foundation; either\r\n\
version 2.1 of the License, or (at your option) any later version.\r\n\
\r\n\
This library is distributed in the hope that it will be useful,\r\n\
but WITHOUT ANY WARRANTY; without even the implied warranty of\r\n\
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU\r\n\
Lesser General Public License for more details.\r\n\
\r\n\
You should have received a copy of the GNU Lesser General Public\r\n\
License along with this library; if not, write to the Free Software\r\n\
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA"));
		SendDlgItemMessage(hTabs[8], IDC_ABOUTTEXT, WM_SETTEXT, 0, (LPARAM)abouttext);
		// Check install path
		installpath = NULL;
		error = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("Software\\DXGL"), 0, KEY_READ, &hKey);
		if (error == ERROR_SUCCESS)
		{
			if (RegQueryValueEx(hKey, installdir, NULL, NULL, NULL, &keysize) == ERROR_SUCCESS)
			{
				installpath = (LPTSTR)malloc(keysize);
				error = RegQueryValueEx(hKey, installdir, NULL, NULL, (LPBYTE)installpath, &keysize);
				if (error != ERROR_SUCCESS)
				{
					free(installpath);
					installpath = NULL;
				}
			}
			RegCloseKey(hKey);
		}
		hKey = NULL;
		hDxglcfg_winui = LoadLibrary(_T("dxglcfg-winui.dll"));
		if (hDxglcfg_winui) FreeLibrary(hDxglcfg_winui);
		else DestroyWindow(GetDlgItem(hTabs[8], IDC_WINUIOPTIN));
		// Add installed programs
		cfgdata.current_app = 1;
		cfgdata.appcount = 1;
		regbuffersize = 1024;
		regbuffer = (LPTSTR)malloc(regbuffersize * sizeof(TCHAR));
		RegCreateKeyEx(HKEY_CURRENT_USER, profilespath, 0, NULL, 0, KEY_READ, NULL, &hKeyBase, NULL);
		RegQueryInfoKey(hKeyBase, NULL, NULL, NULL, NULL, &keysize, NULL, NULL, NULL, NULL, NULL, NULL);
		keysize++;
		keyname = (LPTSTR)malloc(keysize * sizeof(TCHAR));
		keysize2 = keysize;
		i = 0;
		while (RegEnumKeyEx(hKeyBase, i, keyname, &keysize2, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
		{
			keysize2 = keysize;
			i++;
			cfgdata.appcount++;
			if (cfgdata.appcount > cfgdata.maxapps)
			{
				cfgdata.maxapps += 128;
				cfgdata.apps = (app_setting *)realloc(cfgdata.apps, cfgdata.maxapps * sizeof(app_setting));
			}
			ZeroMemory(&cfgdata.apps[cfgdata.appcount - 1], sizeof(app_setting));
			_tcscpy(subkey, keyname);
			if (_tcsrchr(subkey, _T('-'))) *(_tcsrchr(subkey, _T('-'))) = 0;
			error = RegOpenKeyEx(hKeyBase, keyname, 0, KEY_READ, &hKey);
			buffersize = regbuffersize;
			RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, NULL, &buffersize);
			if (buffersize > regbuffersize)
			{
				regbuffersize = buffersize;
				regbuffer = (LPTSTR)realloc(regbuffer, regbuffersize);
			}
			buffersize = regbuffersize;
			regbuffer[0] = 0;
			error = RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, (LPBYTE)regbuffer, &buffersize);
			cfgdata.apps[cfgdata.appcount - 1].regkey = (LPTSTR)malloc((_tcslen(keyname) + 1) * sizeof(TCHAR));
			_tcscpy(cfgdata.apps[cfgdata.appcount - 1].regkey, keyname);
			GetConfig(&cfgdata.apps[cfgdata.appcount - 1].cfg, &cfgdata.apps[cfgdata.appcount - 1].mask, keyname);
			cfgdata.apps[cfgdata.appcount - 1].dirty = FALSE;
			if ((regbuffer[0] == 0) || error != ERROR_SUCCESS)
			{
				// Default icon
				cfgdata.apps[cfgdata.appcount - 1].icon = LoadIcon(NULL, IDI_APPLICATION);
				cfgdata.apps[cfgdata.appcount - 1].icon_shared = TRUE;
				cfgdata.apps[cfgdata.appcount - 1].name = (TCHAR*)malloc((_tcslen(subkey) + 1) * sizeof(TCHAR));
				_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, subkey);
				continue;
			}
			path = (LPTSTR)malloc(((_tcslen(regbuffer) + _tcslen(subkey) + 2)) * sizeof(TCHAR));
			_tcscpy(path, regbuffer);
			_tcscpy(cfgdata.apps[cfgdata.appcount - 1].path, path);
			if (installpath)
			{
				if (!_tcsicmp(installpath, path)) cfgdata.apps[cfgdata.appcount - 1].builtin = TRUE;
				else cfgdata.apps[cfgdata.appcount - 1].builtin = FALSE;
				free(installpath);
				installpath = NULL;
			}
			_tcscat(path, _T("\\"));
			_tcscat(path, subkey);
			if (GetFileAttributes(path) == INVALID_FILE_ATTRIBUTES)
			{
				// Default icon
				cfgdata.apps[cfgdata.appcount - 1].icon = LoadIcon(NULL, IDI_APPLICATION);
				cfgdata.apps[cfgdata.appcount - 1].icon_shared = TRUE;
				cfgdata.apps[cfgdata.appcount - 1].name = (TCHAR*)malloc((_tcslen(subkey) + 1) * sizeof(TCHAR));
				_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, subkey);
				free(path);
				continue;
			}
			// Get exe attributes
			error = (LONG)SHGetFileInfo(path, 0, &fileinfo, sizeof(SHFILEINFO), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_ADDOVERLAYS);
			cfgdata.apps[cfgdata.appcount - 1].icon = fileinfo.hIcon;
			cfgdata.apps[cfgdata.appcount - 1].icon_shared = FALSE;
			verinfosize = GetFileVersionInfoSize(path, NULL);
			verinfo = malloc(verinfosize);
			hasname = FALSE;
			if (GetFileVersionInfo(path, 0, verinfosize, verinfo))
			{
				if (VerQueryValue(verinfo, _T("\\VarFileInfo\\Translation"), (LPVOID*)&outbuffer, &outlen))
				{
					memcpy(translation, outbuffer, 4);
					_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\FileDescription"), translation[0], translation[1]);
					if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
					{
						hasname = TRUE;
						cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
						_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
					}
					else
					{
						_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\ProductName"), ((WORD*)outbuffer)[0], ((WORD*)outbuffer)[1]);
						if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
						{
							hasname = TRUE;
							cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
							_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
						}
						else
						{
							_sntprintf(verpath, 64, _T("\\StringFileInfo\\%04x%04x\\InternalName"), ((WORD*)outbuffer)[0], ((WORD*)outbuffer)[1]);
							if (VerQueryValue(verinfo, verpath, (LPVOID*)&outbuffer, &outlen))
							{
								hasname = TRUE;
								cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(outbuffer) + 1) * sizeof(TCHAR));
								_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, outbuffer);
							}
						}
					}
				}
			}
			free(path);
			if (!hasname)
			{
				cfgdata.apps[cfgdata.appcount - 1].name = (LPTSTR)malloc((_tcslen(subkey) + 1) * sizeof(TCHAR));
				_tcscpy(cfgdata.apps[cfgdata.appcount - 1].name, subkey);
			}
			free(verinfo);
			RegCloseKey(hKey);
		}
		RegCloseKey(hKeyBase);
		free(keyname);
		free(regbuffer);
		for(i = 0; i < cfgdata.appcount; i++)
		{
			SendDlgItemMessage(hWnd,IDC_APPS,CB_ADDSTRING,0,(LPARAM)cfgdata.apps[i].name);
		}
		cfgdata.current_app = 0;
		if (cfgdata.startup_app > cfgdata.appcount) cfgdata.startup_app = 0;
		SendDlgItemMessage(hWnd,IDC_APPS,CB_SETCURSEL, cfgdata.startup_app,0);
		cursel = MAKEWPARAM(IDC_APPS, CBN_SELCHANGE);
		SendMessage(hWnd, WM_COMMAND, cursel, (LPARAM)GetDlgItem(hWnd, IDC_APPS));
		GetWindowRect(GetDlgItem(hWnd, IDC_APPS), &r);
		SetWindowPos(GetDlgItem(hWnd, IDC_APPS), HWND_TOP, r.left, r.top, r.right - r.left,
			(r.bottom - r.top) + (16 * (GetSystemMetrics(SM_CYSMICON) + 1)+(2*GetSystemMetrics(SM_CYBORDER))),
			SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOZORDER);
		if(osver.dwMajorVersion >= 6)
		{
			if(OpenProcessToken(GetCurrentProcess(),TOKEN_QUERY,&token))
			{
				if(GetTokenInformation(token,(TOKEN_INFORMATION_CLASS)20,&elevation,sizeof(DWORD),(PDWORD)&outlen))
				{
					if(!elevation)
					{
						SendDlgItemMessage(hWnd,IDC_ADD,BCM_SETSHIELD,0,TRUE);
						SendDlgItemMessage(hWnd,IDC_REMOVE,BCM_SETSHIELD,0,TRUE);
					}
				}
			}
		}
		else
		{
			EnableWindow(GetDlgItem(hTabs[0], IDC_DPISCALE), FALSE);
		}
		if(token) CloseHandle(token);
		/*SendMessage(hProgressWnd, WM_USER+1, 0, 0);
		SetForegroundWindow(hWnd);*/
		lastdark = currcfg.DarkMode;
		lastdpi = currcfg.DPIScale;
		EnableDarkModeForMainDialog(hWnd);
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_TABS), GWLP_USERDATA,
			(LONG_PTR)GetWindowLongPtr(GetDlgItem(hWnd, IDC_TABS), GWLP_WNDPROC));
		SetWindowLongPtr(GetDlgItem(hWnd, IDC_TABS), GWLP_WNDPROC, (LONG_PTR)TabControlCallback);
		GetWindowRect(hWnd, &dlgrect);
		if (elevation)
		{
			if (!hUser32) hUser32 = GetModuleHandle(_T("User32.dll"));
			if (hUser32)
			{
				_ChangeWindowMessageFilterEx =
					(BOOL(WINAPI*)(HWND, UINT, DWORD, void*))GetProcAddress(hUser32, "ChangeWindowMessageFilterEx");
				if (_ChangeWindowMessageFilterEx)
				{
					_ChangeWindowMessageFilterEx(hWnd, WM_DROPFILES, 1, NULL);
					_ChangeWindowMessageFilterEx(hWnd, WM_COPYDATA, 1, NULL);
					_ChangeWindowMessageFilterEx(hWnd, WM_COPYGLOBALDATA, 1, NULL);
				}
				else
				{
					_ChangeWindowMessageFilter =
						(BOOL(WINAPI*)(UINT, DWORD))GetProcAddress(hUser32, "ChangeWindowMessageFilter");
					if (_ChangeWindowMessageFilter)
					{
						_ChangeWindowMessageFilter(WM_DROPFILES, MSGFLT_ADD);
						_ChangeWindowMessageFilter(WM_COPYDATA, MSGFLT_ADD);
						_ChangeWindowMessageFilter(WM_COPYGLOBALDATA, MSGFLT_ADD);
					}
				}
			}
			DragAcceptFiles(hWnd, TRUE);
		}
		else
		{
			DropTarget = new DXGLCfgDropTarget(hWnd);
			RegisterDragDrop(hWnd, DropTarget);
		}
		return TRUE;
	case WM_DESTROY:
		if (!elevation) RevokeDragDrop(hWnd);
		else DragAcceptFiles(hWnd, FALSE);
		if (DropFilePath) free(DropFilePath);
	case WM_SETTINGCHANGE:
		if (lParam)
		{
			if (!_tcscmp((TCHAR*)lParam, _T("ImmersiveColorSet")))
			{
				EnableDarkModeForMainDialog(hWnd);
				return TRUE;
			}
		}
		return FALSE;
	case WM_CTLCOLORDLG:
		if (usedarkmode && hbrDarkBackground) return (LRESULT)hbrDarkBackground;
		else return FALSE;
	case WM_CTLCOLORSTATIC:
		if (usedarkmode)
		{
			SetTextColor((HDC)wParam, darkmodetext);
			SetBkColor((HDC)wParam, darkbackground);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLORBTN:
		if (usedarkmode)
		{
			SetBkMode((HDC)wParam, TRANSPARENT);
			return (LRESULT)hbrDarkBackground;
		}
		else return FALSE;
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
		if (usedarkmode)
		{
			SetBkColor((HDC)wParam, darkbackground);
			SetTextColor((HDC)wParam, darkmodetext);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_ERASEBKGND:
		if (usedarkmode)
		{
			GetClientRect(hWnd, &r);
			FillRect((HDC)wParam, &r, hbrDarkBackground);
			return (LPARAM)hbrDarkBackground;
		}
		else return FALSE;
	case WM_DPICHANGED:
		if (currcfg.DPIScale == 4)
		{
			windowdpi = LOWORD(wParam);
			GetWindowRect(GetDlgItem(hWnd, IDC_APPS), &r);
			r2.top = r2.left = r2.right = 0;
			r2.bottom = 203;  // From the dialog resource
			MapDialogRect(hWnd, &r2);
			MapWindowPoints(NULL, hWnd, (LPPOINT)&r, 2);
			SetWindowPos(GetDlgItem(hWnd, IDC_APPS), NULL, r.left, r.top, r.right - r.left, r2.bottom,
				SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
			SendDlgItemMessage(hWnd, IDC_APPS, CB_SETITEMHEIGHT, -1, _GetSystemMetricsForDpi(SM_CYSMICON, windowdpi));
			SendDlgItemMessage(hWnd, IDC_APPS, CB_SETITEMHEIGHT, 0, _GetSystemMetricsForDpi(SM_CYSMICON, windowdpi));
			SendDlgItemMessage(hWnd, IDC_TABS, TCM_GETITEMRECT, 0, (LPARAM)&r);
			MapWindowPoints(GetDlgItem(hWnd, IDC_TABS), hWnd, (LPPOINT)&r, 2);
			SetWindowPos(hTabs[tabopen], GetDlgItem(hWnd, IDC_TABS),
				r.left, r.bottom + 3, 0, 0, SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOSIZE);
			return TRUE;
		}
		break;
	case WM_GETMINMAXINFO:
		if (currcfg.DPIScale == 1)
		{
			minmax = (MINMAXINFO*)lParam;
			minmax->ptMinTrackSize.x = minmax->ptMaxTrackSize.x = dlgrect.right - dlgrect.left;
			minmax->ptMinTrackSize.y = minmax->ptMaxTrackSize.y = dlgrect.bottom - dlgrect.top;
		}
		return 0;
	case WM_MEASUREITEM:
		switch(wParam)
		{
		case IDC_APPS:
			if (!windowdpi) windowdpi = GetWindowDPI(hWnd);
			((LPMEASUREITEMSTRUCT)lParam)->itemHeight = _GetSystemMetricsForDpi(SM_CYSMICON, windowdpi) + 1;
			((LPMEASUREITEMSTRUCT)lParam)->itemWidth = _GetSystemMetricsForDpi(SM_CXSMICON, windowdpi) + 1;
			return TRUE;
			break;
		default:
			return FALSE;
			break;
		}
		break;		
	case WM_NOTIFY:
		nm = (LPNMHDR)lParam;
		if (nm->code == TCN_SELCHANGE)
		{
			newtab = (int)SendDlgItemMessage(hWnd, IDC_TABS, TCM_GETCURSEL, 0, 0);
			if (newtab != tabopen)
			{
				ShowWindow(hTabs[tabopen], SW_HIDE);
				tabopen = newtab;
				SendDlgItemMessage(hWnd, IDC_TABS, TCM_GETITEMRECT, 0, (LPARAM)&r);
				MapWindowPoints(GetDlgItem(hWnd, IDC_TABS), hWnd, (LPPOINT)&r, 2);
				SetWindowPos(hTabs[tabopen], GetDlgItem(hWnd, IDC_TABS),
					r.left, r.bottom + 3, 0, 0, SWP_SHOWWINDOW | SWP_NOSIZE);
			}
		}
		break;
	case WM_DRAWITEM:
		drawitem = (DRAWITEMSTRUCT*)lParam;
		switch (wParam)
		{
		case IDC_APPS:
			OldTextColor = GetTextColor(drawitem->hDC);
			OldBackColor = GetBkColor(drawitem->hDC);
			if (usedarkmode)
			{
				if ((drawitem->itemState & ODS_SELECTED))
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darkhighlight);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkHighlight);
				}
				else
				{
					SetTextColor(drawitem->hDC, darkmodetext);
					SetBkColor(drawitem->hDC, darkbackground);
					FillRect(drawitem->hDC, &drawitem->rcItem, hbrDarkBackground);
				}
			}
			else
			{
				if ((drawitem->itemState & ODS_SELECTED))
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHTTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_HIGHLIGHT));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_HIGHLIGHT + 1));
				}
				else
				{
					SetTextColor(drawitem->hDC, GetSysColor(COLOR_WINDOWTEXT));
					SetBkColor(drawitem->hDC, GetSysColor(COLOR_WINDOW));
					FillRect(drawitem->hDC, &drawitem->rcItem, (HBRUSH)(COLOR_WINDOW + 1));
				}
			}
			DrawIconEx(drawitem->hDC, drawitem->rcItem.left + 2, drawitem->rcItem.top,
				cfgdata.apps[drawitem->itemID].icon, _GetSystemMetricsForDpi(SM_CXSMICON, windowdpi),
				_GetSystemMetricsForDpi(SM_CYSMICON, windowdpi), 0, NULL, DI_NORMAL);
			drawitem->rcItem.left += _GetSystemMetricsForDpi(SM_CXSMICON, windowdpi) + 5;
			DrawText(drawitem->hDC,cfgdata.apps[drawitem->itemID].name,
				(int)_tcslen(cfgdata.apps[drawitem->itemID].name),&drawitem->rcItem,
				DT_LEFT|DT_SINGLELINE|DT_VCENTER);
			drawitem->rcItem.left -= _GetSystemMetricsForDpi(SM_CXSMICON, windowdpi) + 5;
			if (drawitem->itemState & ODS_FOCUS) DrawFocusRect(drawitem->hDC, &drawitem->rcItem);
			SetTextColor(drawitem->hDC,OldTextColor);
			SetBkColor(drawitem->hDC,OldBackColor);
			DefWindowProc(hWnd,Msg,wParam,lParam);
			break;
		default:
			break;
		}
		break;
	case WM_HELP:
		HtmlHelp(hWnd,hlppath,HH_DISPLAY_TOPIC,(DWORD_PTR)_T("html/configuration.html"));
		return TRUE;
		break;
	case WM_SYSCOMMAND:
		if(LOWORD(wParam) == SC_CONTEXTHELP)
		{
			HtmlHelp(hWnd,hlppath,HH_DISPLAY_TOPIC,(DWORD_PTR)_T("html/configuration.html"));
			return TRUE;
		}
		break;
	case WM_COMMAND:
		switch(LOWORD(wParam))
		{
		case IDOK:
			SaveChanges(hWnd);
			if (comlevel != GetCOMLevel()) SetCOMLevel(comlevel);
			EndDialog(hWnd,IDOK);
			return TRUE;
		case IDCANCEL:
			EndDialog(hWnd,IDCANCEL);
			return TRUE;
		case IDC_APPLY:
			SaveChanges(hWnd);
			if(cfgdata.modelistdirty) ResetModeList(hTabs[7]);
			GetCurrentConfig(&currcfg, FALSE);
			if (currcfg.DPIScale != lastdpi)
			{
				EndDialog(hWnd, IDRETRY);
				return TRUE;
			}
			if (currcfg.DarkMode != lastdark)
			{
				lastdark = currcfg.DarkMode;
				EnableDarkModeForMainDialog(hWnd);
			}
			if (comlevel != GetCOMLevel()) SetCOMLevel(comlevel);
			return TRUE;
		case IDC_APPS:
			if(HIWORD(wParam) == CBN_SELCHANGE)
			{
				cursel = (DWORD)SendDlgItemMessage(hWnd,IDC_APPS,CB_GETCURSEL,0,0);
				if(cursel == cfgdata.current_app) break;
				cfgdata.current_app = cursel;
				cfgdata.selectedcfg = &cfgdata.apps[cfgdata.current_app].cfg;
				cfgdata.selectedmask = &cfgdata.apps[cfgdata.current_app].mask;
				cfgdata.dirty = &cfgdata.apps[cfgdata.current_app].dirty;
				RefreshControls(hWnd);
			}
			break;
		case IDC_ADD:
			selectedfile[0] = 0;
			ZeroMemory(&filename, OPENFILENAME_SIZE_VERSION_400);
			filename.lStructSize = OPENFILENAME_SIZE_VERSION_400;
			filename.hwndOwner = hWnd;
			filename.lpstrFilter = exe_filter;
			filename.lpstrFile = selectedfile;
			filename.nMaxFile = MAX_PATH + 1;
			filename.lpstrInitialDir = _T("%ProgramFiles%");
			filename.lpstrTitle = _T("Select program");
			filename.Flags = OFN_DONTADDTORECENT | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
			if (GetOpenFileName(&filename)) AddFile(filename.lpstrFile, hWnd);
			break;
		case IDC_REMOVE:
			if(MessageBox(hWnd,_T("Do you want to delete the selected application profile and remove DXGL from its installation folder(s)?"),
				_T("Confirmation"),MB_YESNO|MB_ICONQUESTION) != IDYES) return FALSE;
			regpath = (LPTSTR)malloc((_tcslen(cfgdata.apps[cfgdata.current_app].regkey) + 24)*sizeof(TCHAR));
			_tcscpy(regpath, profilespath2);
			_tcscat(regpath, cfgdata.apps[cfgdata.current_app].regkey);
			regkey = (LPTSTR)malloc((_tcslen(cfgdata.apps[cfgdata.current_app].regkey) + 1) * sizeof(TCHAR));
			_tcscpy(regkey, cfgdata.apps[cfgdata.current_app].regkey);
			RegOpenKeyEx(HKEY_CURRENT_USER,regpath,0,KEY_READ,&hKey);
			RegQueryValueEx(hKey,_T("InstallPath"),NULL,NULL,NULL,&buffersize);
			regbuffer = (LPTSTR)malloc(buffersize);
			regbuffer[0] = 0;
			failed = FALSE;
			error = RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, (LPBYTE)regbuffer, &buffersize);
			path = (LPTSTR)malloc(((_tcslen(regbuffer) + 12)) * sizeof(TCHAR));
			_tcscpy(path, regbuffer);
			_tcscat(path, _T("\\ddraw.dll"));
			if (GetFileAttributes(path) != INVALID_FILE_ATTRIBUTES)
			{
				if (DelApp(path, FALSE, hWnd)) failed = TRUE;
			}
			free(path);
			free(regbuffer);
			RegCloseKey(hKey);
			if(!failed)
			{
				RegDeleteKey(HKEY_CURRENT_USER,regpath);
				if(!cfgdata.apps[cfgdata.current_app].icon_shared) DeleteObject(cfgdata.apps[cfgdata.current_app].icon);
				if(cfgdata.apps[cfgdata.current_app].name) free(cfgdata.apps[cfgdata.current_app].name);
				if(cfgdata.apps[cfgdata.current_app].regkey) free(cfgdata.apps[cfgdata.current_app].regkey);
				for(i = cfgdata.current_app; i < cfgdata.appcount; i++)
				{
					cfgdata.apps[i] = cfgdata.apps[i+1];
				}
				cfgdata.appcount--;
			}
			SendDlgItemMessage(hWnd, IDC_APPS, CB_SETCURSEL, 0, 0);
			SendDlgItemMessage(hWnd,IDC_APPS,CB_DELETESTRING,cfgdata.current_app,0);
			SendMessage(hWnd, WM_COMMAND, IDC_APPS + 0x10000, 0);
			break;
		case IDC_RESTOREDEFAULTS:
			GetDefaultConfig(&cfgdata.apps[cfgdata.current_app].cfg);
			if(cfgdata.current_app) ZeroMemory(&cfgdata.apps[cfgdata.current_app].mask, sizeof(DXGLCFG));
			EnableWindow(GetDlgItem(hDialog, IDC_APPLY), TRUE);
			*cfgdata.dirty = TRUE;
			RefreshControls(hWnd);
			break;
		}
		break;
		case WM_DROPFILES:
			hDrop = (HDROP)wParam;
			if (DragQueryFile(hDrop, 0xFFFFFFFF, NULL, 0) != 1)
			{
				SetForegroundWindow(hDialog);
				SetActiveWindow(hDialog);
				PostMessage(hWnd, WM_APP + 2, 0, 0);
			}
			else
			{
				if (!DropFilePath)
				{
					DropFilePath = (LPTSTR)malloc(MAX_PATH * sizeof(TCHAR));
					DropFilePathLength = MAX_PATH;
					if (!DropFilePath)
					{
						SetForegroundWindow(hDialog);
						SetActiveWindow(hDialog);
						PostMessage(hWnd, WM_APP + 3, 0, 0);
						break;
					};
				}
				buffersize = DragQueryFile(hDrop, 0, NULL, 0);
				if ((buffersize + 1) > DropFilePathLength)
				{
					path = (LPTSTR)realloc(DropFilePath, (buffersize + 1) * sizeof(TCHAR));
					if (!path)
					{
						SetForegroundWindow(hDialog);
						SetActiveWindow(hDialog);
						PostMessage(hWnd, WM_APP + 3, 0, 0);
						break;
					}
					DropFilePath = path;
					DropFilePathLength = buffersize + 1;
				}
				if (buffersize > 0)
				{
					DragQueryFile(hDrop, 0, DropFilePath, buffersize + 1);
					SetForegroundWindow(hDialog);
					SetActiveWindow(hDialog);
					PostMessage(hDialog, WM_APP + 1, 0, 0);
				}
			}
			break;
	case WM_APP + 1:
		AddFile(DropFilePath, hWnd);
		break;
	case WM_APP + 2:
		MessageBox(hWnd, _T("Please drop only one file at a time."), _T("DXGL Config"), MB_OK | MB_ICONEXCLAMATION);
		break;
	case WM_APP + 3:
		MessageBox(hWnd, _T("Error with drag and drop.  You may be out of memory or an internal error occurred."), _T("DXGL Config"), MB_OK | MB_ICONEXCLAMATION);
		break;
	}
	return FALSE;
}

void UpgradeDXGL()
{
	HKEY hKeyBase;
	HKEY hKey;
	DWORD keysize, keysize2;
	int i = 0;
	LONG error;
	LPTSTR keyname;
	DWORD sizeout;
	DWORD buffersize;
	DWORD regbuffersize;
	LPTSTR regbuffer;
	BOOL installed = FALSE;
	BOOL dxgl_installdir = FALSE;
	BOOL old_dxgl = FALSE;
	HKEY hKeyInstall;
	TCHAR installpath[MAX_PATH + 1];
	TCHAR srcpath[MAX_PATH + 1];
	TCHAR destpath[MAX_PATH + 1];
	TCHAR inipath[MAX_PATH + 1];
	TCHAR backuppath[MAX_PATH + 1];
	app_ini_options inioptions;
	HMODULE hmod;
	UpgradeConfig();
	regbuffersize = 1024;
	regbuffer = (LPTSTR)malloc(regbuffersize * sizeof(TCHAR));
	RegCreateKeyEx(HKEY_CURRENT_USER, profilespath, 0, NULL, 0, KEY_READ, NULL, &hKeyBase, NULL);
	RegQueryInfoKey(hKeyBase, NULL, NULL, NULL, NULL, &keysize, NULL, NULL, NULL, NULL, NULL, NULL);
	keysize++;
	keyname = (LPTSTR)malloc(keysize * sizeof(TCHAR));
	keysize2 = keysize;
	error = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("Software\\DXGL"), 0, KEY_READ, &hKeyInstall);
	if (error == ERROR_SUCCESS)
	{
		dxgl_installdir = TRUE;
		sizeout = (MAX_PATH + 1) * sizeof(TCHAR);
		error = RegQueryValueEx(hKeyInstall, installdir, NULL, NULL, (LPBYTE)installpath, &sizeout);
		if (error == ERROR_SUCCESS) installed = TRUE;
	}
	if (hKeyInstall) RegCloseKey(hKeyInstall);
	if (!installed)
	{
		GetModuleFileName(NULL, installpath, MAX_PATH + 1);
	}
	if (dxgl_installdir) _tcscat(installpath, _T("\\"));
	else (_tcsrchr(installpath, _T('\\')))[1] = 0;
	_tcsncpy(srcpath, installpath, MAX_PATH + 1);
	_tcscat(srcpath, _T("ddraw.dll"));
	while (RegEnumKeyEx(hKeyBase, i, keyname, &keysize2, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
	{
		keysize2 = keysize;
		i++;
		error = RegOpenKeyEx(hKeyBase, keyname, 0, KEY_READ, &hKey);
		buffersize = regbuffersize;
		RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, NULL, &buffersize);
		if (buffersize > regbuffersize)
		{
			regbuffersize = buffersize;
			regbuffer = (LPTSTR)realloc(regbuffer, regbuffersize);
		}
		buffersize = regbuffersize;
		regbuffer[0] = 0;
		error = RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, (LPBYTE)regbuffer, &buffersize);
		if (regbuffer[0] != 0)
		{
			_tcsncpy(destpath, regbuffer, MAX_PATH + 1);
			_tcscat(destpath, _T("\\ddraw.dll"));
			_tcsncpy(inipath, regbuffer, MAX_PATH + 1);
			_tcscat(inipath, _T("\\"));
			_tcsncpy(backuppath, regbuffer, MAX_PATH + 1);
			_tcscat(backuppath, _T("\\ddraw.dll.dxgl-backup"));
			ReadAppINIOptions(inipath, &inioptions);
			error = CopyFile(srcpath, destpath, TRUE);
			if (!error)
			{
				error = GetLastError();
				if (error == ERROR_FILE_EXISTS)
				{
					if (inioptions.NoOverwrite) continue;
					if ((inioptions.sha256[0] != 0) && !memcmp(inioptions.sha256, inioptions.sha256comp, 64))
						// Detected original ddraw matches INI hash
						CopyFile(srcpath, backuppath, FALSE);
					old_dxgl = FALSE;
					error = SetErrorMode(SEM_FAILCRITICALERRORS);
					SetErrorMode(error | SEM_FAILCRITICALERRORS);
					hmod = LoadLibrary(destpath);
					SetErrorMode(error);
					if (hmod)
					{
						if (GetProcAddress(hmod, "IsDXGLDDraw")) old_dxgl = TRUE;
						FreeLibrary(hmod);
					}
					if (old_dxgl) CopyFile(srcpath, destpath, FALSE);
				}
			}
		}
		RegCloseKey(hKey);
	}
	free(regbuffer);
	free(keyname);
	RegCloseKey(hKeyBase);
}

// '0' for keep, '1' for remove, personal settings
void UninstallDXGL(TCHAR uninstall)
{
	HKEY hKeyBase;
	HKEY hKey;
	DWORD keysize, keysize2;
	LONG error;
	LPTSTR keyname;
	DWORD sizeout;
	DWORD buffersize;
	DWORD regbuffersize;
	LPTSTR regbuffer;
	BOOL installed = FALSE;
	BOOL dxgl_installdir = FALSE;
	BOOL old_dxgl = FALSE;
	HKEY hKeyInstall;
	TCHAR installpath[MAX_PATH + 1];
	TCHAR srcpath[MAX_PATH + 1];
	TCHAR destpath[MAX_PATH + 1];
	TCHAR inipath[MAX_PATH + 1];
	TCHAR backuppath[MAX_PATH + 1];
	HANDLE exists;
	app_ini_options inioptions;
	HMODULE hmod;
	int i = 0;
	UpgradeConfig();  // Just to make sure the registry format is correct
	regbuffersize = 1024;
	regbuffer = (LPTSTR)malloc(regbuffersize * sizeof(TCHAR));
	error = RegOpenKeyEx(HKEY_CURRENT_USER, profilespath, 0, KEY_ALL_ACCESS, &hKeyBase);
	if (error != ERROR_SUCCESS) return;
	RegQueryInfoKey(hKeyBase, NULL, NULL, NULL, NULL, &keysize, NULL, NULL, NULL, NULL, NULL, NULL);
	keysize++;
	keyname = (LPTSTR)malloc(keysize * sizeof(TCHAR));
	keysize2 = keysize;
	error = RegOpenKeyEx(HKEY_LOCAL_MACHINE, _T("Software\\DXGL"), 0, KEY_READ, &hKeyInstall);
	if (error == ERROR_SUCCESS)
	{
		dxgl_installdir = TRUE;
		sizeout = (MAX_PATH + 1) * sizeof(TCHAR);
		error = RegQueryValueEx(hKeyInstall, installdir, NULL, NULL, (LPBYTE)installpath, &sizeout);
		if (error == ERROR_SUCCESS) installed = TRUE;
	}
	if (hKeyInstall) RegCloseKey(hKeyInstall);
	if (!installed)
	{
		GetModuleFileName(NULL, installpath, MAX_PATH + 1);
	}
	if (dxgl_installdir) _tcscat(installpath, _T("\\"));
	else (_tcsrchr(installpath, _T('\\')))[1] = 0;
	_tcsncpy(srcpath, installpath, MAX_PATH + 1);
	_tcscat(srcpath, _T("ddraw.dll"));
	while (RegEnumKeyEx(hKeyBase, i, keyname, &keysize2, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
	{
		keysize2 = keysize;
		i++;
		error = RegOpenKeyEx(hKeyBase, keyname, 0, KEY_READ, &hKey);
		buffersize = regbuffersize;
		if (buffersize > regbuffersize)
		{
			regbuffersize = buffersize;
			regbuffer = (LPTSTR)realloc(regbuffer, regbuffersize);
		}
		buffersize = regbuffersize;
		regbuffer[0] = 0;
		error = RegQueryValueEx(hKey, _T("InstallPath"), NULL, NULL, (LPBYTE)regbuffer, &buffersize);
		if (regbuffer[0] != 0)
		{
			_tcsncpy(destpath, regbuffer, MAX_PATH + 1);
			_tcscat(destpath, _T("\\ddraw.dll"));
			_tcsncpy(inipath, regbuffer, MAX_PATH + 1);
			_tcscat(inipath, _T("\\"));
			_tcsncpy(backuppath, regbuffer, MAX_PATH + 1);
			_tcscat(backuppath, _T("\\ddraw.dll.dxgl-backup"));
			ReadAppINIOptions(inipath, &inioptions);
			if (inioptions.NoOverwrite || inioptions.NoUninstall) continue;
			if (GetFileAttributes(destpath) != INVALID_FILE_ATTRIBUTES)
			{
				old_dxgl = FALSE;
				error = SetErrorMode(SEM_FAILCRITICALERRORS);
				SetErrorMode(error | SEM_FAILCRITICALERRORS);
				hmod = LoadLibrary(destpath);
				SetErrorMode(error);
				if (hmod)
				{
					if (GetProcAddress(hmod, "IsDXGLDDraw")) old_dxgl = TRUE;
					FreeLibrary(hmod);
				}
				if (_tcscmp(srcpath, destpath))
				{
					if (old_dxgl)
					{
						DeleteFile(destpath);
						exists = CreateFile(backuppath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
							NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
						if (exists == INVALID_HANDLE_VALUE) continue;
						else
						{
							CloseHandle(exists);
							MoveFile(backuppath, destpath);
						}
					}
				}
			}
		}
		RegCloseKey(hKey);
	}
	free(regbuffer);
	RegQueryInfoKey(hKeyBase, NULL, NULL, NULL, NULL, &keysize, NULL, NULL, NULL, NULL, NULL, NULL);
	keysize++;
	if (uninstall == '1')  // Delete user settings
	{
		while (RegEnumKeyEx(hKeyBase, 0, keyname, &keysize2, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
		{
			keysize2 = keysize;
			i++;
			RegDeleteKey(hKeyBase, keyname);
		}
		RegCloseKey(hKeyBase);
		#ifdef _M_X64
		RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\DXGL\\Profiles_x64"));
		RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\DXGL\\Global_x64"));
		#else
		RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\DXGL\\Profiles"));
		RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\DXGL\\Global"));
		#endif
		RegDeleteKey(HKEY_CURRENT_USER, _T("Software\\DXGL"));
	}
	else RegCloseKey(hKeyBase);
}

#ifdef __GNUC__
#ifndef INITCOMMONCONTROLSEX
typedef struct tagINITCOMMONCONTROLSEX {
	DWORD dwSize;
	DWORD dwICC;
} INITCOMMONCONTROLSEX, *LPINITCOMMONCONTROLSEX;
#endif
#endif

// Attempt to start DXGL Config WinUI version
int StartDXGLCFGWinUI()
{
	int(WINAPI * _RunDXGLConfigWinUI)(void *rundxgltest, unsigned int tab, DWORD app) = NULL;
	HMODULE hDxglcfg_winui = NULL;
	int error;
	if ((osver.dwMajorVersion < 10) || (osver.dwBuildNumber < 17763)) return 0; // Bail out if not running Windows 10 1809+
	if (_wine_get_version) return 0; // Don't attempt to launch under Wine
	if (currcfg.WinUIOptOut) return 0; // Respect opt out
	hDxglcfg_winui = LoadLibrary(_T("dxglcfg-winui.dll"));
	if (hDxglcfg_winui)
	{
		_RunDXGLConfigWinUI = (int(WINAPI*)(void*, unsigned int, DWORD))GetProcAddress(hDxglcfg_winui, "RunDXGLConfigWinUI");
		if (_RunDXGLConfigWinUI) error = _RunDXGLConfigWinUI(RunDXGLTest, tabopen, cfgdata.startup_app);
		FreeLibrary(hDxglcfg_winui);
		return error;
	}
	else
	{
		error = GetLastError();
		return 0;
	}
}

void RestartDXGLCfg()
{
	TCHAR path[MAX_PATH];
	TCHAR params[MAX_PATH+64];
	TCHAR number[12];
	STARTUPINFO si;
	PROCESS_INFORMATION pi;
	BOOL result;
	GetModuleFileName(NULL, path, MAX_PATH);
	_tcscpy(params, _T("\""));
	_tcscat(params, path);
	_tcscat(params, _T("\" "));
	_tcscat(params, _T("tab "));
	_itot(tabopen, number, 10);
	_tcscat(params, number);
	_tcscat(params, _T(" app "));
	_itot(cfgdata.current_app, number, 10);
	_tcscat(params, number);
	ZeroMemory(&si, sizeof(STARTUPINFO));
	si.cb = sizeof(STARTUPINFO);
	GetStartupInfo(&si);
	ZeroMemory(&pi, sizeof(PROCESS_INFORMATION));
	result = CreateProcess(NULL, params, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi);
	if (result)
	{
		CloseHandle(pi.hProcess);
		CloseHandle(pi.hThread);
	}
}

void LoadParams(LPTSTR cmdline)
{
	TCHAR *cmdptr;
	TCHAR *cmdptr2;
	TCHAR number[16];
	int i;
	size_t length;
	tabopen = 0;
	cfgdata.startup_app = 0;
	cmdptr = cmdline;
	while (*cmdptr != 0)
	{
		if (!_tcsnicmp(cmdptr, _T("tab "), 4))
		{
			cmdptr += 4;
			cmdptr2 = cmdptr;
			length = _tcslen(cmdptr);
			if (length >= 16) length = 15;
			for (i = 0; i < length; i++)
			{
				if ((*cmdptr2 == _T(' ')) || (*cmdptr2 == 0)) break;
				cmdptr2++;
			}
			_tcsncpy(number, cmdptr, i);
			number[i] = 0;
			cmdptr = cmdptr2;
			tabopen = _ttoi(number);
			if (tabopen > 8) tabopen = 0;
		}
		if (!_tcsnicmp(cmdptr, _T("app "), 4))
		{
			cmdptr += 4;
			cmdptr2 = cmdptr;
			length = _tcslen(cmdptr);
			if (length >= 16) length = 15;
			for (i = 0; i < length; i++)
			{
				if ((*cmdptr2 == _T(' ')) || (*cmdptr2 == 0)) break;
				cmdptr2++;
			}
			_tcsncpy(number, cmdptr, i);
			number[i] = 0;
			cmdptr = cmdptr2;
			cfgdata.startup_app = _ttoi(number);
		}
		cmdptr++;
	}
}

int APIENTRY _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
	INITCOMMONCONTROLSEX icc;
	HMODULE comctl32 = NULL;
	HMODULE msimg32 = NULL;
	BOOL(WINAPI *iccex)(LPINITCOMMONCONTROLSEX lpInitCtrls);
	HANDLE hMutex;
	HWND hWnd;
	DXGLCFG tmpcfg;
	int i;
	INT_PTR result;
	DWORD ret;
	TCHAR *cmdline;
	TCHAR *params;
	HRESULT error;
	ZeroMemory(&cfgdata, sizeof(CFGDATA));
	error = OleInitialize(NULL);
	if (FAILED(error))
	{
		MessageBox(NULL, _T("OleInitialize failed.  Your operating system installation may be broken."), _T("Fatal error"), MB_OK | MB_ICONHAND);
		return error;
	}
	ntdll = LoadLibrary(_T("ntdll.dll"));
	if (ntdll) _wine_get_version = (char*(__cdecl*)())GetProcAddress(ntdll, "wine_get_version");
	osver.dwOSVersionInfoSize = sizeof(OSVERSIONINFO);
	GetVersionEx(&osver);
	if (osver.dwMajorVersion > 4) gradientavailable = true;
	else if (osver.dwMajorVersion >= 4 && osver.dwMinorVersion >= 1) gradientavailable = true;
	else gradientavailable = false;
	if (gradientavailable)
	{
		msimg32 = LoadLibrary(_T("msimg32.dll"));
		if (!msimg32) gradientavailable = false;
		if (gradientavailable) _GradientFill =
			(BOOL(_stdcall*)(HDC, TRIVERTEX*, ULONG, void*, ULONG, DWORD))
			GetProcAddress(msimg32, "GradientFill");
		if (!_GradientFill)
		{
			if (msimg32)FreeLibrary(msimg32);
			msimg32 = NULL;
			gradientavailable = false;
		}
	}
	if (!_tcsnicmp(lpCmdLine, _T("upgrade"), 7))
	{
		UpgradeDXGL();
		OleUninitialize();
		return 0;
	}
	if (!_tcsnicmp(lpCmdLine, _T("uninstall"), 9))
	{
		UninstallDXGL(lpCmdLine[10]);
		OleUninitialize();
		return 0;
	}
	if(!_tcsnicmp(lpCmdLine,_T("install "),8))
	{
		ret = AddApp(lpCmdLine+8,TRUE,TRUE,FALSE,NULL);
		OleUninitialize();
		return ret;
	}
	if(!_tcsnicmp(lpCmdLine,_T("forceinstall "),13))
	{
		ret = AddApp(lpCmdLine+8,TRUE,TRUE,TRUE,NULL);
		OleUninitialize();
		return ret;
	}
	if(!_tcsnicmp(lpCmdLine,_T("remove "),7))
	{
		ret =  DelApp(lpCmdLine+7,TRUE,NULL);
		OleUninitialize();
		return ret;
	}
	if (!_tcsnicmp(lpCmdLine, _T("profile_install"), 15))
	{
		UpgradeDXGLTestToDXGLCfg();
		LPDIRECTDRAW lpdd;
		GetCurrentConfig(&tmpcfg, FALSE);
		OleUninitialize();
		return 0;
	}
	icc.dwSize = sizeof(icc);
	icc.dwICC = ICC_WIN95_CLASSES;
	comctl32 = LoadLibrary(_T("comctl32.dll"));
	if (comctl32) iccex = (BOOL (WINAPI *)(LPINITCOMMONCONTROLSEX))GetProcAddress(comctl32,"InitCommonControlsEx");
	if(iccex) iccex(&icc);
	else InitCommonControls();
	hinstance = hInstance;
	GetModuleFileName(NULL,hlppath,MAX_PATH);
	GetDirFromPath(hlppath);
	_tcscat(hlppath,_T("\\dxgl.chm"));
	if (!hUser32) hUser32 = GetModuleHandle(_T("user32.dll"));
	if (hUser32) __TrackMouseEvent = (BOOL(WINAPI*)(LPTRACKMOUSEEVENT))GetProcAddress(hUser32, "TrackMouseEvent");
	#ifdef _M_X64
	hMutex = CreateMutex(NULL, TRUE, _T("DXGLConfigMutex_x64"));
	#else
	hMutex = CreateMutex(NULL, TRUE, _T("DXGLConfigMutex"));
	#endif
	if (GetLastError() == ERROR_ALREADY_EXISTS)
	{
		// Find DXGL Config window
		hWnd = FindWindow(NULL, dxglcfgname);
		// Focus DXGL Config window
		if (hWnd) SetForegroundWindow(hWnd);
		OleUninitialize();
		return 0;
	}
	LoadParams(lpCmdLine);
	GetCurrentConfig(&currcfg, FALSE);
	result = StartDXGLCFGWinUI();
	if(!result) result = DialogBox(hInstance,MAKEINTRESOURCE(IDD_DXGLCFG),0,(DLGPROC)DXGLCfgCallback);
	if (hMutex) ReleaseMutex(hMutex);
	if (hMutex) CloseHandle(hMutex);
	if (cfgdata.apps)
	{
		for (i = 0; i < cfgdata.appcount; i++)
		{
			if (cfgdata.apps[i].name) free(cfgdata.apps[i].name);
			if(cfgdata.apps[i].regkey) free(cfgdata.apps[i].regkey);
		}
		free(cfgdata.apps);
	}
	if (comctl32) FreeLibrary(comctl32);
	if (msimg32) FreeLibrary(msimg32);
#ifdef _DEBUG
	_CrtDumpMemoryLeaks();
#endif
	if (result == 4) RestartDXGLCfg();
	OleUninitialize();
	return 0;
}
