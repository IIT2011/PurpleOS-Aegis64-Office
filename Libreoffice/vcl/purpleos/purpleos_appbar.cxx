/*
 * Purple OS / Aegis64 dynamic native Application Bar bridge implementation.
 */
#include "purpleos_appbar.hxx"
#include "purpleos_bridge.h"

#include <cstdio>

extern "C" __attribute__((weak)) int purpleos_appbar_publish_json(
    const char* json,
    size_t len)
{
    (void)json;
    (void)len;
    return 0;
}

namespace purpleos {

namespace {

constexpr size_t kMaxBarSpecBytes = 4096;
constexpr size_t kMaxMenuTitleBytes = 32;
constexpr size_t kMaxItemLabelBytes = 40;
constexpr size_t kMaxShortcutBytes = 16;

std::string jsonEscape(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20)
                {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                }
                else
                {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    return out;
}

/* Strip line breaks and `|` delimiters and clamp safely on UTF-8 boundaries. */
std::string sanitizeSpecField(const std::string& s, size_t maxBytes)
{
    std::string out;
    out.reserve(s.size() < maxBytes ? s.size() : maxBytes);
    for (unsigned char c : s)
    {
        if (c == '\n' || c == '\r' || c == '|' || c == '\0')
            continue;
        if (c < 0x20)
            continue;
        if (out.size() + 1 > maxBytes)
            break;
        out.push_back(static_cast<char>(c));
    }
    /* Avoid leaving a truncated UTF-8 continuation sequence at the tail. */
    while (!out.empty() && (static_cast<unsigned char>(out.back()) & 0xC0) == 0x80)
        out.pop_back();
    if (!out.empty() && static_cast<unsigned char>(out.back()) >= 0xC0)
        out.pop_back();
    return out;
}

} // namespace

void AppBarBridge::setWindowId(uint64_t windowId)
{
    if (m_windowId != windowId)
    {
        m_windowId = windowId;
        m_dirty = true;
    }
}

void AppBarBridge::setModule(std::string moduleName)
{
    if (m_state.moduleName != moduleName)
    {
        m_state.moduleName = std::move(moduleName);
        m_dirty = true;
    }
}

void AppBarBridge::setDocument(std::string title, bool modified)
{
    if (m_state.documentTitle != title || m_state.modified != modified)
    {
        m_state.documentTitle = std::move(title);
        m_state.modified = modified;
        m_dirty = true;
    }
}

void AppBarBridge::setMenus(std::vector<AppBarMenu> menus)
{
    m_state.menus = std::move(menus);
    m_dirty = true;
}

std::string AppBarBridge::serializeJson() const
{
    std::string out;
    out.reserve(512);
    out += "{\"app_id\":\"";
    out += jsonEscape(m_state.appId);
    out += "\",\"module\":\"";
    out += jsonEscape(m_state.moduleName);
    out += "\",\"title\":\"";
    out += jsonEscape(m_state.documentTitle);
    out += "\",\"modified\":";
    out += (m_state.modified ? "true" : "false");
    out += ",\"menus\":[";
    for (size_t i = 0; i < m_state.menus.size(); ++i)
    {
        if (i > 0) out.push_back(',');
        const auto& m = m_state.menus[i];
        out += "{\"id\":\"";
        out += jsonEscape(m.id);
        out += "\",\"label\":\"";
        out += jsonEscape(m.label);
        out += "\",\"enabled\":";
        out += (m.enabled ? "true" : "false");
        out += ",\"items\":[";
        for (size_t j = 0; j < m.items.size(); ++j)
        {
            if (j > 0) out.push_back(',');
            const auto& it = m.items[j];
            out += "{\"id\":\"";
            out += jsonEscape(it.id);
            out += "\",\"label\":\"";
            out += jsonEscape(it.label);
            out += "\",\"shortcut\":\"";
            out += jsonEscape(it.shortcut);
            out += "\",\"enabled\":";
            out += (it.enabled ? "true" : "false");
            out += ",\"checked\":";
            out += (it.checked ? "true" : "false");
            out.push_back('}');
        }
        out += "]}";
    }
    out += "]}";
    return out;
}

std::string AppBarBridge::serializeBarSpec()
{
    m_idMap.clear();
    std::string out;
    out.reserve(512);
    uint32_t nextId = 1;

    for (const auto& m : m_state.menus)
    {
        if (!m.enabled)
            continue;
        const std::string title = sanitizeSpecField(m.label, kMaxMenuTitleBytes);
        if (title.empty())
            continue;
        std::string header = "M:" + title + "\n";
        if (out.size() + header.size() > kMaxBarSpecBytes)
            break;
        out += header;

        for (const auto& it : m.items)
        {
            if (!it.enabled)
                continue;
            const std::string label = sanitizeSpecField(it.label, kMaxItemLabelBytes);
            if (label.empty())
                continue;
            const std::string shortcut = sanitizeSpecField(it.shortcut, kMaxShortcutBytes);
            const uint32_t actionId = nextId++;
            std::string line = "I:" + label + "|" + shortcut + "|" + std::to_string(actionId) + "\n";
            if (out.size() + line.size() > kMaxBarSpecBytes)
                return out;
            m_idMap[actionId] = it.id;
            out += line;
        }
    }
    return out;
}

bool AppBarBridge::syncIfDirty()
{
    if (!m_dirty)
        return false;
    bool ok = true;
    const std::string spec = serializeBarSpec();
    if (m_windowId != 0)
        ok = (purpleos_app_menu_export(m_windowId, spec.data(), spec.size()) >= 0);

    const std::string json = serializeJson();
    if (purpleos_appbar_publish_json(json.data(), json.size()) < 0)
        ok = false;

    if (ok)
        m_dirty = false;
    return ok;
}

bool AppBarBridge::dispatchAction(const std::string& actionId) const
{
    if (!m_onAction || actionId.empty())
        return false;
    m_onAction(actionId);
    return true;
}

bool AppBarBridge::dispatchActionById(uint32_t numericActionId) const
{
    const auto it = m_idMap.find(numericActionId);
    if (it == m_idMap.end())
        return false;
    return dispatchAction(it->second);
}

} // namespace purpleos
