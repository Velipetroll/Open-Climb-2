// ============================================================================
// Phase 2 Clean C++20 Reimplementation: DataManager (31/31 symbols, 26 unique VAs)
// Reconstructed from 
// Verified 1:1 against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/DataManager.h"

#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif
#include <base/CCUserDefault.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>

namespace hcr2 {

namespace {

namespace fs = std::filesystem;

std::string& assetRootStorage() {
    static std::string s_root = []() -> std::string {
        if (const char* envRoot = std::getenv("HCR2_ASSET_ROOT")) {
            if (*envRoot != '\0' && fs::exists(fs::path(envRoot))) {
                return std::string(envRoot);
            }
        }
        const char* kCandidates[] = {
            "assets/Common",
            "../assets/Common",
            "../../assets/Common",
            "assets",
            "../assets",
        };
        for (const char* cand : kCandidates) {
            std::error_code ec;
            if (fs::exists(fs::path(cand), ec) && fs::is_directory(fs::path(cand), ec)) {
                return std::string(cand);
            }
        }
        return std::string("assets/Common");
    }();
    return s_root;
}

std::mutex& assetRootMutex() {
    static std::mutex s_mtx;
    return s_mtx;
}

std::string normalizeRelativeAssetPath(std::string_view rel) {
    while (!rel.empty() && (rel.front() == '/' || rel.front() == '\\')) {
        rel.remove_prefix(1u);
    }
    if (rel.rfind("assets/Common/", 0) == 0) {
        rel.remove_prefix(14u);
    } else if (rel.rfind("assets/", 0) == 0) {
        rel.remove_prefix(7u);
    } else if (rel.rfind("Common/", 0) == 0) {
        rel.remove_prefix(7u);
    }
    return std::string(rel);
}

bool readRawFileBytes(const fs::path& path, std::string& outBytes) {
    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        return false;
    }
    const std::streamoff sz = ifs.tellg();
    if (sz < 0) {
        return false;
    }
    ifs.seekg(0, std::ios::beg);
    outBytes.resize(static_cast<size_t>(sz));
    if (sz > 0) {
        ifs.read(outBytes.data(), sz);
        if (!ifs) {
            outBytes.clear();
            return false;
        }
    }
    return true;
}

} // namespace

DataManager& DataManager::getInstance() {
    static DataManager instance;
    return instance;
}

DataManager::DataManager() = default;

DataManager::~DataManager() {
    for (IVariable* var : m_variables) {
        delete var;
    }
    m_variables.clear();
}

int DataManager::get(const char* key, int defaultValue) {
    return cocos2d::UserDefault::getInstance()->getIntegerForKey(key, defaultValue);
}

bool DataManager::get(const char* key, bool defaultValue) {
    return cocos2d::UserDefault::getInstance()->getBoolForKey(key, defaultValue);
}

float DataManager::get(const char* key, float defaultValue) {
    return cocos2d::UserDefault::getInstance()->getFloatForKey(key, defaultValue);
}

std::string DataManager::get(const char* key, const std::string& defaultValue) {
    return cocos2d::UserDefault::getInstance()->getStringForKey(key, defaultValue);
}

std::string DataManager::get(const char* key, const char* defaultValue) {
    const std::string defStr(defaultValue ? defaultValue : "");
    return cocos2d::UserDefault::getInstance()->getStringForKey(key, defStr);
}

void DataManager::set(const char* key, int value) {
    cocos2d::UserDefault::getInstance()->setIntegerForKey(key, value);
}

void DataManager::set(const char* key, bool value) {
    cocos2d::UserDefault::getInstance()->setBoolForKey(key, value);
}

void DataManager::set(const char* key, float value) {
    cocos2d::UserDefault::getInstance()->setFloatForKey(key, value);
}

void DataManager::set(const char* key, const std::string& value) {
    cocos2d::UserDefault::getInstance()->setStringForKey(key, value);
}

void DataManager::set(const char* key, const char* value) {
    const std::string valStr(value ? value : "");
    cocos2d::UserDefault::getInstance()->setStringForKey(key, valStr);
}

template <typename T>
void DataManager::add(const std::string& key, T& ref, T defaultValue) {
    auto* var = new Variable<T>(this, key, ref);
    const T loaded = get(key.c_str(), defaultValue);
    var->setSavedValue(loaded);
    *(var->valuePtr()) = loaded;
    m_variables.push_back(var);
}

template void DataManager::add<int>(const std::string&, int&, int);
template void DataManager::add<bool>(const std::string&, bool&, bool);
template void DataManager::add<float>(const std::string&, float&, float);

void DataManager::flush() {
    for (IVariable* var : m_variables) {
        if (var) {
            var->save(false);
        }
    }
    cocos2d::UserDefault::getInstance()->flush();
}

void DataManager::setAssetRoot(const std::string& root) {
    std::lock_guard<std::mutex> lock(assetRootMutex());
    assetRootStorage() = root;
}

const std::string& DataManager::getAssetRoot() {
    std::lock_guard<std::mutex> lock(assetRootMutex());
    return assetRootStorage();
}

std::string DataManager::resolveAssetPath(std::string_view relativePath) {
    if (relativePath.empty()) {
        return {};
    }

    std::error_code ec;
    const fs::path directPath(relativePath);
    if (fs::exists(directPath, ec) && fs::is_regular_file(directPath, ec)) {
        return directPath.string();
    }

    const std::string rel = normalizeRelativeAssetPath(relativePath);
    const std::string configuredRoot = getAssetRoot();

    std::vector<fs::path> roots;
    roots.reserve(6u);
    if (!configuredRoot.empty()) {
        roots.emplace_back(configuredRoot);
        roots.push_back(fs::path(configuredRoot) / "Common");
    }
    if (const char* envRoot = std::getenv("HCR2_ASSET_ROOT")) {
        if (*envRoot != '\0') {
            roots.emplace_back(envRoot);
            roots.push_back(fs::path(envRoot) / "Common");
        }
    }
    roots.emplace_back("assets/Common");
    roots.emplace_back("../assets/Common");
    roots.emplace_back("../../assets/Common");

    for (const fs::path& root : roots) {
        const fs::path candidate = root / rel;
        if (fs::exists(candidate, ec) && fs::is_regular_file(candidate, ec)) {
            return candidate.string();
        }
    }

    return (fs::path(configuredRoot) / rel).string();
}

void DataManager::xorBuffer(char* data, size_t len) noexcept {
    xorBuffer(reinterpret_cast<uint8_t*>(data), len);
}

const uint8_t* DataManager::getFnxXorKey(size_t& outLen) noexcept {
    static std::vector<uint8_t> s_key;
    static bool s_loaded = false;
    if (!s_loaded) {
        s_loaded = true;
        std::vector<fs::path> candidates;
        if (const char* envRoot = std::getenv("HCR2_ASSET_ROOT"); envRoot && envRoot[0] != '\0') {
            candidates.push_back(fs::path(envRoot) / "fnx.key");
            candidates.push_back(fs::path(envRoot).parent_path() / "fnx.key");
        }
        candidates.push_back(fs::path("assets") / "fnx.key");
        candidates.push_back(fs::path("fnx.key"));
        for (const auto& p : candidates) {
            std::ifstream f(p, std::ios::binary);
            if (f) {
                s_key.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
                if (!s_key.empty()) break;
            }
        }
        if (s_key.empty()) {
            std::fprintf(stderr,
                "[DataManager] Warning: fnx.key not found. Run tools/extract_fnx_key.py on your own copy.\n");
        }
    }
    outLen = s_key.size();
    return s_key.empty() ? nullptr : s_key.data();
}

void DataManager::xorBuffer(uint8_t* data, size_t len) noexcept {
    if (!data) {
        return;
    }
    size_t keyLen = 0;
    const uint8_t* key = getFnxXorKey(keyLen);
    if (!key || keyLen == 0) {
        return;
    }
    for (size_t i = 0; i < len; ++i) {
        data[i] ^= key[i % keyLen];
    }
}

std::string DataManager::decodeFnxBytes(std::string_view rawBytes) {
    if (rawBytes.size() >= 3u &&
        rawBytes[0] == 'F' &&
        rawBytes[1] == 'N' &&
        rawBytes[2] == 'X') {
        std::string payload(rawBytes.substr(3u));
        xorBuffer(payload.data(), payload.size());
        return payload;
    }
    return std::string(rawBytes);
}

std::string DataManager::encodeFnxBytes(std::string_view plainBytes) {
    std::string out;
    out.reserve(3u + plainBytes.size());
    out.append("FNX", 3u);
    out.append(plainBytes.data(), plainBytes.size());
    if (!plainBytes.empty()) {
        xorBuffer(out.data() + 3u, plainBytes.size());
    }
    return out;
}

bool DataManager::readFnxFile(const std::string& relativeOrFullPath, std::string& outDecoded) {
    const std::string resolved = resolveAssetPath(relativeOrFullPath);
    std::string raw;
    if (!readRawFileBytes(fs::path(resolved), raw)) {
        outDecoded.clear();
        return false;
    }
    outDecoded = decodeFnxBytes(raw);
    return true;
}

std::string DataManager::readFnxFile(const std::string& relativeOrFullPath) {
    std::string decoded;
    if (!readFnxFile(relativeOrFullPath, decoded)) {
        std::fprintf(stderr, "DataManager::readFnxFile: File not found or unreadable: '%s'\n",
                     relativeOrFullPath.c_str());
    }
    return decoded;
}

bool DataManager::parseJsonString(const std::string& jsonText, Json::Value& outRoot, std::string* outErrors) {
    Json::Reader reader;
    const bool ok = reader.parse(jsonText, outRoot, true);
    if (!ok && outErrors) {
        *outErrors = reader.getFormattedErrorMessages();
    }
    return ok;
}

std::unique_ptr<Json::Value> DataManager::parseJsonFile(const std::string& filename,
                                                        bool allowMissing,
                                                        bool /*reload*/) {
    std::string text;
    if (!readFnxFile(filename, text)) {
        if (!allowMissing) {
            std::fprintf(stderr, "DataManager::parseJsonFile: File not found: '%s'\n", filename.c_str());
        }
        return allowMissing ? nullptr : std::make_unique<Json::Value>();
    }

    auto root = std::make_unique<Json::Value>();
    std::string errors;
    if (!parseJsonString(text, *root, &errors)) {
        std::fprintf(stderr, "DataManager::parseJsonFile: Failed to parse '%s': %s\n",
                     filename.c_str(), errors.c_str());
        if (allowMissing) {
            return nullptr;
        }
    }
    return root;
}

const Json::Value& DataManager::getJson(const std::string& filename, bool reload) {
    if (!reload) {
        auto it = m_jsonCache.find(filename);
        if (it != m_jsonCache.end()) {
            return it->second;
        }
    }

    std::unique_ptr<Json::Value> parsed = parseJsonFile(filename, false, reload);
    Json::Value val = parsed ? std::move(*parsed) : Json::Value();
    auto [insIt, _] = m_jsonCache.insert_or_assign(filename, std::move(val));
    return insIt->second;
}

void DataManager::clearJsonCache() {
    m_jsonCache.clear();
}

std::string getJsonString(const std::string& filename, bool allowMissing) {
    std::string decoded;
    if (!DataManager::readFnxFile(filename, decoded) && !allowMissing) {
        std::fprintf(stderr, "getJsonString: File not found: '%s'\n", filename.c_str());
    }
    return decoded;
}

std::unique_ptr<Json::Value> parseJsonString(const std::string& jsonText, bool allowMissing) {
    auto root = std::make_unique<Json::Value>();
    std::string errors;
    if (!DataManager::parseJsonString(jsonText, *root, &errors)) {
        if (!allowMissing) {
            std::fprintf(stderr, "parseJsonString: %s\n", errors.c_str());
        } else {
            return nullptr;
        }
    }
    return root;
}

std::unique_ptr<Json::Value> parseJsonFile(const std::string& filename, bool allowMissing, bool reload) {
    return DataManager::parseJsonFile(filename, allowMissing, reload);
}

namespace detail {

std::unique_ptr<Json::Value> dataManagerLoadJson(const std::string& path) {
    return DataManager::parseJsonFile(path, false, false);
}

Json::Value* parseJsonFile(const std::string& path) {
    return DataManager::parseJsonFile(path, false, false).release();
}

} // namespace detail

} // namespace hcr2
