#pragma once

#include "TracingPage.g.h"

namespace winrt::dxglcfg_winui::implementation
{
    struct TracingPage : TracingPageT<TracingPage>
    {
        TracingPage() {}

        void InitializeComponent();
        int32_t MyProperty();
        void MyProperty(int32_t value);
    };
}

namespace winrt::dxglcfg_winui::factory_implementation
{
    struct TracingPage : TracingPageT<TracingPage, implementation::TracingPage>
    {
    };
}
