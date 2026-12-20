#include "pch.h"
#include "DebugPage.xaml.h"
#if __has_include("DebugPage.g.cpp")
#include "DebugPage.g.cpp"
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

// To learn more about WinUI, the WinUI project structure,
// and more about our project templates, see: http://aka.ms/winui-project-info.

namespace winrt::dxglcfg_winui::implementation
{
    int32_t DebugPage::MyProperty()
    {
        throw hresult_not_implemented();
    }

    void DebugPage::MyProperty(int32_t /* value */)
    {
        throw hresult_not_implemented();
    }
}
