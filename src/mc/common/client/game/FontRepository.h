#pragma once
#include "mc/Util.h"

namespace SDK {
    class FontRepository {
    public:
        CLASS_FIELD(std::vector<std::shared_ptr<class Font>>, fontList, 0x40);

        bool isInitialized() {
            return hat::member_at<bool>(this, 0x38);
        }

        const std::unordered_map<std::string, uint64_t>& getFontToIdMap() {
            return hat::member_at<std::unordered_map<std::string, uint64_t>>(this, 0x58);
        }

        class Font* getMinecraftFont() {
            if (!isInitialized()) return nullptr;

            const auto& fontToId = getFontToIdMap();
            const auto it = fontToId.find("DefaultFont");
            if (it == fontToId.end() || it->second >= fontList.size()) return nullptr;

            return fontList[static_cast<size_t>(it->second)].get();
        }

        class Font* getSmoothFont() {
            if (!isInitialized()) return nullptr;

            // FontRepository::mSmoothFontLatinFontId (after default, rune and unicode ids).
            const auto id = hat::member_at<uint64_t>(this, 0xB0);
            if (id >= fontList.size()) return nullptr;

            return fontList[static_cast<size_t>(id)].get();
        }
    };
}
