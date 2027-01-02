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

#include "pch.h"
#include "resource.h"
#pragma comment(lib, "comctl32.lib")
#include "MainWindow.xaml.h"
#include "dxglcfg-winui.h"

#include <WindowsAppSDK-VersionInfo.h>

using namespace winrt;
using namespace winrt::Microsoft::UI::Windowing;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Xaml::XamlTypeInfo;
using namespace winrt::Microsoft::UI::Xaml::Markup;
using namespace winrt::Windows::UI::Xaml::Interop;

DXGLCFG currcfg;
CFGDATA cfgdata;
int exitcode;

void (*_RunDXGLTest)(int testnum, int width, int height, int bpp, int refresh, int backbuffers, int apiver,
	int filter, int msaa, double fps, bool fullscreen, bool resizable, BOOL is3d, BOOL softd3d, HWND parent) = NULL;

HMODULE hDxglcfg = NULL;  // HMODULE for parent EXE to extract resources from
HMODULE hDxglcfgWinui = NULL;

int WINAPI RunDXGLConfigWinUI(void *rundxgltest, unsigned int tab, DWORD app)
{
	int result;
	GetCurrentConfig(&currcfg, FALSE);
	PACKAGE_VERSION minver = { WINDOWSAPPSDK_RUNTIME_VERSION_UINT64 };
	HRESULT error = MddBootstrapInitialize2(WINDOWSAPPSDK_RELEASE_MAJORMINOR,
		WINDOWSAPPSDK_RELEASE_VERSION_TAG_W,
		minver,	MddBootstrapInitializeOptions_None);
	if (FAILED(error)) return 0;
	/*winrt::init_apartment(winrt::apartment_type::single_threaded);
	Application::Start([](auto&&) {make<DXGLCFGApp>(); });*/
	_RunDXGLTest = (void(*)(int, int, int, int, int, int, int, int, int, double, bool, bool, BOOL, BOOL, HWND)) rundxgltest;
	exitcode = 0;
	result = wWinMain(0, 0, 0, 0);
	MddBootstrapShutdown();
	if (result) return 0;
	else return exitcode;
}
