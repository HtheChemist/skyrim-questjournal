#pragma once

namespace Translation {
    // Newer SKSE builds (e.g. 2.3.x for Skyrim 1.7) only import
    // Interface/Translations/<plugin>_<LANG>.txt for loaded .esp/.esm/.esl files.
    // This mod has no plugin file, so its strings ($QUESTS, ...) would show raw.
    // Load our own file into the game's Scaleform translator instead.
    void LoadTranslations();
}
