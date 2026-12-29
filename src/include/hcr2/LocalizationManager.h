#pragma once
// ============================================================================
// Phase 2 PC Native Header: LocalizationManager
// 1:1 mechanical PC port from src/game/data/managers/LocalizationManager.cpp
// ============================================================================

#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif

#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace cocos2d {
class Node;
} // namespace cocos2d

namespace hcr2 {

enum class Language : uint32_t {
    English             = 0,
    French              = 1,
    Italian             = 2,
    German              = 3,
    Spanish             = 4,
    BrazilianPortuguese = 5,
    Russian             = 6,
    Polish              = 7,
    Turkish             = 8,
    Japanese            = 9,
    Korean              = 10,
    Chinese             = 11,
    ChineseTraditional  = 12,
    Dutch               = 13,
    Hindi               = 14,
    Malay               = 15,
    Thai                = 16,
    Hodor               = 17,
};

struct LanguageInfo {
    Language    language   = Language::English;
    const char* poFilePath = "";
    const char* langCode   = "";
    const char* flagFrame  = "";
    const char* name       = "";
};

class LocalizationManager {
public:
    using LanguageReadCallback  = std::function<Language()>;
    using LanguageWriteCallback = std::function<void(Language)>;

    static LocalizationManager& getInstance();

    LocalizationManager();
    ~LocalizationManager();

    LocalizationManager(const LocalizationManager&) = delete;
    LocalizationManager& operator=(const LocalizationManager&) = delete;

    void init();
    void init(Language initialLanguage);

    Language getLanguage() const noexcept;
    void setLanguage(Language lang);
    void setLanguage(uint32_t langIndex);
    bool setLanguageByCode(const std::string& langCode);

    const std::string& localize(const std::string& key) const;
    const char*        localize(const char* key) const;

    void addStringToDictionary(const std::string& key, const std::string& value);

    void localizeTextNodes(cocos2d::Node* node) const;
    cocos2d::Node* localizeStudioFile(const std::string& filename) const;

    static std::string getDeviceLanguage();
    static void        setDeviceLanguage(const std::string& langCode);
    static Language    getDefaultLanguage();
    static const std::vector<LanguageInfo>& getAvailableLanguages();

    // Optional PlayerInfo language decoupling hooks (defaults to "en" / Language::English
    // until PlayerInfo registers callbacks or calls setLanguage).
    static void setPlayerLanguageCallbacks(LanguageReadCallback onRead,
                                           LanguageWriteCallback onWrite);

    const std::map<std::string, std::string>& dictionary() const noexcept { return m_dictionary; }

private:
    void parsePoData(const uint8_t* raw, size_t fileSize);

    Language                           m_language = Language::English;
    std::map<std::string, std::string> m_dictionary;
};

} // namespace hcr2
