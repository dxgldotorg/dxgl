#pragma once

#include "TestGraphicsPage.g.h"

namespace winrt::dxglcfg_winui::implementation
{
    struct TestGraphicsPage : TestGraphicsPageT<TestGraphicsPage>
    {
        TestGraphicsPage() {}
        void InitializeComponent();
    };
}

namespace winrt::dxglcfg_winui::factory_implementation
{
    struct TestGraphicsPage : TestGraphicsPageT<TestGraphicsPage, implementation::TestGraphicsPage>
    {
    };
}
