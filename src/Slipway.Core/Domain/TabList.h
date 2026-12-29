#pragma once

#include <algorithm>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace slipway
{

// Tabs in their order, of which one is active as soon as there is one. Tab is cheap to copy and compare,
// such as a shared_ptr.
template <typename Tab> class TabList
{
public:
    static constexpr size_t Last = static_cast<size_t>(-1);

    [[nodiscard]] const std::vector<Tab>& All() const noexcept
    {
        return m_tabs;
    }

    // There has to be at least one tab.
    [[nodiscard]] const Tab& Active() const noexcept
    {
        return m_tabs[m_active];
    }

    [[nodiscard]] bool HasSeveral() const noexcept
    {
        return m_tabs.size() > 1;
    }

    [[nodiscard]] std::optional<size_t> IndexOf(const Tab& tab) const
    {
        const auto found = std::ranges::find(m_tabs, tab);
        return found == m_tabs.end() ? std::nullopt
                                     : std::optional{static_cast<size_t>(found - m_tabs.begin())};
    }

    // Last always means the last one. Empty if there are not that many.
    [[nodiscard]] std::optional<Tab> At(size_t index) const
    {
        const size_t wanted = index == Last ? m_tabs.size() - 1 : index;
        return wanted < m_tabs.size() ? std::optional{m_tabs[wanted]} : std::nullopt;
    }

    // Behind the last tab comes the first one. There has to be at least one.
    [[nodiscard]] const Tab& Next() const noexcept
    {
        return m_tabs[(m_active + 1) % m_tabs.size()];
    }

    [[nodiscard]] const Tab& Previous() const noexcept
    {
        return m_tabs[(m_active + m_tabs.size() - 1) % m_tabs.size()];
    }

    // The active tab stays the same, unless this is the first one.
    void Add(Tab tab)
    {
        m_tabs.push_back(std::move(tab));
    }

    // place counts without the tab itself. The active tab stays active.
    void Move(size_t from, size_t place)
    {
        const Tab active = Active();
        Tab tab = std::move(m_tabs[from]);
        m_tabs.erase(m_tabs.begin() + static_cast<std::ptrdiff_t>(from));
        m_tabs.insert(m_tabs.begin() + static_cast<std::ptrdiff_t>(place), std::move(tab));
        Activate(active);
    }

    // Does nothing if the tab is not in the list.
    void Activate(const Tab& tab)
    {
        m_active = IndexOf(tab).value_or(m_active);
    }

    // The one behind the active tab becomes active, or the last one. Returns false if the tab is not in the
    // list.
    bool Remove(const Tab& tab)
    {
        const auto index = IndexOf(tab);
        if (!index)
        {
            return false;
        }
        m_tabs.erase(m_tabs.begin() + static_cast<std::ptrdiff_t>(*index));
        if (*index < m_active || (m_active == m_tabs.size() && m_active > 0))
        {
            --m_active;
        }
        return true;
    }

private:
    std::vector<Tab> m_tabs;
    size_t m_active{};
};

} // namespace slipway
