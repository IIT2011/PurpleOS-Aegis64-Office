/*
 * Purple OS / Aegis64 SalMenu mirror implementation.
 */
#include "purpleos_menu.hxx"

namespace purpleos {

std::string stripMnemonic(const std::string& raw)
{
    std::string out;
    out.reserve(raw.size());
    for (size_t i = 0; i < raw.size(); ++i)
    {
        if (raw[i] == '~')
        {
            if (i + 1 < raw.size() && raw[i + 1] == '~')
            {
                out.push_back('~');
                ++i;
            }
            continue;
        }
        out.push_back(raw[i]);
    }
    return out;
}

void MenuBarMirror::setVisible(bool visible)
{
    m_visible = visible;
}

void MenuBarMirror::insertItem(size_t pos, MenuItemNode item)
{
    item.label = stripMnemonic(item.label);
    if (pos >= m_topItems.size())
        m_topItems.push_back(std::move(item));
    else
        m_topItems.insert(m_topItems.begin() + static_cast<ptrdiff_t>(pos), std::move(item));
}

void MenuBarMirror::removeItem(size_t pos)
{
    if (pos < m_topItems.size())
        m_topItems.erase(m_topItems.begin() + static_cast<ptrdiff_t>(pos));
}

void MenuBarMirror::setItemText(size_t pos, const std::string& text)
{
    if (pos < m_topItems.size())
        m_topItems[pos].label = stripMnemonic(text);
}

void MenuBarMirror::setItemEnabled(size_t pos, bool enabled)
{
    if (pos < m_topItems.size())
        m_topItems[pos].enabled = enabled;
}

void MenuBarMirror::setItemChecked(size_t pos, bool checked)
{
    if (pos < m_topItems.size())
        m_topItems[pos].checked = checked;
}

void MenuBarMirror::setItemShortcut(size_t pos, const std::string& shortcut)
{
    if (pos < m_topItems.size())
        m_topItems[pos].shortcut = shortcut;
}

void MenuBarMirror::setSubmenu(size_t pos, std::vector<MenuItemNode> children)
{
    if (pos >= m_topItems.size())
        return;
    for (auto& c : children)
        c.label = stripMnemonic(c.label);
    m_topItems[pos].children = std::move(children);
}

void MenuBarMirror::clear()
{
    m_topItems.clear();
}

bool MenuBarMirror::syncToAppBar(AppBarBridge& bridge, const std::string& moduleName) const
{
    bridge.setModule(moduleName);
    if (!m_visible)
    {
        bridge.setMenus({});
        return bridge.syncIfDirty();
    }
    std::vector<AppBarMenu> menus;
    menus.reserve(m_topItems.size());
    for (const auto& top : m_topItems)
    {
        if (top.separator)
            continue;
        AppBarMenu m{};
        m.id = top.id;
        m.label = top.label;
        m.enabled = top.enabled;
        m.items.reserve(top.children.size());
        for (const auto& child : top.children)
        {
            if (child.separator)
                continue;
            AppBarAction act{};
            act.id = child.id;
            act.label = child.label;
            act.shortcut = child.shortcut;
            act.enabled = child.enabled;
            act.checked = child.checked;
            m.items.push_back(std::move(act));
        }
        menus.push_back(std::move(m));
    }
    bridge.setMenus(std::move(menus));
    return bridge.syncIfDirty();
}

} // namespace purpleos
