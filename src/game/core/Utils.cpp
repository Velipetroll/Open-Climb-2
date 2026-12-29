// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Utils (47/47 symbols, 47 unique VAs)
// Reconstructed from 
// Verified 1:1 via A/B equivalence testing against recompiled ARMv7 functions.
// ============================================================================


#include "hcr2/DataManager.h"
#include "hcr2/Level.h"
#include "hcr2/LocalizationManager.h"
#include "hcr2/Physics.h"
#include "hcr2/PhysicsNodes.h"
#include "hcr2/Terrain.h"
#include "hcr2/UtilsAndDefs.h"
#include "hcr2/WorldProps.h"
#include "hcr2_messages.pb.h"

#include <2d/CCLabel.h>
#include <2d/CCNode.h>
#include <2d/CCSprite.h>
#include "hcr2/DriverTricks.h"
#include <2d/CCSpriteFrameCache.h>
#include <base/CCData.h>
#include <base/ccMacros.h>
#include <cocostudio/ActionTimeline/CSLoader.h>
#include <platform/CCFileUtils.h>
#include <renderer/CCGLProgram.h>
#include <renderer/CCGLProgramCache.h>
#include <ui/UIImageView.h>
#include <ui/UIText.h>
#include <ui/UITextBMFont.h>
#include <ui/UIWidget.h>
#include <zlib.h>

#include <bit>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <string>
#include <string_view>

namespace hcr2 {

namespace {

long s_serverTimeOffset = 0;

inline int32_t f32ToS32Trunc(float v) noexcept {
    return static_cast<int32_t>(v);
}

std::string formatTimeHost(float sec, bool showMs, bool forceHours) {
    const int32_t hours = f32ToS32Trunc(std::floorf(sec / 3600.0f));
    const int32_t mins  = f32ToS32Trunc(std::floorf((sec / 60.0f) - static_cast<float>(hours * 60)));
    const float   rem   = (sec - static_cast<float>(hours * 3600)) - static_cast<float>(mins * 60);
    const int32_t s     = f32ToS32Trunc(std::floorf(rem));

    char buf[32] = {};
    if (hours > 0 || forceHours) {
        std::snprintf(buf, 16u, "%02d:%02d:%02d", hours, mins, s);
    } else {
        const float ms = (rem - static_cast<float>(s)) * 1000.0f;
        if (mins > 0) {
            if (showMs) {
                std::snprintf(buf, 16u, "%d:%02d.%03.0f", mins, s, static_cast<double>(ms));
            } else {
                std::snprintf(buf, 16u, "%d:%02d", mins, s);
            }
        } else {
            if (showMs) {
                std::snprintf(buf, 16u, "%d.%03.0f", s, static_cast<double>(ms));
            } else {
                std::snprintf(buf, 16u, "%d", s);
            }
        }
    }
    return std::string(buf);
}

inline int32_t randomIntFromMt(std::mt19937& rng, int32_t minVal, int32_t maxVal) {
    if (minVal == maxVal) {
        return minVal;
    }
    const uint32_t raw   = rng();
    const uint32_t range = static_cast<uint32_t>(maxVal - minVal) + 1u;
    return static_cast<int32_t>(static_cast<uint32_t>(minVal) + (raw % range));
}

inline float randomFloatFromMt(std::mt19937& rng, float minVal, float maxVal) {
    if (minVal == maxVal) {
        return minVal;
    }
    const uint32_t raw   = rng();
    const float    scale = std::bit_cast<float>(0x2f800000u); // 2^-32
    const float    u     = static_cast<float>(raw) * scale;
    return minVal + (u * (maxVal - minVal));
}

} // namespace

// ----------------------------------------------------------------------------
// 1. Utils::to_string<T> specializations (6 functions)
// ----------------------------------------------------------------------------

template <>
std::string Utils::to_string<unsigned int>(const unsigned int& value) {
    return std::to_string(value);
}

template <>
std::string Utils::to_string<int>(const int& value) {
    return std::to_string(value);
}

template <>
std::string Utils::to_string<long>(const long& value) {
    return std::to_string(value);
}

template <>
std::string Utils::to_string<bool>(const bool& value) {
    return value ? "true" : "false";
}

template <>
std::string Utils::to_string<std::string>(const std::string& value) {
    return value;
}

template <>
std::string Utils::to_string<Guid>(const Guid& value) {
    char buf[40] = {};
    const auto& bytes = value.bytes();
    if (bytes.size() >= Guid::BYTE_LEN) {
        const unsigned char* b = bytes.data();
        std::snprintf(buf, sizeof(buf),
                      "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
                      b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                      b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
    }
    return std::string(buf);
}

// ----------------------------------------------------------------------------
// 2. Box2D & Math Helpers
// ----------------------------------------------------------------------------

void Utils::setSensor(b2Body* body, bool sensor) {
    if (!body) return;
    for (b2Fixture* f = body->GetFixtureList(); f != nullptr; f = f->GetNext()) {
        f->SetSensor(sensor);
    }
}

void Utils::setCollisionFilter(b2Body* body, uint16_t categoryBits, uint16_t maskBits) {
    if (!body) return;
    b2Filter filter;
    filter.categoryBits = categoryBits;
    filter.maskBits     = maskBits;
    filter.groupIndex   = 0;
    for (b2Fixture* f = body->GetFixtureList(); f != nullptr; f = f->GetNext()) {
        f->SetFilterData(filter);
    }
}

cocos2d::Vec2 Utils::toVec2(const b2Vec2& v) {
    return cocos2d::Vec2(v.x, v.y);
}

float Utils::getRampedWeight(float weight, float pos, const RampedRange& range) {
    const float start    = range.min;
    const float end      = range.max;
    const float ramp_in  = range.rampStart;
    const float ramp_out = range.rampEnd;

    // Lower bound check
    if (ramp_in >= 0.0f) {
        if (pos < ramp_in) {
            return 0.0f;
        }
    } else if (start >= 0.0f) {
        if (pos < start) {
            return 0.0f;
        }
    }

    // Upper bound check
    if (ramp_out >= 0.0f) {
        if (pos > ramp_out) {
            return 0.0f;
        }
    } else if (end >= 0.0f) {
        if (pos > end) {
            return 0.0f;
        }
    }

    // Ramp-in region
    if (ramp_in >= 0.0f && pos < start) {
        const float factor = (pos - ramp_in) / (start - ramp_in);
        return weight * factor;
    }

    // Ramp-out region
    if (ramp_out >= 0.0f && end >= 0.0f && pos > end) {
        const float factor = 1.0f - ((pos - end) / (ramp_out - end));
        return weight * factor;
    }

    return weight;
}

float Utils::smoothstep(float x, float edge0, float edge1) {
    float t = (x - edge0) / (edge1 - edge0);
    if (t > 1.0f) {
        t = 1.0f;
    } else if (t < 0.0f) {
        t = 0.0f;
    }
    return (t * t) * (3.0f - (t + t));
}

// ----------------------------------------------------------------------------
// 3. Static Printf String Helpers
// ----------------------------------------------------------------------------

const char* Utils::makeShortString(const char* fmt, ...) {
    static char s_shortBuf[128] = {};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(s_shortBuf, sizeof(s_shortBuf), fmt, args);
    va_end(args);
    return s_shortBuf;
}

const char* Utils::makeString(const char* fmt, ...) {
    static char s_longBuf[1024] = {};
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(s_longBuf, sizeof(s_longBuf), fmt, args);
    va_end(args);
    return s_longBuf;
}

// ----------------------------------------------------------------------------
// 4. Time & Server Offset Helpers
// ----------------------------------------------------------------------------

long Utils::getLocalTimeStampNow() {
    return static_cast<long>(std::time(nullptr));
}

long Utils::getTimeStampNow() {
    return getLocalTimeStampNow() + s_serverTimeOffset;
}

long Utils::getSecondsFrom(long timestamp) {
    return getTimeStampNow() - timestamp;
}

long Utils::getDayTimeStamp() {
    const int64_t now = static_cast<int64_t>(getLocalTimeStampNow()) +
                        static_cast<int64_t>(s_serverTimeOffset);
    const int64_t rem = now % 86400;
    return static_cast<long>(now - rem);
}

int32_t Utils::getDay() {
    const std::time_t t  = static_cast<std::time_t>(static_cast<uint32_t>(getTimeStampNow()));
    const std::tm*    gm = std::gmtime(&t);
    if (!gm) return 0;
    return (gm->tm_mday * 100000) + (gm->tm_mon * 1000) + gm->tm_year;
}

int32_t Utils::getDaySecondsLeft() {
    const std::time_t t  = static_cast<std::time_t>(static_cast<uint32_t>(getTimeStampNow()));
    const std::tm*    gm = std::gmtime(&t);
    if (!gm) return 0;
    return ((23 - gm->tm_hour) * 3600) + ((59 - gm->tm_min) * 60) + (60 - gm->tm_sec);
}

void Utils::setServerTimeOffset(long offset) {
    cocos2d::log("Server time offset: %ld", offset);
    s_serverTimeOffset = offset;
}

long Utils::getServerTimeOffset() {
    return s_serverTimeOffset;
}

// ----------------------------------------------------------------------------
// 5. Zlib / Miniz Compression & Decompression
// ----------------------------------------------------------------------------

int Utils::compressData(const unsigned char* src, int srcLen, unsigned char** dst, unsigned long& dstLen) {
    const uLong bound = ::compressBound(static_cast<uLong>(srcLen));
    dstLen            = static_cast<unsigned long>(bound);
    auto* buf         = static_cast<unsigned char*>(std::malloc(bound));
    *dst              = buf;

    uLongf outLen    = static_cast<uLongf>(bound);
    const int status = ::compress(buf, &outLen, src, static_cast<uLong>(srcLen));
    dstLen           = static_cast<unsigned long>(outLen);
    if (status != Z_OK) {
        std::free(buf);
        *dst = nullptr;
    }
    return status;
}

bool Utils::decompressData(const unsigned char* src, int srcLen, unsigned char** dst, unsigned long& dstLen) {
    constexpr size_t CHUNK_SIZE = 0x3e800u; // 256,000 bytes
    *dst   = nullptr;
    dstLen = 0u;

    z_stream strm{};
    if (::inflateInit(&strm) != Z_OK) {
        return false;
    }

    strm.next_in   = const_cast<Bytef*>(src);
    strm.avail_in  = static_cast<uInt>(srcLen);
    strm.total_out = 0u;

    while (true) {
        const size_t totalOut = static_cast<size_t>(strm.total_out);
        auto* newBuf          = static_cast<unsigned char*>(std::realloc(*dst, totalOut + CHUNK_SIZE));
        if (!newBuf) {
            std::free(*dst);
            *dst = nullptr;
            ::inflateEnd(&strm);
            return false;
        }
        *dst           = newBuf;
        strm.next_out  = newBuf + totalOut;
        strm.avail_out = static_cast<uInt>(CHUNK_SIZE);

        const int status = ::inflate(&strm, Z_NO_FLUSH);
        if (status == Z_STREAM_END) {
            dstLen = static_cast<unsigned long>(strm.total_out);
            ::inflateEnd(&strm);
            return true;
        }
        if (status != Z_OK) {
            ::inflateEnd(&strm);
            return false;
        }
    }
}

// ----------------------------------------------------------------------------
// 6. Utils::Random::operator() (4 overloads)
// ----------------------------------------------------------------------------

int32_t Utils::Random::operator()(int32_t min, int32_t max) {
    return randomIntFromMt(m_rng, min, max);
}

float Utils::Random::operator()(float min, float max) {
    return randomFloatFromMt(m_rng, min, max);
}

bool Utils::Random::operator()(float probability) {
    return (*this)(0.0f, 1.0f) <= probability;
}

double Utils::Random::operator()(double min, double max) {
    if (min == max) {
        return min;
    }
    const uint32_t raw = m_rng();
    const double   u   = static_cast<double>(raw) / 4294967295.0;
    return min + (u * (max - min));
}

// ----------------------------------------------------------------------------
// 7. String Formatting & Manipulation
// ----------------------------------------------------------------------------

std::string Utils::createPositionString(int pos) {
    if (pos < 0) {
        return "";
    }
    static constexpr const char* kKeys[6] = {"1st", "2nd", "3rd", "4th", "5th", "6th"};
    if (pos >= 1 && pos <= 6) {
        const char* loc = LocalizationManager::getInstance().localize(kKeys[pos - 1]);
        return loc ? std::string(loc) : std::string(kKeys[pos - 1]);
    }
    return "Position: TODO";
}

std::string Utils::formatNumber(long n) {
    const int32_t n32 = static_cast<int32_t>(n);
    const bool    neg = (n32 < 0);
    int32_t       v   = neg ? -n32 : n32;

    char buf[32] = {};
    int  pos     = 31;
    buf[pos]     = '\0';
    int  digits  = 0;

    do {
        if (digits > 0 && (digits % 3) == 0) {
            buf[--pos] = ' ';
        }
        buf[--pos] = static_cast<char>('0' + (v % 10));
        v /= 10;
        ++digits;
    } while (v != 0 && pos > 0);

    if (neg && pos > 0) {
        buf[--pos] = '-';
    }
    return std::string(buf + pos);
}

std::string Utils::formatTime(float sec, bool showMs, bool forceHours) {
    return formatTimeHost(sec, showMs, forceHours);
}

std::string Utils::formatToMinSec(float sec) {
    const int32_t mins = f32ToS32Trunc(std::floorf(sec / 60.0f));
    const int32_t s    = f32ToS32Trunc(std::floorf(sec - static_cast<float>(mins * 60)));

    char buf[32] = {};
    if (mins > 0) {
        std::snprintf(buf, sizeof(buf), "%dmin %02ds", mins, s);
    } else {
        std::snprintf(buf, sizeof(buf), "%ds", s);
    }
    return std::string(buf);
}

std::string Utils::formatToHourMin(float sec) {
    const float totalMin = std::ceilf(sec / 60.0f);
    const float hours    = std::floorf(totalMin / 60.0f);
    const float mins     = totalMin - (hours * 60.0f);

    char buf[32] = {};
    if (hours > 0.0f) {
        std::snprintf(buf, sizeof(buf), "%.0fh %02.0f min", static_cast<double>(hours), static_cast<double>(mins));
    } else {
        std::snprintf(buf, sizeof(buf), "%.0f min", static_cast<double>(mins));
    }
    return std::string(buf);
}

std::string Utils::getMarketLink() {
    return "https://play.google.com/store/apps/details?id=com.fingersoft.hcr2";
}

std::string Utils::trimWhitespace(const std::string& str) {
    constexpr std::string_view kWs = " \t\r\n";
    const size_t first = str.find_first_not_of(kWs);
    if (first == std::string::npos) {
        return "";
    }
    const size_t last = str.find_last_not_of(kWs);
    return str.substr(first, last - first + 1u);
}

std::string Utils::formatDeltaTime(float dt) {
    std::string res;
    if (dt < 0.0f) {
        res = "-";
    } else if (dt > 0.0f) {
        res = "+";
    }
    res += formatTimeHost(std::fabs(dt), true, false);
    return res;
}

std::string Utils::getImageFileName(const char* name, const char* ext) {
    std::string res(name ? name : "");
    if (ext) {
        res += ext;
    }
    return res;
}

std::string Utils::getBaseName(const std::string& path) {
    const size_t slash = path.rfind('/');
    const size_t start = (slash == std::string::npos) ? 0u : (slash + 1u);
    const size_t dot   = path.rfind('.');
    const size_t end   = (dot == std::string::npos) ? (path.size() - 1u) : dot;
    const size_t len   = (end >= start) ? (end - start) : 0u;
    return (start <= path.size()) ? path.substr(start, len) : std::string{};
}

void Utils::stringReplaceAll(std::string& str, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return;
    }
    size_t pos = 0u;
    while ((pos = str.find(from, pos)) != std::string::npos) {
        str.replace(pos, from.size(), to);
        pos += to.size();
    }
}

void Utils::parseStringTokens(std::string str, const std::string& delim, std::list<std::string>& out) {
    while (true) {
        const size_t pos = str.find(delim);
        if (pos == std::string::npos) {
            break;
        }
        out.push_back(str.substr(0u, pos));
        str.erase(0u, pos + delim.size());
    }
    out.push_back(str);
}

std::wstring Utils::toUtf16(const std::string& str) {
    std::wstring out;
    out.reserve(str.size());
    size_t i = 0u;
    while (i < str.size()) {
        const uint8_t c = static_cast<uint8_t>(str[i]);
        uint32_t cp = 0u;
        if (c < 0x80u) {
            cp = c;
            i += 1u;
        } else if ((c & 0xE0u) == 0xC0u && i + 1u < str.size()) {
            cp = ((c & 0x1Fu) << 6u) | (static_cast<uint8_t>(str[i + 1u]) & 0x3Fu);
            i += 2u;
        } else if ((c & 0xF0u) == 0xE0u && i + 2u < str.size()) {
            cp = ((c & 0x0Fu) << 12u) |
                 ((static_cast<uint8_t>(str[i + 1u]) & 0x3Fu) << 6u) |
                 (static_cast<uint8_t>(str[i + 2u]) & 0x3Fu);
            i += 3u;
        } else if ((c & 0xF8u) == 0xF0u && i + 3u < str.size()) {
            cp = ((c & 0x07u) << 18u) |
                 ((static_cast<uint8_t>(str[i + 1u]) & 0x3Fu) << 12u) |
                 ((static_cast<uint8_t>(str[i + 2u]) & 0x3Fu) << 6u) |
                 (static_cast<uint8_t>(str[i + 3u]) & 0x3Fu);
            i += 4u;
        } else {
            cp = 0xFFFDu;
            i += 1u;
        }

        if constexpr (sizeof(wchar_t) == 2u) {
            if (cp <= 0xFFFFu) {
                out.push_back(static_cast<wchar_t>(cp));
            } else {
                cp -= 0x10000u;
                out.push_back(static_cast<wchar_t>(0xD800u + (cp >> 10u)));
                out.push_back(static_cast<wchar_t>(0xDC00u + (cp & 0x3FFu)));
            }
        } else {
            out.push_back(static_cast<wchar_t>(cp));
        }
    }
    return out;
}

std::string Utils::toUtf8(const std::wstring& str) {
    std::string out;
    out.reserve(str.size());
    size_t i = 0u;
    while (i < str.size()) {
        uint32_t cp = static_cast<uint32_t>(str[i++]);
        if constexpr (sizeof(wchar_t) == 2u) {
            if (cp >= 0xD800u && cp <= 0xDBFFu && i < str.size()) {
                const uint32_t lo = static_cast<uint32_t>(str[i]);
                if (lo >= 0xDC00u && lo <= 0xDFFFu) {
                    cp = 0x10000u + (((cp - 0xD800u) << 10u) | (lo - 0xDC00u));
                    ++i;
                }
            }
        }
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6u)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }
    return out;
}

// ----------------------------------------------------------------------------
// 8. File, Asset, GameStatus & RUBE Helpers
// ----------------------------------------------------------------------------

void Utils::foreachFile(const std::string& path, std::function<void(const std::string&)> cb) {
    if (!cb) return;
    std::error_code ec;
    std::filesystem::path dirPath(path);
    if (!std::filesystem::exists(dirPath, ec)) {
        const std::string resolved = cocos2d::FileUtils::getInstance()->fullPathForFilename(path);
        if (!resolved.empty()) {
            dirPath = resolved;
        }
    }
    if (!std::filesystem::is_directory(dirPath, ec)) {
        return;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dirPath, ec)) {
        cb(entry.path().filename().generic_string());
    }
}

void Utils::checkFileExists(const std::string& file, const std::string& context) {
    if (file.empty()) {
        return;
    }
    auto* fu = cocos2d::FileUtils::getInstance();
    if (fu->isFileExist(file)) {
        return;
    }
    if (fu->isFileExist(file + ".png")) {
        return;
    }
    if (!context.empty()) {
        cocos2d::log("File not found: %s (%s)", file.c_str(), context.c_str());
    } else {
        cocos2d::log("File not found: %s", file.c_str());
    }
}

int32_t Utils::getUpgradeCount(std::shared_ptr<::GameStatus> gameStatus) {
    if (!gameStatus) {
        return 0;
    }
    int32_t total = 0;
    for (const auto& veh : gameStatus->vehiclestatus()) {
        for (const auto& upg : veh.upgrades()) {
            total += upg.level();
        }
    }
    return total;
}

std::string Utils::getFileContents(const std::string& filename) {
    auto* fu = cocos2d::FileUtils::getInstance();
    const std::string fullPath = fu->fullPathForFilename(filename);
    if (fullPath.empty()) {
        cocos2d::log("File not found: %s", filename.c_str());
        return {};
    }

    cocos2d::Data data = fu->getDataFromFile(fullPath);
    if (data.isNull()) {
        cocos2d::log("Couldn't read file %s from path %s", filename.c_str(), fullPath.c_str());
        return {};
    }

    const unsigned char* raw = data.getBytes();
    ssize_t len              = data.getSize();
    if (len >= 3 && raw[0] == 'F' && raw[1] == 'N' && raw[2] == 'X') {
        std::string out(reinterpret_cast<const char*>(raw + 3), static_cast<size_t>(len - 3));
        DataManager::xorBuffer(out.data(), out.size());
        return out;
    }
    return std::string(reinterpret_cast<const char*>(raw), static_cast<size_t>(len));
}

void Utils::saveFileContents(const std::string& filename, const std::string& content, bool encrypt) {
    std::FILE* fp = std::fopen(filename.c_str(), "wb");
    if (!fp) {
        return;
    }

    if (encrypt) {
        std::fwrite("FNX", 1u, 3u, fp);
        std::string copy = content;
        DataManager::xorBuffer(copy.data(), copy.size());
        if (!copy.empty()) {
            std::fwrite(copy.data(), 1u, copy.size(), fp);
        }
    } else if (!content.empty()) {
        std::fwrite(content.data(), 1u, content.size(), fp);
    }

    std::fclose(fp);
}

cocos2d::Node* Utils::createRubeSprites(const std::string& filename) {
    Json::Value* root = RubeManager::getInstance().getValue(filename);
    cocos2d::Node* node = cocos2d::Node::create();
    if (!node || !root || !root->isObject() || !root->isMember("image") || !(*root)["image"].isArray()) {
        return node;
    }

    auto* fu  = cocos2d::FileUtils::getInstance();
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();

    for (const Json::Value& img : (*root)["image"]) {
        if (!img.isObject()) continue;
        const std::string imgFile = img.isMember("file") && img["file"].isString()
                                        ? img["file"].asString()
                                        : std::string{};
        if (imgFile.empty()) continue;

        std::string resolved = imgFile;
        while (resolved.rfind("../", 0) == 0) {
            resolved.erase(0, 3);
        }
        const std::string altPath = (resolved.rfind("textures/", 0) == 0)
            ? resolved : ("textures/" + resolved);

        cocos2d::Sprite* sprite = nullptr;
        if (fu && fu->isFileExist(resolved)) {
            sprite = cocos2d::Sprite::create(resolved);
        }
        if (!sprite && sfc) {
            if (auto* frame = sfc->getSpriteFrameByName(resolved)) {
                sprite = cocos2d::Sprite::createWithSpriteFrame(frame);
            }
        }
        if (!sprite && altPath != resolved && fu && fu->isFileExist(altPath)) {
            sprite = cocos2d::Sprite::create(altPath);
        }
        if (!sprite && altPath != resolved && sfc) {
            if (auto* frame = sfc->getSpriteFrameByName(altPath)) {
                sprite = cocos2d::Sprite::createWithSpriteFrame(frame);
            }
        }
        if (!sprite && sfc && resolved.find("default/default_hat.png") != std::string::npos) {
            if (auto* frame = sfc->getSpriteFrameByName("textures/drivers/default/default/default_hat.png")) {
                sprite = cocos2d::Sprite::createWithSpriteFrame(frame);
            }
        }
        if (!sprite && img.isMember("name") && img["name"].isString()) {
            sprite = cocos2d::Sprite::create();
        }
        if (!sprite) continue;

        if (img.isMember("name") && img["name"].isString()) {
            sprite->setName(img["name"].asString());
        }
        // Apply owning body transform to match Utils::getImagePosition
        // and Utils::positionRubeSprite.
        float bx = 0.0f;
        float by = 0.0f;
        float bAngle = 0.0f;
        if (img.isMember("body") && img["body"].isInt() &&
            root->isMember("body") && (*root)["body"].isArray()) {
            const int bodyIdx = img["body"].asInt();
            if (bodyIdx >= 0 && static_cast<Json::ArrayIndex>(bodyIdx) < (*root)["body"].size()) {
                const Json::Value& body = (*root)["body"][static_cast<Json::ArrayIndex>(bodyIdx)];
                if (body.isObject()) {
                    if (body.isMember("position") && body["position"].isObject()) {
                        if (body["position"].isMember("x") && body["position"]["x"].isNumeric()) {
                            bx = body["position"]["x"].asFloat();
                        }
                        if (body["position"].isMember("y") && body["position"]["y"].isNumeric()) {
                            by = body["position"]["y"].asFloat();
                        }
                    }
                    if (body.isMember("angle") && body["angle"].isNumeric()) {
                        bAngle = body["angle"].asFloat();
                    }
                }
            }
        }
        float cx = 0.0f;
        float cy = 0.0f;
        if (img.isMember("center") && img["center"].isObject()) {
            cx = img["center"].isMember("x") ? img["center"]["x"].asFloat() : 0.0f;
            cy = img["center"].isMember("y") ? img["center"]["y"].asFloat() : 0.0f;
        }
        sprite->setPosition(cx + bx, cy + by);
        if (img.isMember("scale") && img["scale"].isNumeric()) {
            const float sc = img["scale"].asFloat();
            const float aspectScale = (img.isMember("aspectScale") && img["aspectScale"].isNumeric())
                                          ? img["aspectScale"].asFloat()
                                          : 1.0f;
            const cocos2d::Size sz = sprite->getContentSize();
            if (sz.height > 0.0f) {
                sprite->setScaleX(sc / sz.height);
                sprite->setScaleY((aspectScale * sc) / sz.height);
            }
        }
        if (img.isMember("flip") && img["flip"].isBool() && img["flip"].asBool()) {
            sprite->setFlippedX(true);
        }
        {
            constexpr float kRadToDeg = 57.29577951308232f;
            const float iAngle = (img.isMember("angle") && img["angle"].isNumeric())
                                     ? img["angle"].asFloat()
                                     : 0.0f;
            sprite->setRotation(-(iAngle + bAngle) * kRadToDeg);
        }
        if (img.isMember("opacity") && img["opacity"].isNumeric()) {
            const float op = img["opacity"].asFloat();
            sprite->setOpacity(static_cast<GLubyte>(op * 255.0f));
        }

        const int32_t zOrder = img.isMember("renderOrder") && img["renderOrder"].isNumeric()
                                   ? f32ToS32Trunc(img["renderOrder"].asFloat())
                                   : 0;
        node->addChild(sprite, zOrder);
    }

    detail::utilsCalcContentSize(node);
    return node;
}

// ----------------------------------------------------------------------------
// Cross-TU hcr2::detail::* hooks
// ----------------------------------------------------------------------------

namespace detail {

std::string utilsGetImageFileName(const char* name, const char* ext) {
    return Utils::getImageFileName(name, ext);
}

float utilsSmoothstep(float x, float edge0, float edge1) {
    return Utils::smoothstep(x, edge0, edge1);
}

cocos2d::Vec2 utilsToVec2(const b2Vec2& v) {
    return Utils::toVec2(v);
}

int32_t utilsRandomInt(int32_t minVal, int32_t maxVal) {
    static std::mt19937 s_rng{std::random_device{}()};
    return randomIntFromMt(s_rng, minVal, maxVal);
}

int32_t utilsRandomInt(std::mt19937& rng, int32_t minVal, int32_t maxVal) {
    return randomIntFromMt(rng, minVal, maxVal);
}

float utilsRandomFloat(std::mt19937& rng, float minVal, float maxVal) {
    return randomFloatFromMt(rng, minVal, maxVal);
}

float utilsGetRampedWeight(float weight, float dist, const RampedRange& range) {
    return Utils::getRampedWeight(weight, dist, range);
}

cocos2d::Node* utilsFindChildByName(cocos2d::Node* root, const std::string& name) {
    if (!root) {
        return nullptr;
    }
    if (root->getName() == name) {
        return root;
    }
    for (auto* child : root->getChildren()) {
        if (auto* found = utilsFindChildByName(child, name)) {
            return found;
        }
    }
    return nullptr;
}

cocos2d::Node* findChildByName(cocos2d::Node* root, const std::string& name) {
    return utilsFindChildByName(root, name);
}

cocos2d::Node* findChildNode(cocos2d::Node* root, const std::string& name) {
    return utilsFindChildByName(root, name);
}

cocos2d::Node* csLoaderCreateNode(const std::string& filename) {
    auto* fu = cocos2d::FileUtils::getInstance();
    const std::string fullPath = fu ? fu->fullPathForFilename(filename) : std::string{};
    if (!fu || fullPath.empty() || !fu->isFileExist(fullPath)) {
        cocos2d::log("csLoaderCreateNode: missing '%s'", filename.c_str());
        return nullptr;
    }
    return cocos2d::CSLoader::createNode(filename);
}

cocos2d::Sprite* createSpriteFromFrame(const std::string& name) {
    return cocos2d::Sprite::createWithSpriteFrameName(name);
}

cocos2d::Sprite* createSpriteFromFrameOrFile(const std::string& name) {
    if (auto* s = cocos2d::Sprite::createWithSpriteFrameName(name)) {
        return s;
    }
    return cocos2d::Sprite::create(name);
}

void utilsSetTextureOrFrame(cocos2d::Node* node, const std::string& texturePath) {
    if (!node || texturePath.empty()) {
        return;
    }
    auto* sfc = cocos2d::SpriteFrameCache::getInstance();
    auto* fu  = cocos2d::FileUtils::getInstance();
    const std::string altPath = (texturePath.rfind("textures/", 0) == 0)
        ? texturePath : ("textures/" + texturePath);
    cocos2d::SpriteFrame* frame = sfc ? sfc->getSpriteFrameByName(texturePath) : nullptr;
    std::string chosenPath = texturePath;
    if (!frame && sfc && altPath != texturePath) {
        frame = sfc->getSpriteFrameByName(altPath);
        if (frame) chosenPath = altPath;
    }
    if (!frame && fu && !fu->isFileExist(texturePath) && fu->isFileExist(altPath)) {
        chosenPath = altPath;
    }
    if (auto* spr = dynamic_cast<cocos2d::Sprite*>(node)) {
        if (frame) {
            spr->setSpriteFrame(frame);
        } else {
            spr->setTexture(chosenPath);
        }
    } else if (auto* img = dynamic_cast<cocos2d::ui::ImageView*>(node)) {
        img->loadTexture(chosenPath, frame ? cocos2d::ui::Widget::TextureResType::PLIST
                                           : cocos2d::ui::Widget::TextureResType::LOCAL);
    }
}

void setSpriteFrameName(cocos2d::Node* node, const std::string& frameName) {
    utilsSetTextureOrFrame(node, frameName);
}

b2Vec2 utilsToB2Vec2(const cocos2d::Vec2& v) {
    return b2Vec2(v.x, v.y);
}

const char* utilsMakeShortString(const char* fmt, ...) {
    static char s_shortBuf[128] = {};
    if (!fmt) {
        s_shortBuf[0] = '\0';
        return s_shortBuf;
    }
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(s_shortBuf, sizeof(s_shortBuf), fmt, args);
    va_end(args);
    return s_shortBuf;
}

void uiTextSetString(cocos2d::Node* textNode, const std::string& str) {
    if (!textNode) {
        return;
    }
    if (auto* t = dynamic_cast<cocos2d::ui::Text*>(textNode)) {
        t->setString(str);
    } else if (auto* bm = dynamic_cast<cocos2d::ui::TextBMFont*>(textNode)) {
        bm->setString(str);
    } else if (auto* lbl = dynamic_cast<cocos2d::Label*>(textNode)) {
        lbl->setString(str);
    }
}

void uiSetText(cocos2d::Node* root, const char* childName, const char* text) {
    if (auto* child = utilsFindChildByName(root, childName ? childName : "")) {
        uiTextSetString(child, text ? text : "");
    }
}

cocos2d::Node* uiSetSprite(cocos2d::Node* root, const char* childName, const char* spritePath) {
    auto* child = utilsFindChildByName(root, childName ? childName : "");
    if (child && spritePath) {
        utilsSetTextureOrFrame(child, spritePath);
    }
    return child;
}

void uiSetClickByName(cocos2d::Node* root,
                      const char* childName,
                      std::function<void(cocos2d::Ref*, cocos2d::ui::Widget::TouchEventType)> cb) {
    if (auto* child = utilsFindChildByName(root, childName ? childName : "")) {
        if (auto* widget = dynamic_cast<cocos2d::ui::Widget*>(child)) {
            widget->addTouchEventListener(std::move(cb));
        }
    }
}

void uiSetVisibleByName(cocos2d::Node* root, const char* childName, bool visible) {
    if (auto* child = utilsFindChildByName(root, childName ? childName : "")) {
        child->setVisible(visible);
    }
}

void setShaderProgram(cocos2d::Node* node, const std::string& shaderName) {
    if (!node) {
        return;
    }
    if (auto* prog = cocos2d::GLProgramCache::getInstance()->getGLProgram(shaderName)) {
        node->setGLProgram(prog);
    }
}

Utils::Random& getGlobalUtilsRandom() {
    static Utils::Random s_rng(std::random_device{}());
    return s_rng;
}

uint32_t randNextU32() {
    return getGlobalUtilsRandom().engine()();
}

float fuelRandRange(float minVal, float maxVal) {
    return getGlobalUtilsRandom()(minVal, maxVal);
}

} // namespace detail

} // namespace hcr2
