#include "pch.h"
#include "App.xaml.h"
#include "MainWindow.xaml.h"
#include "Common/AppHost.h"
#include "ViewModels/NavigationService.h"

#include <filesystem>
#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Windows.Graphics.h>

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::Flight_Reservation_System::implementation
{
    App::App()
    {

#if defined _DEBUG && !defined DISABLE_XAML_GENERATED_BREAK_ON_UNHANDLED_EXCEPTION
        UnhandledException([](IInspectable const&, UnhandledExceptionEventArgs const& e)
        {
            if (IsDebuggerPresent())
            {
                auto errorMessage = e.Message();
                __debugbreak();
            }
        });
#endif
    }

    // Initializes the local SQLite database next to the executable and launches the main window.
    void App::OnLaunched([[maybe_unused]] LaunchActivatedEventArgs const& e)
    {
        std::wstring exePath(4096, L'\0');
        DWORD len = GetModuleFileNameW(nullptr, exePath.data(), static_cast<DWORD>(exePath.size()));
        exePath.resize(len);
        auto dbPath = std::filesystem::path(exePath).parent_path() / L"flights.db";
        AppHost::Initialize(winrt::to_string(dbPath.wstring()));

        window = make<MainWindow>();
        window.AppWindow().Resize(winrt::Windows::Graphics::SizeInt32{ 1280, 900 });

        NavigationService::Initialize(window.Content().as<Microsoft::UI::Xaml::Controls::Frame>());
        NavigationService::Navigate(AppPage::Home);
        window.Activate();
    }
}
