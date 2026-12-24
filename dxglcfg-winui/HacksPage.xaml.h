#pragma once

#include "HacksPage.g.h"

namespace winrt::dxglcfg_winui::implementation
{
    struct HacksPage : HacksPageT<HacksPage>
    {
        HacksPage()
        {
            // Xaml objects should not call InitializeComponent during construction.
            // See https://github.com/microsoft/cppwinrt/tree/master/nuget#initializecomponent
        }

        int32_t MyProperty();
        void MyProperty(int32_t value);
    };
}

namespace winrt::dxglcfg_winui::factory_implementation
{
    struct HacksPage : HacksPageT<HacksPage, implementation::HacksPage>
    {
    };
}
