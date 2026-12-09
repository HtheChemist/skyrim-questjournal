#include "Translation.h"
#include "Utility.h"

#include <filesystem>
#include <fstream>
#include <iterator>

namespace {
    constexpr auto FILE_PREFIX = "Data/Interface/Translations/Quest Journal Overhaul_"sv;

    std::string GetLanguage() {
        if (const auto setting = RE::GetINISetting("sLanguage:General")) {
            if (const auto value = setting->GetString(); value && *value) {
                return value;
            }
        }
        return "ENGLISH";
    }

    // Translation files are UTF-16LE with a BOM, one "$KEY<TAB>Value" per line.
    std::wstring ReadUtf16File(const std::filesystem::path& a_path) {
        std::ifstream file(a_path, std::ios::binary);
        if (!file) {
            return {};
        }
        const std::string bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        std::size_t start = 0;
        if (bytes.size() >= 2 && static_cast<unsigned char>(bytes[0]) == 0xFF && static_cast<unsigned char>(bytes[1]) == 0xFE) {
            start = 2;
        }
        std::wstring text;
        text.reserve((bytes.size() - start) / 2);
        for (std::size_t i = start; i + 1 < bytes.size(); i += 2) {
            text.push_back(static_cast<wchar_t>(static_cast<unsigned char>(bytes[i]) |
                                                (static_cast<unsigned char>(bytes[i + 1]) << 8)));
        }
        return text;
    }
}

namespace Translation {
    void LoadTranslations() {
        const auto scaleform = RE::BSScaleformManager::GetSingleton();
        const auto loader = scaleform ? scaleform->loader : nullptr;
        const auto translator =
            loader ? loader->GetStateAddRef<RE::BSScaleformTranslator>(RE::GFxState::StateType::kTranslator) : nullptr;
        if (!translator) {
            logger::warn("Scaleform translator not available, translations not loaded.");
            return;
        }

        auto path = std::filesystem::path(std::string(FILE_PREFIX) + GetLanguage() + ".txt");
        if (!std::filesystem::exists(path)) {
            path = std::filesystem::path(std::string(FILE_PREFIX) + "ENGLISH.txt");
        }
        const auto text = ReadUtf16File(path);
        if (text.empty()) {
            logger::warn("Translation file {} not found or empty.", path.string());
            translator->Release();
            return;
        }

        std::size_t added = 0;
        std::size_t pos = 0;
        while (pos < text.size()) {
            auto end = text.find(L'\n', pos);
            if (end == std::wstring::npos) {
                end = text.size();
            }
            std::wstring line = text.substr(pos, end - pos);
            pos = end + 1;
            if (!line.empty() && line.back() == L'\r') {
                line.pop_back();
            }
            const auto tab = line.find(L'\t');
            if (line.empty() || line[0] != L'$' || tab == std::wstring::npos) {
                continue;
            }
            const auto key = line.substr(0, tab);
            const auto value = line.substr(tab + 1);
            // insert() keeps existing entries, so SKSE-loaded or user overrides win.
            if (translator->translator.translationMap.insert({RE::BSFixedStringW(key.c_str()), RE::BSFixedStringW(value.c_str())}).second) {
                ++added;
            }
        }
        translator->Release();
        logger::info("Loaded {} translation strings from {}", added, path.string());
    }
}
