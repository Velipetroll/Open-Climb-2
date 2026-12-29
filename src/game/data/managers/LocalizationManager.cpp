// ============================================================================
// Phase 2 Clean C++20 Reimplementation: LocalizationManager (13 symbols / 11 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/LocalizationManager.h"
#include "hcr2/DataManager.h"

#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif
#include <2d/CCLabel.h>
#include <2d/CCNode.h>
#include <editor-support/cocostudio/CocosStudioExport.h>
#include <platform/CCApplication.h>
#include <platform/CCFileUtils.h>
#include <ui/UIButton.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UITextField.h>

#if __has_include("cocostudio/ActionTimeline/CSLoader.h")
#include "cocostudio/ActionTimeline/CSLoader.h"
#else
namespace cocos2d {
class CC_STUDIO_DLL CSLoader {
public:
    static cocos2d::Node* createNode(const std::string& filename);
};
} // namespace cocos2d
#endif

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace hcr2 {

namespace {

struct Utf8Step {
    uint32_t codepoint;
    uint32_t byteLen;
};

// Exact 1:1 UTF-8 sequence validation & step decoder from LocalizationManager::setLanguage.
Utf8Step decodeUtf8Step(const uint8_t* data, size_t pos, size_t limit) noexcept {
    const uint8_t b0 = data[pos];
    if ((b0 & 0x80u) == 0u) {
        return {static_cast<uint32_t>(b0), 1u};
    }

    uint32_t len = 1u;
    if (static_cast<uint8_t>(b0 + 0x3Eu) <= 0x1Du) {
        // 2-byte sequence: 0xC2..0xDF
        if (pos + 1u >= limit) {
            return {0xFFFDu, 1u};
        }
        const uint8_t b1 = data[pos + 1u];
        if ((b1 ^ 0x80u) > 0x3Fu) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(2u, limit - pos))};
        }
        len = 2u;
    } else if (static_cast<uint8_t>(b0 + 0x20u) <= 0x0Fu) {
        // 3-byte sequence: 0xE0..0xEF
        const uint8_t lo = (b0 == 0xE0u) ? 0xA0u : 0x80u;
        const uint8_t hi = (b0 == 0xEDu) ? 0x9Fu : 0xBFu;
        if (pos + 1u >= limit) {
            return {0xFFFDu, 1u};
        }
        const uint8_t b1 = data[pos + 1u];
        if (b1 < lo || b1 > hi) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(3u, limit - pos))};
        }
        if (pos + 2u >= limit) {
            return {0xFFFDu, static_cast<uint32_t>(limit - pos)};
        }
        const uint8_t b2 = data[pos + 2u];
        if ((b2 ^ 0x80u) > 0x3Fu) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(3u, limit - pos))};
        }
        len = 3u;
    } else if (static_cast<uint8_t>(b0 + 0x10u) <= 0x04u) {
        // 4-byte sequence: 0xF0..0xF4
        const uint8_t lo = (b0 == 0xF0u) ? 0x90u : 0x80u;
        const uint8_t hi = (b0 == 0xF4u) ? 0x8Fu : 0xBFu;
        if (pos + 1u >= limit) {
            return {0xFFFDu, 1u};
        }
        const uint8_t b1 = data[pos + 1u];
        if (b1 < lo || b1 > hi) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(4u, limit - pos))};
        }
        if (pos + 2u >= limit) {
            return {0xFFFDu, static_cast<uint32_t>(limit - pos)};
        }
        const uint8_t b2 = data[pos + 2u];
        if ((b2 ^ 0x80u) > 0x3Fu) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(4u, limit - pos))};
        }
        if (pos + 3u >= limit) {
            return {0xFFFDu, static_cast<uint32_t>(limit - pos)};
        }
        const uint8_t b3 = data[pos + 3u];
        if ((b3 ^ 0x80u) > 0x3Fu) {
            return {0xFFFDu, static_cast<uint32_t>(std::min<size_t>(4u, limit - pos))};
        }
        len = 4u;
    } else {
        return {0xFFFDu, 1u};
    }

    uint32_t cp = (0xFFu >> len) & b0;
    for (uint32_t i = 1u; i < len; ++i) {
        cp = (cp << 6u) | (data[pos + i] & 0x3Fu);
    }
    return {cp, len};
}

void replaceAllInplace(std::string& s, std::string_view from, std::string_view to) {
    if (from.empty()) {
        return;
    }
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
}

std::string& deviceLanguageStorage() {
    static std::string s_deviceLang;
    return s_deviceLang;
}

LocalizationManager::LanguageReadCallback& playerLangReadCallback() {
    static LocalizationManager::LanguageReadCallback s_onRead;
    return s_onRead;
}

LocalizationManager::LanguageWriteCallback& playerLangWriteCallback() {
    static LocalizationManager::LanguageWriteCallback s_onWrite;
    return s_onWrite;
}

bool loadPoBytes(const char* poRelPath, std::vector<uint8_t>& outBytes) {
    outBytes.clear();
    if (!poRelPath || *poRelPath == '\0') {
        return false;
    }

    // 1. Try DataManager asset path resolution first (works headlessly without GL/FileUtils init).
    const std::string resolved = DataManager::resolveAssetPath(poRelPath);
    if (!resolved.empty()) {
        std::ifstream ifs(resolved, std::ios::binary | std::ios::ate);
        if (ifs) {
            const std::streamoff sz = ifs.tellg();
            if (sz >= 0) {
                ifs.seekg(0, std::ios::beg);
                outBytes.resize(static_cast<size_t>(sz));
                if (sz > 0) {
                    ifs.read(reinterpret_cast<char*>(outBytes.data()), sz);
                }
                if (ifs) {
                    return true;
                }
                outBytes.clear();
            }
        }
    }

    // 2. Fall back to cocos2d::FileUtils::getInstance() if initialized.
    if (auto* fu = cocos2d::FileUtils::getInstance()) {
        const std::string fullPath = fu->fullPathForFilename(poRelPath);
        if (!fullPath.empty()) {
            const cocos2d::Data data = fu->getDataFromFile(fullPath);
            if (!data.isNull()) {
                outBytes.assign(data.getBytes(), data.getBytes() + data.getSize());
                return true;
            }
        }
    }
    return false;
}

} // namespace

const std::vector<LanguageInfo>& LocalizationManager::getAvailableLanguages() {
    // 18 languages matching assets/Common/translations/*.po and LanguageSelection::sLanguages
    static const std::vector<LanguageInfo> s_languages = {
        {Language::English,             "translations/english.po",              "en", "flag_gb.png", "English"},
        {Language::French,              "translations/french.po",               "fr", "flag_fr.png", "Fran\xC3\xA7" "ais"},
        {Language::Italian,             "translations/italian.po",              "it", "flag_it.png", "Italiano"},
        {Language::German,              "translations/german.po",               "de", "flag_de.png", "Deutsch"},
        {Language::Spanish,             "translations/spanish.po",              "es", "flag_es.png", "Espa\xC3\xB1ol"},
        {Language::BrazilianPortuguese, "translations/brazilian-portuguese.po", "pt", "flag_br.png", "Portugu\xC3\xAAs"},
        {Language::Russian,             "translations/russian.po",              "ru", "flag_ru.png", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9"},
        {Language::Polish,              "translations/polish.po",               "pl", "flag_pl.png", "Polski"},
        {Language::Turkish,             "translations/turkish.po",              "tr", "flag_tr.png", "T\xC3\xBCrk\xC3\xA7" "e"},
        {Language::Japanese,            "translations/japanese.po",             "ja", "flag_jp.png", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E"},
        {Language::Korean,              "translations/korean.po",               "ko", "flag_kr.png", "\xED\x95\x9C\xEA\xB5\xAD\xEC\x96\xB4"},
        {Language::Chinese,             "translations/chinese.po",              "zh", "flag_cn.png", "\xE7\xAE\x80\xE4\xBD\x93\xE4\xB8\xAD\xE6\x96\x87"},
        {Language::ChineseTraditional,  "translations/chinese-traditional.po",  "zt", "flag_tw.png", "\xE7\xB9\x81\xE9\xAB\x94\xE4\xB8\xAD\xE6\x96\x87"},
        {Language::Dutch,               "translations/dutch.po",                "nl", "flag_nl.png", "Nederlands"},
        {Language::Hindi,               "translations/hindi.po",                "hi", "flag_in.png", "\xE0\xA4\xB9\xE0\xA4\xBF\xE0\xA4\xA8\xE0\xA5\x8D\xE0\xA4\xA6\xE0\xA5\x80"},
        {Language::Malay,               "translations/malay.po",                "ms", "flag_my.png", "Bahasa Melayu"},
        {Language::Thai,                "translations/thai.po",                 "th", "flag_th.png", "\xE0\xB9\x84\xE0\xB8\x97\xE0\xB8\xA2"},
        {Language::Hodor,               "translations/hodor.po",                "ho", "flag_gb.png", "Hodor"},
    };
    return s_languages;
}

LocalizationManager& LocalizationManager::getInstance() {
    static LocalizationManager instance;
    return instance;
}

LocalizationManager::LocalizationManager() {
    init();
}

LocalizationManager::~LocalizationManager() = default;

void LocalizationManager::init() {
    Language initialLang = Language::English;
    if (auto& readCb = playerLangReadCallback()) {
        initialLang = readCb();
    }
    setLanguage(initialLang);
}

void LocalizationManager::init(Language initialLanguage) {
    setLanguage(initialLanguage);
}

Language LocalizationManager::getLanguage() const noexcept {
    return m_language;
}

void LocalizationManager::setLanguage(uint32_t langIndex) {
    const auto& langs = getAvailableLanguages();
    if (langIndex >= langs.size()) {
        langIndex = 0u;
    }
    setLanguage(static_cast<Language>(langIndex));
}

void LocalizationManager::setLanguage(Language lang) {
    const auto& langs = getAvailableLanguages();
    uint32_t langIdx = static_cast<uint32_t>(lang);
    if (langIdx >= langs.size()) {
        langIdx = 0u;
    }

    m_language = static_cast<Language>(langIdx);

    if (auto& writeCb = playerLangWriteCallback()) {
        writeCb(m_language);
    }

    m_dictionary.clear();

    std::vector<uint8_t> rawBytes;
    if (loadPoBytes(langs[langIdx].poFilePath, rawBytes) && !rawBytes.empty()) {
        parsePoData(rawBytes.data(), rawBytes.size());
    }
}

bool LocalizationManager::setLanguageByCode(const std::string& langCode) {
    const std::string code = (langCode.size() > 2u) ? langCode.substr(0u, 2u) : langCode;
    for (const auto& info : getAvailableLanguages()) {
        if (code == info.langCode) {
            setLanguage(info.language);
            return true;
        }
    }
    return false;
}

void LocalizationManager::parsePoData(const uint8_t* raw, size_t fileSize) {
    enum class PoState : uint32_t { MsgId = 0, MsgStr = 1, None = 2 };
    PoState state = PoState::None;
    std::string msgid;
    std::string msgstr;
    std::string line;

    size_t pos = 0u;
    while (pos < fileSize) {
        line.clear();
        while (pos < fileSize) {
            const Utf8Step step = decodeUtf8Step(raw, pos, fileSize);
            if (step.codepoint == '\n') {
                pos += step.byteLen;
                break;
            }
            for (uint32_t i = 0u; i < step.byteLen && (pos + i) < fileSize; ++i) {
                line.push_back(static_cast<char>(raw[pos + i]));
            }
            pos += step.byteLen;
        }

        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        replaceAllInplace(line, "\\n", "\n");

        if (state == PoState::None) {
            if (line.rfind("msgid", 0) == 0 && line.size() >= 8u) {
                msgid = line.substr(7u, line.size() - 8u);
                state = PoState::MsgId;
            } else {
                state = PoState::None;
            }
        } else if (state == PoState::MsgId) {
            if (line.rfind("msgstr", 0) == 0 && line.size() >= 9u) {
                msgstr = line.substr(8u, line.size() - 9u);
                state = PoState::MsgStr;
            } else if (line.size() > 2u) {
                msgid.append(line, 1u, line.size() - 2u);
            }
        } else {
            // PoState::MsgStr
            if (line.empty()) {
                addStringToDictionary(msgid, msgstr);
                state = PoState::None;
            } else if (line.size() > 2u) {
                msgstr.append(line, 1u, line.size() - 2u);
                state = PoState::MsgStr;
            }
        }
    }

    // Flush final entry at EOF if not already present in dictionary.
    if (state == PoState::MsgStr && !msgid.empty() && !msgstr.empty()) {
        if (m_dictionary.find(msgid) == m_dictionary.end()) {
            addStringToDictionary(msgid, msgstr);
        }
    }
}

const std::string& LocalizationManager::localize(const std::string& key) const {
    const auto it = m_dictionary.find(key);
    return (it != m_dictionary.end()) ? it->second : key;
}

const char* LocalizationManager::localize(const char* key) const {
    if (!key) {
        return "";
    }
    const auto it = m_dictionary.find(key);
    return (it != m_dictionary.end()) ? it->second.c_str() : key;
}

void LocalizationManager::addStringToDictionary(const std::string& key, const std::string& value) {
    if (value.empty() || key.empty()) {
        return;
    }
    m_dictionary[key] = value;
}

void LocalizationManager::localizeTextNodes(cocos2d::Node* node) const {
    if (!node) {
        return;
    }

    if (auto* uiText = dynamic_cast<cocos2d::ui::Text*>(node)) {
        const std::string& cur = uiText->getString();
        if (!cur.empty()) {
            uiText->setString(localize(cur));
        }
    } else if (auto* uiBtn = dynamic_cast<cocos2d::ui::Button*>(node)) {
        const std::string cur = uiBtn->getTitleText();
        if (!cur.empty()) {
            uiBtn->setTitleText(localize(cur));
        }
    } else if (auto* uiBmFont = dynamic_cast<cocos2d::ui::TextBMFont*>(node)) {
        const std::string& cur = uiBmFont->getString();
        if (!cur.empty()) {
            uiBmFont->setString(localize(cur));
        }
    } else if (auto* uiField = dynamic_cast<cocos2d::ui::TextField*>(node)) {
        const std::string& place = uiField->getPlaceHolder();
        if (!place.empty()) {
            uiField->setPlaceHolder(localize(place));
        }
    } else if (auto* label = dynamic_cast<cocos2d::Label*>(node)) {
        const std::string& cur = label->getString();
        if (!cur.empty()) {
            label->setString(localize(cur));
        }
    }

    for (cocos2d::Node* child : node->getChildren()) {
        localizeTextNodes(child);
    }
}

cocos2d::Node* LocalizationManager::localizeStudioFile(const std::string& filename) const {
    auto* fu = cocos2d::FileUtils::getInstance();
    const std::string fullPath = fu ? fu->fullPathForFilename(filename) : std::string{};
    if (!fu || fullPath.empty() || !fu->isFileExist(fullPath)) {
        cocos2d::log("LocalizationManager::localizeStudioFile: missing '%s'", filename.c_str());
        return nullptr;
    }
    cocos2d::Node* node = cocos2d::CSLoader::createNode(filename);
    if (node) {
        localizeTextNodes(node);
    }
    return node;
}

std::string LocalizationManager::getDeviceLanguage() {
    std::string& devLang = deviceLanguageStorage();
    if (devLang.empty()) {
        const char* code = nullptr;
        if (auto* app = cocos2d::Application::getInstance()) {
            code = app->getCurrentLanguageCode();
        }
        std::string detected(code && *code ? code : "en");
        if (detected.size() > 2u) {
            detected.resize(2u);
        }
        devLang = std::move(detected);
    }
    return devLang;
}

void LocalizationManager::setDeviceLanguage(const std::string& langCode) {
    deviceLanguageStorage() = (langCode.size() > 2u) ? langCode.substr(0u, 2u) : langCode;
}

Language LocalizationManager::getDefaultLanguage() {
    const std::string devLang = getDeviceLanguage();
    for (const auto& info : getAvailableLanguages()) {
        if (devLang == info.langCode) {
            return info.language;
        }
    }
    return Language::English;
}

void LocalizationManager::setPlayerLanguageCallbacks(LanguageReadCallback onRead,
                                                     LanguageWriteCallback onWrite) {
    playerLangReadCallback()  = std::move(onRead);
    playerLangWriteCallback() = std::move(onWrite);
}

} // namespace hcr2
