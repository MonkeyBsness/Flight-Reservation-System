#pragma once

#include <initializer_list>
#include <string_view>

// CRTP mixin providing INotifyPropertyChanged support for C++/WinRT ViewModels.
template <typename D>
struct BindableBase
{
    winrt::event_token PropertyChanged(winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
    {
        return m_propertyChanged.add(handler);
    }

    void PropertyChanged(winrt::event_token const& token) noexcept
    {
        m_propertyChanged.remove(token);
    }

protected:
    void Raise(std::wstring_view name)
    {
        m_propertyChanged(*static_cast<D*>(this), winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{ name });
    }

    void RaiseMany(std::initializer_list<std::wstring_view> names)
    {
        for (auto n : names) Raise(n);
    }

    template <typename T>
    void SetProperty(T& field, T const& value, std::wstring_view name)
    {
        if (field == value) return;
        field = value;
        Raise(name);
    }

private:
    winrt::event<winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
};
