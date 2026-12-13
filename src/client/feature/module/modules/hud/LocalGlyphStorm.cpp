#include "pch.h"
#include "LocalGlyphStorm.h"

LocalGlyphStorm::LocalGlyphStorm()
    : TextModule("LocalGlyphStorm", L"Local Glyph Storm",
                 L"Animated symbol field for local HUD rendering tests. "
                 L"Sends no chat messages or network packets.",
                 HUD, 620.f) {
    textSizeS = FloatValue(18.f);
    prefix = TextValue(L"");
    suffix = TextValue(L"");
    addSliderSetting("glyphCount", L"Glyph count", L"Symbols drawn on your local HUD.",
                     glyphCount, FloatValue(8.f), FloatValue(48.f), FloatValue(4.f));
}

std::wstringstream LocalGlyphStorm::text(bool, bool) {
    static const std::wstring symbols = L"█▓▒░#@%&$";
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    const auto ticks = std::chrono::duration_cast<std::chrono::milliseconds>(now).count() / 120;

    const int count = std::clamp(static_cast<int>(std::get<FloatValue>(glyphCount).value), 8, 48);
    std::wstringstream stream;
    for (int i = 0; i < count; ++i) {
        const auto speed = static_cast<std::uint64_t>((i % 5) + 1);
        const auto phase = static_cast<std::uint64_t>(i) * 7 + static_cast<std::uint64_t>(ticks) * speed;
        const std::size_t index = phase % symbols.size();
        stream << symbols[index];
        if (i == count / 2 - 1) {
            stream << L'\n';
        } else if (i + 1 < count) {
            stream << L' ';
        }
    }
    return stream;
}
