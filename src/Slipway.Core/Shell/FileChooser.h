#pragma once

#include <functional>
#include <string>

#include "Slipway.Core/Platform/ShellThread.h"

namespace slipway
{

enum class ChoiceKind
{
    AnyFile,
    Folder,
    Image,
};

// The dialogs of Windows in which the user chooses a file or folder.
class FileChooser
{
public:
    explicit FileChooser(ShellThread& thread) noexcept;

    // Belongs to the active window of the calling thread, which is blocked meanwhile. completed runs on the
    // given thread, and not at all if the user cancels.
    void Choose(ChoiceKind kind, std::function<void(std::wstring path)> completed) const;

private:
    ShellThread& m_thread;
};

} // namespace slipway
