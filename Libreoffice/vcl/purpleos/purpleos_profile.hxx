/*
 * Purple OS / Aegis64 APDATA01 user-profile adapter for LibreOffice.
 *
 * Maps LibreOffice user profile paths (registrymodifications.xcu, recent docs,
 * user templates, extensions, prefs) into bounded, traversal-free keys inside
 * the single `.apapplication` bundle's `APDATA01` user data vault.
 */
#pragma once

#include <cstddef>
#include <string>

namespace purpleos {

/*
 * Normalize a LibreOffice user-profile path (e.g.
 * "/Users/alice/.config/libreoffice/4/user/registrymodifications.xcu" or
 * "user/registrymodifications.xcu") into a safe `APDATA01` vault key
 * (e.g. "profile/registrymodifications.xcu").
 *
 * Returns an empty string if the path escapes the profile directory (`..`),
 * contains NUL/control bytes, or exceeds the 128-byte APDATA01 key limit.
 */
std::string profilePathToVaultKey(const std::string& rawPath);

/* Check whether a normalized APDATA01 key is valid (1..=128 B, safe UTF-8). */
bool isValidVaultKey(const std::string& key);

/*
 * Read/write hooks bound by the Purple OS runtime (weak defaults return -1
 * on host builds so unit tests can substitute an in-memory vault).
 */
bool profileVaultWrite(const std::string& vaultKey, const void* data, size_t len);
bool profileVaultRead(const std::string& vaultKey, std::string& outData);
bool profileVaultDelete(const std::string& vaultKey);

} // namespace purpleos
