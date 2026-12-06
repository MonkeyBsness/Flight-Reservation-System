#pragma once

#include "ConfirmationViewModel.g.h"
#include "BindableBase.h"
#include "UiHelpers.h"

#include <optional>
#include <string>
#include <vector>

namespace winrt::Flight_Reservation_System::implementation
{
    struct ConfirmationViewModel : ConfirmationViewModelT<ConfirmationViewModel>, BindableBase<ConfirmationViewModel>
    {
        ConfirmationViewModel();

        winrt::hstring Summary() const { return m_summary; }
        void SetSummary(winrt::hstring const& value) { SetProperty(m_summary, value, L"Summary"); }

        void ContinueBooking();
        void ViewBookings();

    private:
        winrt::hstring m_summary;
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct ConfirmationViewModel : ConfirmationViewModelT<ConfirmationViewModel, implementation::ConfirmationViewModel>
    {
    };
}
