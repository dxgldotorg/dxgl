#include "pch.h"
#include "TracingPage.xaml.h"
#if __has_include("TracingPage.g.cpp")
#include "TracingPage.g.cpp"
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::dxglcfg_winui::implementation
{
    void TracingPage::InitializeComponent()
    {
        TracingPageT::InitializeComponent();
        #ifndef _M_X64
        dxglcfg_Tracex64Notice().IsOpen(false);
        #endif
    }

    int32_t TracingPage::MyProperty()
    {
        throw hresult_not_implemented();
    }

    void TracingPage::MyProperty(int32_t /* value */)
    {
        throw hresult_not_implemented();
    }
}
