#pragma once

#include <winrt/Slipway.h>

#include "MainWindow.g.h"

namespace winrt::Sample::implementation
{

struct MainWindow : MainWindowT<MainWindow>
{
    void InitializeComponent();
};

} // namespace winrt::Sample::implementation
