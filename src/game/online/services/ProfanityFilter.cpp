// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ProfanityFilter (13 symbols / 11 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/CustomizationAndMeta.h"

#include <cwctype>

namespace hcr2 {

namespace detail {

void initSingletonProfanityFilter() {
    (void)ProfanityFilter::getInstance();
}

} // namespace detail

namespace {

constexpr bool isAsciiWSpace(wchar_t ch) noexcept {
    return ch == L' ' || ch == L'\t' || ch == L'\r' || ch == L'\n';
}

} // namespace

ProfanityFilter& ProfanityFilter::getInstance() {
    static ProfanityFilter instance;
    return instance;
}

ProfanityFilter::ProfanityFilter()
    : substringMode(SubstringMode::StartEnd) {
    languages.insert("en");
    languages.insert(LocalizationManager::getDeviceLanguage());

    std::unique_ptr<Json::Value> root = parseJsonFile("json/profanity.json", false, false);
    if (!root || !root->isObject()) {
        return;
    }

    if (root->isMember("substitutions") && (*root)["substitutions"].isObject()) {
        const Json::Value& subsVal = (*root)["substitutions"];
        for (const std::string& key : subsVal.getMemberNames()) {
            substitutions[Utils::toUtf16(key)] = Utils::toUtf16(subsVal[key].asString());
        }
    }

    if (root->isMember("substrings")) {
        substringMode = getSubstringMode((*root)["substrings"].asString());
    }

    if (root->isMember("regexes") && (*root)["regexes"].isArray()) {
        const Json::Value& arr = (*root)["regexes"];
        for (Json::ArrayIndex i = 0; i < arr.size(); ++i) {
            regexes.emplace_back(Utils::toUtf16(arr[i].asString()));
        }
    }

    if (root->isMember("blacklist")) {
        const Json::Value& blVal = (*root)["blacklist"];
        if (!blVal.isObject()) {
            detail::platformFatalError(Utils::makeString("JsonParser::parseJson: value is not a map."));
        } else {
            blacklist.clear();
            for (const std::string& lang : blVal.getMemberNames()) {
                const Json::Value& wordsVal = blVal[lang];
                auto& wordSet = blacklist[lang];
                if (wordsVal.isArray()) {
                    for (Json::ArrayIndex i = 0; i < wordsVal.size(); ++i) {
                        wordSet.insert(Utils::toUtf16(wordsVal[i].asString()));
                    }
                }
            }
        }
    }

    if (root->isMember("whitelist")) {
        const Json::Value& wlVal = (*root)["whitelist"];
        if (!wlVal.isObject()) {
            detail::platformFatalError(Utils::makeString("JsonParser::parseJson: value is not a map."));
        } else {
            whitelist.clear();
            for (const std::string& lang : wlVal.getMemberNames()) {
                const Json::Value& langObj = wlVal[lang];
                auto& langMap = whitelist[lang];
                if (langObj.isObject()) {
                    for (const std::string& badWord : langObj.getMemberNames()) {
                        const Json::Value& allowedArr = langObj[badWord];
                        auto& vec = langMap[Utils::toUtf16(badWord)];
                        if (allowedArr.isArray()) {
                            for (Json::ArrayIndex i = 0; i < allowedArr.size(); ++i) {
                                vec.push_back(Utils::toUtf16(allowedArr[i].asString()));
                            }
                        }
                    }
                }
            }
        }
    }
}

ProfanityFilter::~ProfanityFilter() = default;

void ProfanityFilter::toLower(std::wstring& str) {
    for (wchar_t& wc : str) {
        wc = static_cast<wchar_t>(std::towlower(static_cast<wint_t>(wc)));
    }
}

std::wstring ProfanityFilter::trim(const std::wstring& str) {
    std::wstring filtered;
    filtered.reserve(str.size());
    for (wchar_t wc : str) {
        if (std::iswalnum(static_cast<wint_t>(wc)) != 0) {
            filtered.push_back(wc);
        }
    }
    return filtered;
}

std::string ProfanityFilter::getCensored() {
    const char* cstr = LocalizationManager::getInstance().localize("<censored>");
    return cstr ? std::string(cstr) : std::string();
}

std::wstring ProfanityFilter::applySubstitutions(const std::wstring& str) const {
    std::wstring result = str;
    for (const auto& kv : substitutions) {
        const std::wstring& from = kv.first;
        const std::wstring& to   = kv.second;
        if (from.empty()) {
            continue;
        }
        size_t pos = 0;
        while (pos <= result.size() && (result.size() - pos) >= from.size()) {
            const size_t found = result.find(from, pos);
            if (found == std::wstring::npos) {
                break;
            }
            result.replace(found, from.size(), to);
            pos = found;
        }
    }
    return result;
}

bool ProfanityFilter::isWhitelisted(const std::string& lang,
                                    const std::wstring& badWord,
                                    const std::wstring& word) {
    auto& langMap = whitelist[lang];
    auto it = langMap.find(badWord);
    if (it == langMap.end()) {
        return false;
    }
    for (const std::wstring& allowed : it->second) {
        if (word.find(allowed) != std::wstring::npos) {
            return true;
        }
    }
    return false;
}

bool ProfanityFilter::checkSubstrings(const std::string& lang, const std::wstring& word) {
    if (substringMode == SubstringMode::None) {
        return false;
    }

    auto& blSet = blacklist[lang];
    for (const std::wstring& badWord : blSet) {
        if (badWord.size() >= word.size()) {
            continue;
        }
        const size_t pos = word.find(badWord);
        if (pos == std::wstring::npos) {
            continue;
        }
        if (substringMode != SubstringMode::Full) {
            // Prefix-or-suffix only mode (StartEnd == 1).
            if (pos != 0u && pos != (word.size() - badWord.size())) {
                continue;
            }
        }
        if (!isWhitelisted(lang, badWord, word)) {
            return true;
        }
    }
    return false;
}

bool ProfanityFilter::checkWord(const std::wstring& word) {
    // 1. Check compiled regexes (std::regex_match)
    for (const std::wregex& re : regexes) {
        if (std::regex_match(word, re)) {
            return true;
        }
    }

    // 2. Trim non-alphanumeric characters
    const std::wstring trimmed = trim(word);
    if (trimmed.empty()) {
        return false;
    }

    // 3. Check exact blacklist & substring blacklist for each active language
    for (const std::string& lang : languages) {
        auto& blSet = blacklist[lang];
        if (blSet.count(trimmed) != 0u || checkSubstrings(lang, trimmed)) {
            return true;
        }
    }
    return false;
}

bool ProfanityFilter::checkVariations(std::wstring& word) {
    toLower(word);
    if (checkWord(word)) {
        return true;
    }
    if (substitutions.empty()) {
        return false;
    }
    const std::wstring subbed = applySubstitutions(word);
    return checkWord(subbed);
}

bool ProfanityFilter::isAllowed(const std::string& text) {
    // 1. Reject if text literally equals the localized "<censored>" string.
    if (text == getCensored()) {
        return false;
    }

    // 2. Convert UTF-8 input to std::wstring.
    std::wstring wtext = Utils::toUtf16(text);

    // 3. Check each whitespace-delimited word token.
    size_t pos = 0;
    while (true) {
        while (pos < wtext.size() && isAsciiWSpace(wtext[pos])) {
            ++pos;
        }
        if (pos >= wtext.size()) {
            break;
        }
        size_t end = pos;
        while (end < wtext.size() && !isAsciiWSpace(wtext[end])) {
            ++end;
        }

        std::wstring tok = wtext.substr(pos, end - pos);
        if (checkVariations(tok)) {
            return false;
        }
        pos = end;
    }

    // 4. Check the full string as a whole.
    return !checkVariations(wtext);
}

} // namespace hcr2
