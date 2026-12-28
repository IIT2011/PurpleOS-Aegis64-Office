/*
 * Purple OS / Aegis64 APDATA01 user-profile adapter implementation.
 */
#include "purpleos_profile.hxx"

#include <cstdint>
#include <cstring>

extern "C" __attribute__((weak)) int purpleos_apdata_set(
    const char* key,
    const void* data,
    size_t len)
{
    (void)key; (void)data; (void)len;
    return -1;
}

extern "C" __attribute__((weak)) int64_t purpleos_apdata_get(
    const char* key,
    void* out_buf,
    size_t cap)
{
    (void)key; (void)out_buf; (void)cap;
    return -1;
}

extern "C" __attribute__((weak)) int purpleos_apdata_del(const char* key)
{
    (void)key;
    return -1;
}

namespace purpleos {

bool isValidVaultKey(const std::string& key)
{
    if (key.empty() || key.size() > 128)
        return false;
    if (key[0] == '/')
        return false;
    for (unsigned char c : key)
    {
        if (c == 0 || c < 0x20 || c == 0x7f)
            return false;
    }
    size_t start = 0;
    while (start <= key.size())
    {
        const size_t slash = key.find('/', start);
        const std::string_view seg = (slash == std::string::npos)
            ? std::string_view(key).substr(start)
            : std::string_view(key).substr(start, slash - start);
        if (seg == "..")
            return false;
        if (slash == std::string::npos)
            break;
        start = slash + 1;
    }
    return true;
}

std::string profilePathToVaultKey(const std::string& rawPath)
{
    if (rawPath.empty())
        return {};
    for (unsigned char c : rawPath)
    {
        if (c == 0 || c < 0x20 || c == 0x7f)
            return {};
    }

    std::string norm = rawPath;
    for (char& ch : norm)
    {
        if (ch == '\\') ch = '/';
    }

    // Strip known LibreOffice user-profile prefixes.
    const char* prefixes[] = {
        ".config/libreoffice/4/user/",
        "libreoffice/4/user/",
        "user/",
    };
    std::string rel;
    bool matched = false;
    for (const char* pfx : prefixes)
    {
        const size_t pos = norm.find(pfx);
        if (pos != std::string::npos)
        {
            rel = norm.substr(pos + std::strlen(pfx));
            matched = true;
            break;
        }
    }
    if (!matched)
    {
        rel = norm;
        while (!rel.empty() && rel.front() == '/')
            rel.erase(rel.begin());
    }
    if (rel.empty())
        return {};

    // Reject path traversal segments and collapse duplicate slashes.
    std::string clean;
    clean.reserve(rel.size());
    size_t start = 0;
    while (start <= rel.size())
    {
        const size_t slash = rel.find('/', start);
        const std::string_view seg = (slash == std::string::npos)
            ? std::string_view(rel).substr(start)
            : std::string_view(rel).substr(start, slash - start);
        if (seg == "..")
            return {};
        if (!seg.empty() && seg != ".")
        {
            if (!clean.empty())
                clean.push_back('/');
            clean.append(seg);
        }
        if (slash == std::string::npos)
            break;
        start = slash + 1;
    }
    if (clean.empty())
        return {};

    std::string key = "profile/" + clean;
    return isValidVaultKey(key) ? key : std::string{};
}

bool profileVaultWrite(const std::string& vaultKey, const void* data, size_t len)
{
    if (!isValidVaultKey(vaultKey))
        return false;
    return purpleos_apdata_set(vaultKey.c_str(), data, len) >= 0;
}

bool profileVaultRead(const std::string& vaultKey, std::string& outData)
{
    if (!isValidVaultKey(vaultKey))
        return false;
    constexpr size_t kMaxBuf = 256 * 1024;
    outData.assign(kMaxBuf, '\0');
    const int64_t n = purpleos_apdata_get(vaultKey.c_str(), outData.data(), outData.size());
    if (n < 0)
    {
        outData.clear();
        return false;
    }
    outData.resize(static_cast<size_t>(n) < outData.size() ? static_cast<size_t>(n) : outData.size());
    return true;
}

bool profileVaultDelete(const std::string& vaultKey)
{
    if (!isValidVaultKey(vaultKey))
        return false;
    return purpleos_apdata_del(vaultKey.c_str()) >= 0;
}

} // namespace purpleos
