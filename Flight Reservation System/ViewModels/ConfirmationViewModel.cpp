#include "pch.h"
#include "ConfirmationViewModel.h"
#if __has_include("ConfirmationViewModel.g.cpp")
#include "ConfirmationViewModel.g.cpp"
#endif

#include "AppState.h"
#include "NavigationService.h"

namespace winrt::Flight_Reservation_System::implementation
{
    ConfirmationViewModel::ConfirmationViewModel()
    {
        auto const& text = AppState::Get().confirmationText;
        m_summary = Ui::H(text.empty() ? std::string("No recent booking to show.") : text);
    }

    void ConfirmationViewModel::ContinueBooking() { NavigationService::Navigate(AppPage::Home); }
    void ConfirmationViewModel::ViewBookings() { NavigationService::Navigate(AppPage::MyBookings); }
}
