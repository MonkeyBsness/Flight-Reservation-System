#pragma once

#include "MyBookingsViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct MyBookingsViewModel : MyBookingsViewModelT<MyBookingsViewModel>, BindableBase<MyBookingsViewModel>
    {
        MyBookingsViewModel();

        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> Bookings() const { return m_bookings; }
        winrt::hstring Message() const { return m_message; }
        void SetMessage(winrt::hstring const& value) { SetProperty(m_message, value, L"Message"); }

        void Refresh();

    private:
        winrt::Windows::Foundation::Collections::IObservableVector<winrt::Windows::Foundation::IInspectable> m_bookings = winrt::single_threaded_observable_vector<winrt::Windows::Foundation::IInspectable>();
        winrt::hstring m_message;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct MyBookingsViewModel : MyBookingsViewModelT<MyBookingsViewModel, implementation::MyBookingsViewModel>
    {
    };
}
