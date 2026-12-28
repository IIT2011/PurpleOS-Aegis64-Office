/*
 * Purple OS / Aegis64 SalMenu model bridging LibreOffice's official menubar
 * (loaded from uiconfig/<module>/menubar/menubar.xml) directly into
 * purpleos::AppBarBridge.
 *
 * Strips LibreOffice mnemonic markers ('~') for clean native display while
 * preserving exact menu order, labels, shortcuts, enabled/checked states, and
 * submenu structure.
 */
#pragma once

#include "purpleos_appbar.hxx"

#include <cstddef>
#include <string>
#include <vector>

namespace purpleos {

struct MenuItemNode {
    std::string id;
    std::string label;
    std::string shortcut;
    bool enabled = true;
    bool checked = false;
    bool separator = false;
    std::vector<MenuItemNode> children;
};

/* Remove LibreOffice accelerator marker '~' (preserving literal "~~"). */
std::string stripMnemonic(const std::string& raw);

class MenuBarMirror final {
public:
    MenuBarMirror() = default;

    void setVisible(bool visible);
    bool isVisible() const { return m_visible; }

    void insertItem(size_t pos, MenuItemNode item);
    void removeItem(size_t pos);
    void setItemText(size_t pos, const std::string& text);
    void setItemEnabled(size_t pos, bool enabled);
    void setItemChecked(size_t pos, bool checked);
    void setItemShortcut(size_t pos, const std::string& shortcut);
    void setSubmenu(size_t pos, std::vector<MenuItemNode> children);

    void clear();
    size_t itemCount() const { return m_topItems.size(); }

    /* Push the exact mirrored LibreOffice menu bar into AppBarBridge. */
    bool syncToAppBar(AppBarBridge& bridge, const std::string& moduleName) const;

private:
    std::vector<MenuItemNode> m_topItems;
    bool m_visible = true;
};

} // namespace purpleos
