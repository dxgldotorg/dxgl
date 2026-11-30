// DXGL
// Copyright (C) 2026 William Feely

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

#include "SettingsExpanderControl.g.h"

namespace winrt::dxglcfg_winui::implementation
{
    struct SettingsExpanderControl : SettingsExpanderControlT<SettingsExpanderControl>
    {
        SettingsExpanderControl();

        hstring Header();
        void Header(hstring const &value);
        static Microsoft::UI::Xaml::DependencyProperty HeaderProperty();

        hstring Description();
        void Description(hstring const &valeu);
        static Microsoft::UI::Xaml::DependencyProperty DescriptionProperty();

        Microsoft::UI::Xaml::VerticalAlignment HeaderVerticalAlignment();
        void HeaderVerticalAlignment(Microsoft::UI::Xaml::VerticalAlignment value);
        static Microsoft::UI::Xaml::DependencyProperty HeaderVerticalAlignmentProperty();

        Microsoft::UI::Xaml::Controls::IconElement HeaderIcon();
        void HeaderIcon(Microsoft::UI::Xaml::Controls::IconElement const &value);
        static Microsoft::UI::Xaml::DependencyProperty HeaderIconProperty();

        winrt::Windows::Foundation::IInspectable HeaderContent();
        void HeaderContent(winrt::Windows::Foundation::IInspectable const &value);
        static Microsoft::UI::Xaml::DependencyProperty HeaderContentProperty();

        winrt::Windows::Foundation::IInspectable ExpandableContent();
        void ExpandableContent(winrt::Windows::Foundation::IInspectable const &value);
        static Microsoft::UI::Xaml::DependencyProperty ExpandableContentProperty();

        bool IsExpanded();
        void IsExpanded(bool value);
        static Microsoft::UI::Xaml::DependencyProperty IsExpandedProperty();
        static void OnIsExpandedChanged(Microsoft::UI::Xaml::DependencyObject const& d,
            Microsoft::UI::Xaml::DependencyPropertyChangedEventArgs const& e);

    };
}

namespace winrt::dxglcfg_winui::factory_implementation
{
    struct SettingsExpanderControl : SettingsExpanderControlT<SettingsExpanderControl, implementation::SettingsExpanderControl>
    {
    };
}
