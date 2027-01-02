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
#include "AboutPage.xaml.h"
#if __has_include("AboutPage.g.cpp")
#include "AboutPage.g.cpp"
#endif

#include "App.xaml.h"
#include "dxglcfg-winui.h"

using namespace winrt;
using namespace Microsoft::UI;
using namespace Microsoft::UI::Xaml;

namespace winrt::dxglcfg_winui::implementation
{
    AboutPage::AboutPage()
    {}

    int32_t AboutPage::MyProperty()
    {
        throw hresult_not_implemented();
    }

    void AboutPage::MyProperty(int32_t /* value */)
    {
        throw hresult_not_implemented();
    }
    void AboutPage::dxglcfg_WinUIOptOut_Click(IInspectable const& sender, RoutedEventArgs const& e)
    {
        HKEY hKey;
        RegCreateKeyEx(HKEY_CURRENT_USER, regkeyglobal, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &hKey, NULL);
        if (hKey)
        {
            CfgWriteBool(hKey, TRUE, TRUE, _T("WinUIOptOut"));
            RegCloseKey(hKey);
        }
        exitcode = IDRETRY;
        
        MainWindow window = App::GetWindow().try_as<MainWindow>();
        window.Close();
    }
}

