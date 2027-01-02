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
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

#include <winrt/Windows.UI.Xaml.Interop.h>

#include "../dxglcfg/resource.h"
#include "dxglcfg-winui.h"
#include "util.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
using namespace winrt::Microsoft::UI::Windowing;
using namespace winrt::Windows::Storage::Streams;
using namespace winrt::Microsoft::UI::Xaml::Media::Imaging;

BOOL darkmode = FALSE;
BOOL accentborder = FALSE;
DWORD accentcolor = 0;

namespace winrt::dxglcfg_winui::implementation
{
    LRESULT CALLBACK MainWindow::SubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR refdata)
    {
        UNREFERENCED_PARAMETER(id);
        MainWindow *window = reinterpret_cast<MainWindow*>(refdata);
        switch (msg)
        {
        case WM_NCCALCSIZE:
            if (wParam)
            {
                LRESULT ret = DefSubclassProc(hwnd, msg, wParam, lParam);
                NCCALCSIZE_PARAMS *params = (NCCALCSIZE_PARAMS*)lParam;
                UINT dpi = GetDpiForWindow(hwnd);
                params->rgrc[0].top -= MulDiv(1, dpi, 96);
                return ret;
            }
            else return DefSubclassProc(hwnd, msg, wParam, lParam);
        case WM_SETTINGCHANGE:
            if (lParam)
            {
                if (!_tcscmp((TCHAR*)lParam, _T("ImmersiveColorSet")))
                {
                    GetThemeInfo(&darkmode, &accentborder, &accentcolor, &currcfg);
                    return TRUE;
                }
            }
            return DefSubclassProc(hwnd, msg, wParam, lParam);
        case WM_DESTROY:
            window->xamlroot = nullptr;
            break;
        default:
            return DefSubclassProc(hwnd, msg, wParam, lParam);
        }
        return DefSubclassProc(hwnd, msg, wParam, lParam);
    }
    MainWindow::MainWindow()
    {}
    void MainWindow::InitializeComponent()
    {
        MainWindowT::InitializeComponent();
        ExtendsContentIntoTitleBar(true);
        Title(dxglcfgname);
        SystemBackdrop(Media::MicaBackdrop());
        if (!hDxglcfg) hDxglcfg = GetModuleHandle(NULL);
        auto windowNative = try_as<IWindowNative>();
        windowNative->get_WindowHandle(&hwnd);
        SetWindowSubclass(hwnd, SubclassProc, 1, reinterpret_cast<DWORD_PTR>(this));
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        SetTitleIcon();
        switch (currcfg.DarkMode)
        {
        case 0:
        default:
            DXGLCFGMainGrid().RequestedTheme(ElementTheme::Default);
            break;
        case 1:
            DXGLCFGMainGrid().RequestedTheme(ElementTheme::Dark);
            break;
        case 2:
            DXGLCFGMainGrid().RequestedTheme(ElementTheme::Light);
            break;
        }
        AppWindow().TitleBar().PreferredHeightOption(TitleBarHeightOption::Tall);
        DXGLCFGTitlebar().Title(dxglcfgname);
#ifdef _DEBUG
        DXGLCFGTitlebar().Subtitle(L"Debug");
#endif
        EnumerateAppConfigs(&cfgdata);
        MainNav().SelectedItem(MainNav().MenuItems().GetAt(0));

        Activate();
    }
    winrt::fire_and_forget MainWindow::SetTitleIcon()
    {
        HICON appicon;
        try
        {
            appicon = (HICON)LoadImage(hDxglcfg, MAKEINTRESOURCE(IDI_DXGL), IMAGE_ICON,
                GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
            IRandomAccessStream stream = co_await ReadIconAsync(appicon, GetDpiForWindow(hwnd));
            auto bitmapsource = BitmapImage();
            co_await bitmapsource.SetSourceAsync(stream);
            ImageIconSource titlebaricon;
            titlebaricon.ImageSource(bitmapsource);
            DXGLCFGTitlebar().IconSource(titlebaricon);
            DestroyIcon(appicon);
        }
        catch (hresult_error const& error) { UNREFERENCED_VARIABLE(error); }

    }
    void MainWindow::DXGLCFG_PaneToggleRequested(IInspectable const &sender, IInspectable const &e)
    {
        UNREFERENCED_PARAMETER(sender);
        UNREFERENCED_PARAMETER(e);
        this->MainNav().IsPaneOpen(!this->MainNav().IsPaneOpen());
    }
    void MainWindow::MainNav_SelectionChanged(NavigationView const &sender, NavigationViewSelectionChangedEventArgs const& args)
    {
        UNREFERENCED_PARAMETER(sender);
        auto selecteditem = args.SelectedItemContainer();
        hstring name = selecteditem.Name();
        if (name == L"TabDisplay")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::DisplayPage>());
        }
        else if (name == L"TabEffects")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::EffectsPage>());
        }
        else if (name == L"Tab3DGraphics")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::Graphics3DPage>());
        }
        else if (name == L"TabAdvanced")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::AdvancedPage>());
        }
        else if (name == L"TabDebug")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::DebugPage>());
        }
        else if (name == L"TabHacks")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::HacksPage>());
        }
        else if (name == L"TabTracing")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::TracingPage>());
        }
        else if (name == L"TabGfxTest")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::TestGraphicsPage>());
        }
        else if (name == L"TabAbout")
        {
            RootFrame().Navigate(xaml_typename<dxglcfg_winui::AboutPage>());
        }
        else
        {
            RootFrame().Content(nullptr);
        }
    }
}

