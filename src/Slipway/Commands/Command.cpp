#include "pch.h"
#include "Slipway/Commands/Command.h"

#include "Slipway/Commands/KeyNames.h"

namespace slipway
{

std::wstring Shortcut::Text() const
{
    return handledElsewhere.empty() ? DescribeKeys(modifiers, key) : handledElsewhere;
}

void Command::Run() const
{
    if (canExecute())
    {
        execute();
    }
}

} // namespace slipway
