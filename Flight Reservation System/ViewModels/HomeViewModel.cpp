#include "pch.h"
#include "HomeViewModel.h"
#if __has_include("HomeViewModel.g.cpp")
#include "HomeViewModel.g.cpp"
#endif

#include "../Services/Headers/PromotionService.h"

namespace
{
    std::string Describe(Promotion const& p)
    {
        std::string text = p.description;
        if (p.discountPercent > 0) text += " (" + std::to_string(p.discountPercent) + "% off)";
        return text;
    }
}

namespace winrt::Flight_Reservation_System::implementation
{
    HomeViewModel::HomeViewModel()
    {
        std::optional<Promotion> current, popup;
        Ui::Try([&] {
            auto promotions = AppHost::Get<PromotionService>();
            current = promotions->GetCurrentPromotion();
            popup = promotions->GetPromotionToShow();
        });

        if (current)
        {
            m_promotionTitle = Ui::H("This month's offer: " + current->title);
            m_promotionText = Ui::H(Describe(*current));
            m_promotionVisibility = Ui::Visibility::Visible;
        }
        if (popup)
        {
            m_hasPopup = true;
            m_popupTitle = Ui::H(popup->title);
            m_popupText = Ui::H(Describe(*popup));
        }
    }
}
