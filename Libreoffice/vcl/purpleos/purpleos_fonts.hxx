/*
 * Purple OS / Aegis64 font directory scanner for LibreOffice VCL.
 *
 * Supplies canonical Purple OS & embedded LibreOffice font search paths and
 * filters supported font files (.ttf, .otf, .ttc, .woff2) for static
 * FreeType/HarfBuzz/fontconfig initialization.
 */
#pragma once

#include <string>
#include <vector>

namespace purpleos {

std::vector<std::string> defaultFontDirectories();
bool isSupportedFontFile(const std::string& filename);
std::vector<std::string> scanFontDirectories(const std::vector<std::string>& dirs);

} // namespace purpleos
