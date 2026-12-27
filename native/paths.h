#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace awl {

// SDL, the renderer and launcher text use UTF-8, including on Windows.
inline std::string utf8(const std::filesystem::path& path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

inline std::filesystem::path fromUtf8(std::string_view text) {
    return std::u8string(text.begin(), text.end());
}

} // namespace awl
