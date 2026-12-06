#include "pch.h"
#include "SearchPanel.xaml.h"
#if __has_include("SearchPanel.g.cpp")
#include "SearchPanel.g.cpp"
#endif

#include "ViewModels/SearchViewModel.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    SearchPanel::SearchPanel()
    {
        m_viewModel = winrt::make<implementation::SearchViewModel>();
    }

    void SearchPanel::Origin_GotFocus(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto box = sender.try_as<Controls::AutoSuggestBox>();
        if (!box) return;
        m_viewModel.RefreshOriginSuggestions(L"");
        box.IsSuggestionListOpen(true);
    }

    void SearchPanel::Origin_TextChanged(Controls::AutoSuggestBox const& sender, Controls::AutoSuggestBoxTextChangedEventArgs const& args)
    {
        if (args.Reason() != Controls::AutoSuggestionBoxTextChangeReason::UserInput) return;
        m_viewModel.RefreshOriginSuggestions(sender.Text());
        sender.IsSuggestionListOpen(true);
    }

    void SearchPanel::Origin_SuggestionChosen(Controls::AutoSuggestBox const&, Controls::AutoSuggestBoxSuggestionChosenEventArgs const& args)
    {
        m_viewModel.ChooseOrigin(winrt::unbox_value_or<winrt::hstring>(args.SelectedItem(), L""));
    }

    void SearchPanel::Destination_GotFocus(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto box = sender.try_as<Controls::AutoSuggestBox>();
        if (!box) return;
        m_viewModel.RefreshDestinationSuggestions(L"");
        box.IsSuggestionListOpen(true);
    }

    void SearchPanel::Destination_TextChanged(Controls::AutoSuggestBox const& sender, Controls::AutoSuggestBoxTextChangedEventArgs const& args)
    {
        if (args.Reason() != Controls::AutoSuggestionBoxTextChangeReason::UserInput) return;
        m_viewModel.RefreshDestinationSuggestions(sender.Text());
        sender.IsSuggestionListOpen(true);
    }

    void SearchPanel::Destination_SuggestionChosen(Controls::AutoSuggestBox const&, Controls::AutoSuggestBoxSuggestionChosenEventArgs const& args)
    {
        m_viewModel.ChooseDestination(winrt::unbox_value_or<winrt::hstring>(args.SelectedItem(), L""));
    }
}
