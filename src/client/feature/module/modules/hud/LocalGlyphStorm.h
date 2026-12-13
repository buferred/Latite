#pragma once
#include "../../TextModule.h"

class LocalGlyphStorm : public TextModule {
public:
    LocalGlyphStorm();

protected:
    std::wstringstream text(bool isDefault, bool inEditor) override;

private:
    ValueType glyphCount = FloatValue(24.f);
};
