/*
 * Purple OS / Aegis64 dynamic native Application Bar bridge for LibreOffice.
 *
 * Publishes LibreOffice's live menu bar, active suite module (Writer, Calc,
 * Impress, Draw, Math, Base), document title, modified indicator, and action
 * dispatch hooks to Purple OS's native top Application Bar (`SYS_APP_MENU_EXPORT`
 * = 0x1121, `M:`/`I:` spec format in `src/ui/bar.rs`) without X11, GTK, Qt, or
 * DBusMenu.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

namespace purpleos {

struct AppBarAction {
    std::string id;
    std::string label;
    std::string shortcut;
    bool enabled = true;
    bool checked = false;
};

struct AppBarMenu {
    std::string id;
    std::string label;
    bool enabled = true;
    std::vector<AppBarAction> items;
};

struct AppBarState {
    std::string appId = "org.libreoffice";
    std::string moduleName = "StartCenter";
    std::string documentTitle;
    bool modified = false;
    std::vector<AppBarMenu> menus;
};

class AppBarBridge final {
public:
    using ActionCallback = std::function<void(const std::string& actionId)>;

    AppBarBridge() = default;

    void setWindowId(uint64_t windowId);
    void setActionHandler(ActionCallback cb) { m_onAction = std::move(cb); }

    /* Dynamically switch active module (Writer/Calc/Impress/Draw/Math/Base). */
    void setModule(std::string moduleName);

    /* Update live active document title and unsaved state indicator. */
    void setDocument(std::string title, bool modified);

    /* Replace top-level menu structure dynamically from LibreOffice SalMenu. */
    void setMenus(std::vector<AppBarMenu> menus);

    /* Emit compact escaped JSON payload for host debugging/inspection. */
    std::string serializeJson() const;

    /*
     * Emit Purple OS `src/ui/bar.rs` line spec (<= 4096 B UTF-8):
     *   M:<title <= 32 B>
     *   I:<label <= 40 B>|<shortcut <= 16 B>|<u32 action_id>
     * Also rebuilds the internal numeric action-ID -> string action-ID map.
     */
    std::string serializeBarSpec();

    /* Push current state via `0x1121` (if window ID set) and weak JSON hook. */
    bool syncIfDirty();

    /* Dispatch a string action ID or numeric `u32` ID from Purple OS bar. */
    bool dispatchAction(const std::string& actionId) const;
    bool dispatchActionById(uint32_t numericActionId) const;

    const AppBarState& state() const { return m_state; }
    bool isDirty() const { return m_dirty; }

private:
    AppBarState m_state{};
    ActionCallback m_onAction{};
    std::unordered_map<uint32_t, std::string> m_idMap{};
    uint64_t m_windowId = 0;
    bool m_dirty = true;
};

} // namespace purpleos
