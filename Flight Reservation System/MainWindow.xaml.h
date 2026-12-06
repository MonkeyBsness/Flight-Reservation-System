#pragma once

#include "MainWindow.g.h"

namespace winrt::Flight_Reservation_System::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow()
        {
        }
    };
}

namespace winrt::Flight_Reservation_System::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}
