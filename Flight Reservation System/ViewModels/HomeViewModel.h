#pragma once

#include "HomeViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct HomeViewModel : HomeViewModelT<HomeViewModel>, BindableBase<HomeViewModel>
    {
        HomeViewModel();

        winrt::hstring PromotionTitle() const { return m_promotionTitle; }
        void SetPromotionTitle(winrt::hstring const& value) { SetProperty(m_promotionTitle, value, L"PromotionTitle"); }
        winrt::hstring PromotionText() const { return m_promotionText; }
        void SetPromotionText(winrt::hstring const& value) { SetProperty(m_promotionText, value, L"PromotionText"); }
        winrt::Microsoft::UI::Xaml::Visibility PromotionVisibility() const { return m_promotionVisibility; }
        void SetPromotionVisibility(winrt::Microsoft::UI::Xaml::Visibility value) { SetProperty(m_promotionVisibility, value, L"PromotionVisibility"); }
        bool HasPopup() const { return m_hasPopup; }
        void SetHasPopup(bool value) { SetProperty(m_hasPopup, value, L"HasPopup"); }
        winrt::hstring PopupTitle() const { return m_popupTitle; }
        void SetPopupTitle(winrt::hstring const& value) { SetProperty(m_popupTitle, value, L"PopupTitle"); }
        winrt::hstring PopupText() const { return m_popupText; }
        void SetPopupText(winrt::hstring const& value) { SetProperty(m_popupText, value, L"PopupText"); }

    private:
        winrt::hstring m_promotionTitle;
        winrt::hstring m_promotionText;
        winrt::Microsoft::UI::Xaml::Visibility m_promotionVisibility = winrt::Microsoft::UI::Xaml::Visibility::Collapsed;
        bool m_hasPopup = false;
        winrt::hstring m_popupTitle;
        winrt::hstring m_popupText;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct HomeViewModel : HomeViewModelT<HomeViewModel, implementation::HomeViewModel>
    {
    };
}
