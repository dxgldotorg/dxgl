// DXGL
// Copyright (C) 2026-2027 William Feely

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

#pragma once
#ifndef _DXGLCFG_WINUI_H
#define _DXGLCFG_WINUI_H

#ifdef _M_X64
const TCHAR installdir[] = _T("InstallDir_x64");
const TCHAR regglobal[] = _T("Global_x64");
const TCHAR profilespath[] = _T("Software\\DXGL\\Profiles_x64");
const TCHAR profilespath2[] = _T("Software\\DXGL\\Profiles_x64\\");
const TCHAR dxglcfgname[] = _T("DXGL Config (x64)");
#else
const TCHAR installdir[] = _T("InstallDir");
const TCHAR regglobal[] = _T("Global");
const TCHAR profilespath[] = _T("Software\\DXGL\\Profiles");
const TCHAR profilespath2[] = _T("Software\\DXGL\\Profiles\\");
const TCHAR dxglcfgname[] = _T("DXGL Config");
#endif

extern DXGLCFG currcfg;
extern CFGDATA cfgdata;
extern int exitcode;

extern HMODULE hDxglcfg;  // HMODULE for parent EXE to extract resources from

extern void (*_RunDXGLTest)(int testnum, int width, int height, int bpp, int refresh, int backbuffers, int apiver,
	int filter, int msaa, double fps, bool fullscreen, bool resizable, BOOL is3d, BOOL softd3d, HWND parent);
int WINAPI RunDXGLConfigWinUI(void *rundxgltest, unsigned int tab, DWORD app);

#endif //_DXGLCFG_WINUI_H