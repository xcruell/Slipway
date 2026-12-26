#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

namespace winrt::Sample::implementation
{

void MainWindow::InitializeComponent()
{
    MainWindowT::InitializeComponent();
    ExtendsContentIntoTitleBar(true);
    TitleBarView().CloseButton().Click([this](auto&&, auto&&) { Close(); });
}

} // namespace winrt::Sample::implementation
