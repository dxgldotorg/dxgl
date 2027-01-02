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

#pragma once
#ifndef _CFGMGR_H
#define _CFGMGR_H

#ifdef __cplusplus
extern "C" {
#endif

extern const TCHAR regkeyglobal[];

typedef struct
{
	// [system]
	DWORD NoWriteRegistry;
	DWORD OverrideDefaults;
	DWORD NoOverwrite;
	DWORD SaveSHA256;
	DWORD NoUninstall;
	// [display]
	DWORD scaler;
	DWORD fullmode;
	BOOL colormode;
	DWORD AddColorDepths;
	DWORD AddModes;
	DWORD SortModes;
	DWORD CustomResolutionX;
	DWORD CustomResolutionY;
	DWORD CustomRefresh;
	float DisplayMultiplierX;
	float DisplayMultiplierY;
	BOOL UseSetDisplayConfig;
	DWORD DarkMode;
	DWORD WindowCorner;
	// [scaling]
	DWORD scalingfilter;
	DWORD BltScale;
	DWORD BltThreshold;
	DWORD primaryscale;
	float primaryscalex;
	float primaryscaley;
	float WindowScaleX;
	float WindowScaleY;
	float aspect;
	DWORD DPIScale;
	// [postprocess]
	DWORD postfilter;
	float postsizex;
	float postsizey;
	BOOL EnableShader;
	TCHAR shaderfile[MAX_PATH + 1];
	// [d3d]
	DWORD texfilter;
	DWORD anisotropic;
	DWORD msaa;
	DWORD aspect3d;
	DWORD LowColorRendering;
	DWORD EnableDithering;
	DWORD LimitTextureFormats;
	// [advanced]
	DWORD vsync;
	DWORD TextureFormat;
	DWORD TexUpload;
	BOOL SingleBufferDevice;
	DWORD WindowPosition;
	BOOL RememberWindowSize;
	BOOL RememberWindowPosition;
	BOOL NoResizeWindow;
	DWORD WindowX;
	DWORD WindowY;
	DWORD WindowWidth;
	DWORD WindowHeight;
	BOOL WindowMaximized;
	BOOL CaptureMouse;
	// [debug]
	BOOL DebugNoExtFramebuffer;
	BOOL DebugNoArbFramebuffer;
	BOOL DebugNoES2Compatibility;
	BOOL DebugNoExtDirectStateAccess;
	BOOL DebugNoArbDirectStateAccess;
	BOOL DebugNoSamplerObjects;
	BOOL DebugNoGpuShader4;
	BOOL DebugNoGLSL130;
	BOOL DebugUploadAfterUnlock;
	BOOL DebugBlendDestColorKey;
	BOOL DebugNoMouseHooks;
	BOOL DebugNoPaletteRedraw;
	DWORD DebugMaxGLVersionMajor;
	DWORD DebugMaxGLVersionMinor;
	DWORD DebugTraceLevel;
	// [hacks]
	BOOL HackCrop640480to640400;
	DWORD HackAutoExpandViewport;
	DWORD HackAutoExpandViewportCompare;
	DWORD HackAutoExpandViewportValue;
	BOOL HackNoTVRefresh;
	BOOL HackSetCursor;
	DWORD HackPaletteDelay;
	BOOL HackPaletteVsync;
	ULONGLONG HackAffinityMask;
	DWORD VertexBufferSize;
	DWORD IndexBufferSize;
	DWORD UnpackBufferSize;
	DWORD CmdBufferSize;
	DWORD MaxSpinCount;
	// internal
	BOOL Windows8Detected;
	BOOL Windows10CUDetected;
	BOOL ParsedAddColorDepths;
	BOOL ParsedAddModes;
	TCHAR regkey[MAX_PATH + 80];
	// WinUI opt out
	BOOL WinUIOptOut;
	// For parsing .ini file
	TCHAR inipath[MAX_PATH];
	// System information
	ULONGLONG SystemRAM;
	ULONGLONG VideoRAM;
} DXGLCFG;

typedef struct
{
	BOOL NoOverwrite;
	char sha256[65];
	char sha256comp[65];
	BOOL NoUninstall;
} app_ini_options;

typedef struct
{
	LPTSTR regkey;
	LPTSTR name;
	HICON icon;
	BOOL icon_shared;
	BOOL dirty;
	DXGLCFG cfg;
	DXGLCFG mask;
	TCHAR path[MAX_PATH];
	BOOL builtin;
} app_setting;

typedef struct
{
	app_setting *apps;
	int appcount;
	int maxapps;
	DXGLCFG *selectedcfg;
	DXGLCFG *selectedmask;
	BOOL tristate;
	DWORD current_app;
	DWORD startup_app;
	BOOL modelistdirty;
	BOOL *dirty;
	BOOL msaa_available;
	int corecount;
} CFGDATA;

typedef struct
{
	TCHAR InstallPath[MAX_PATH + 1];
	WCHAR InstallPathLowercase[MAX_PATH + 1];
	TCHAR EXEFile[MAX_PATH + 1];
	TCHAR OldKey[MAX_PATH + 1];
	TCHAR crc32[9];
	BOOL nocrc;
	SHA256_HASH PathHash;
	TCHAR PathHashString[65];
	BOOL exe_found;
} CFGREG;

BOOL CfgReadBool(HKEY hKey, BOOL original, BOOL *mask, LPCTSTR value);
DWORD CfgReadDeprecatedBool(HKEY hKey, DWORD original, DWORD *mask, LPCTSTR value, DWORD true_value, DWORD false_value);
DWORD CfgReadDWORDWithObsolete(HKEY hKey, DWORD original, DWORD *mask, LPCTSTR value,
	unsigned int obsolete_count, ...); // obsolete items are LPCTSTRs
ULONGLONG CfgReadQWORD(HKEY hKey, ULONGLONG original, ULONGLONG *mask, LPCTSTR value);
DWORD CfgReadDWORD(HKEY hKey, DWORD original, DWORD *mask, LPCTSTR value);
void CfgReadWindowPos(HKEY hKey, DXGLCFG *cfg, DXGLCFG *cfgmask);
float CfgReadFloatWithObsolete(HKEY hKey, float original, float *mask, LPCTSTR value,
	unsigned int obsolete_count, ...); // obsolete items are LPCTSTRs
float CfgReadFloat(HKEY hKey, float original, float *mask, LPCTSTR value);
void CfgReadPath(HKEY hKey, TCHAR *path, TCHAR *mask, LPCTSTR value);

void CfgWriteBool(HKEY hKey, BOOL value, BOOL mask, LPCTSTR name);
void CfgWriteDWORDDeleteObsolete(HKEY hKey, DWORD value, DWORD mask, LPCTSTR name,
	unsigned int obsolete_count, ...); // obsolete items are LPCTSTRs
void CfgWriteQWORD(HKEY hKey, ULONGLONG value, ULONGLONG mask, LPCTSTR name);
void CfgWriteDWORD(HKEY hKey, DWORD value, DWORD mask, LPCTSTR name);
void CfgWritePath(HKEY hKey, const TCHAR *path, const TCHAR *mask, LPCTSTR name);
void CfgWriteFloatDeleteObsolete(HKEY hKey, float value, float mask, LPCTSTR name,
	unsigned int obsolete_count, ...); // obsolete items are LPCTSTRs
void CfgWriteFloat(HKEY hKey, float value, float mask, LPCTSTR name);


void ReadSettings(HKEY hKey, DXGLCFG *cfg, DXGLCFG *mask, BOOL global, BOOL dll, LPTSTR dir);
void WriteSettings(HKEY hKey, const DXGLCFG *cfg, const DXGLCFG *mask);
DWORD WriteINI(DXGLCFG *cfg, DXGLCFG *mask, LPCTSTR path, HWND hWnd);
void GetCurrentConfig(DXGLCFG *cfg, BOOL initial);
void GetGlobalConfig(DXGLCFG *cfg, BOOL initial);
void GetGlobalConfigWithMask(DXGLCFG *cfg, DXGLCFG *mask, BOOL initial);
void SetGlobalConfig(const DXGLCFG *cfg, const DXGLCFG *mask);
void GetConfig(DXGLCFG *cfg, DXGLCFG *mask, LPCTSTR name);
void SetConfig(const DXGLCFG *cfg, const DXGLCFG *mask, LPCTSTR name);
void GetDirFromPath(LPTSTR path);
void UpgradeDXGLTestToDXGLCfg();
void UpgradeConfig();
void ReadAppINIOptions(LPCTSTR path, app_ini_options *options);
void SaveWindowSettings(const DXGLCFG *cfg);
BOOL CheckProfileExists(LPTSTR path);
LPTSTR MakeNewConfig(LPTSTR path);
void GetDefaultConfig(DXGLCFG *cfg);


void EnumerateAppConfigs(CFGDATA *cfgdata);


#ifdef __cplusplus
}
#endif

#endif //_CFGMGR_H