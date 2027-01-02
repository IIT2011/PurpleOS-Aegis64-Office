/*
 * Purple OS / Aegis64 font directory scanner implementation.
 */
#include "purpleos_fonts.hxx"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace purpleos {

std::vector<std::string> defaultFontDirectories()
{
    return {
        "/System/Fonts",
        "/System/Core/Fonts",
        "/lo/share/fonts/truetype",
        "/lo/share/fonts/opentype",
        "/lo/program/resource/common/fonts",
        "share/fonts/truetype",
        "share/fonts/opentype",
    };
}

bool isSupportedFontFile(const std::string& filename)
{
    const size_t dot = filename.rfind('.');
    if (dot == std::string::npos || dot == 0 || filename[dot - 1] == '/' || filename[dot - 1] == '\\' || dot + 1 >= filename.size())
        return false;
    std::string ext = filename.substr(dot + 1);
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == "ttf" || ext == "otf" || ext == "ttc" || ext == "woff2";
}

std::vector<std::string> scanFontDirectories(const std::vector<std::string>& dirs)
{
    std::vector<std::string> out;
    namespace fs = std::filesystem;
    for (const auto& dir : dirs)
    {
        std::error_code ec;
        if (!fs::is_directory(dir, ec))
            continue;
        for (const auto& entry : fs::recursive_directory_iterator(dir, ec))
        {
            if (ec)
                break;
            if (!entry.is_regular_file(ec))
                continue;
            const std::string path = entry.path().string();
            if (isSupportedFontFile(path))
                out.push_back(path);
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

} // namespace purpleos
