#pragma once
// ============================================================================
// Phase 2 PC Native Header: Guid, GuidGenerator, WeightedList & Utils (Ola C1a)
// 1:1 mechanical PC port from native game sources organized under src/game/
//
// Note:
// - VectorSequence is defined in hcr2/Primitives.h (included below).
// - All 22 enumToString(...) overloads are declared in hcr2/Enums.h (included
//   below) and defined in EnumParsers.cpp.
// - LiquidDefinition, WallDefinition, IslandDefinition, ObjectDefinition live
//   in hcr2/WorldLevelDefs.h (included below).
// ============================================================================

#include "hcr2/Enums.h"
#include "hcr2/Primitives.h"
#include "hcr2/WorldLevelDefs.h"

#include <Box2D/Box2D.h>
#include <math/Vec2.h>

#include <cstdint>
#include <functional>
#include <list>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

class GameStatus;

namespace cocos2d {
class Node;
} // namespace cocos2d

namespace hcr2 {

class Customization;

// ============================================================================
// 1. Guid (matches GuidLayout, 16-byte UUID stored in std::vector<uint8_t>)
// ============================================================================
class Guid {
public:
    static constexpr size_t BYTE_LEN = 16u;

    Guid();
    explicit Guid(const std::vector<unsigned char>& bytes);
    explicit Guid(const unsigned char* bytes);
    explicit Guid(const std::string& fromString);
    Guid(const Guid& other);
    Guid& operator=(const Guid& other);

    bool operator==(const Guid& other) const;
    bool operator!=(const Guid& other) const;

    const std::vector<unsigned char>& bytes() const noexcept { return m_bytes; }

private:
    std::vector<unsigned char> m_bytes;
};

// ============================================================================
// 2. GuidGenerator (RFC 4122 v4 UUID generator, PC replacement for Java UUID)
// ============================================================================
class GuidGenerator {
public:
    GuidGenerator();
    Guid newGuid();

private:
    std::mt19937_64 m_rng;
};

// ============================================================================
// 3. Utils (matches Wave 2B Utils, 47 symbols)
// ============================================================================
class Utils {
public:
    // Wraps std::mt19937 (matches guest Utils::Random layout, 0x9c4 bytes)
    class Random {
    public:
        Random() = default;
        explicit Random(uint32_t seed) : m_rng(seed) {}

        int32_t operator()(int32_t min, int32_t max);
        float   operator()(float min, float max);
        bool    operator()(float probability);
        double  operator()(double min, double max);

        std::mt19937& engine() noexcept { return m_rng; }

    private:
        std::mt19937 m_rng;
    };

    // 1. to_string<T> specializations
    template <typename T>
    static std::string to_string(const T& value);

    // 2. Box2D & Math Helpers
    static void          setSensor(b2Body* body, bool sensor);
    static void          setCollisionFilter(b2Body* body, uint16_t categoryBits, uint16_t maskBits);
    static cocos2d::Vec2 toVec2(const b2Vec2& v);
    static float         getRampedWeight(float weight, float pos, const RampedRange& range);
    static float         smoothstep(float x, float edge0, float edge1);

    // 3. Static Printf String Helpers
    static const char* makeShortString(const char* fmt, ...);
    static const char* makeString(const char* fmt, ...);

    // 4. Time & Server Offset Helpers
    static long    getSecondsFrom(long timestamp);
    static long    getDayTimeStamp();
    static long    getTimeStampNow();
    static int32_t getDay();
    static int32_t getDaySecondsLeft();
    static long    getLocalTimeStampNow();
    static void    setServerTimeOffset(long offset);
    static long    getServerTimeOffset();

    // 5. Compression / Decompression (zlib / miniz)
    static int  compressData(const unsigned char* src, int srcLen, unsigned char** dst, unsigned long& dstLen);
    static bool decompressData(const unsigned char* src, int srcLen, unsigned char** dst, unsigned long& dstLen);

    // 6. String Formatting & Manipulation
    static std::string  createPositionString(int pos);
    static std::string  formatNumber(long n);
    static std::string  formatTime(float sec, bool showMs = true, bool forceHours = false);
    static std::string  formatToMinSec(float sec);
    static std::string  formatToHourMin(float sec);
    static std::string  getMarketLink();
    static std::string  trimWhitespace(const std::string& str);
    static std::string  formatDeltaTime(float dt);
    static std::string  getImageFileName(const char* name, const char* ext);
    static std::string  getBaseName(const std::string& path);
    static void         stringReplaceAll(std::string& str, const std::string& from, const std::string& to);
    static void         parseStringTokens(std::string str, const std::string& delim, std::list<std::string>& out);
    static std::wstring toUtf16(const std::string& str);
    static std::string  toUtf8(const std::wstring& str);

    // 7. File, Asset, GameStatus & RUBE Helpers
    static void           foreachFile(const std::string& path, std::function<void(const std::string&)> cb);
    static void           checkFileExists(const std::string& file, const std::string& context = "");
    static int32_t        getUpgradeCount(std::shared_ptr<::GameStatus> gameStatus);
    static std::string    getFileContents(const std::string& filename);
    static void           saveFileContents(const std::string& filename, const std::string& content, bool encrypt = false);
    static cocos2d::Node* createRubeSprites(const std::string& filename);
};

template <> std::string Utils::to_string<unsigned int>(const unsigned int& value);
template <> std::string Utils::to_string<int>(const int& value);
template <> std::string Utils::to_string<long>(const long& value);
template <> std::string Utils::to_string<bool>(const bool& value);
template <> std::string Utils::to_string<std::string>(const std::string& value);
template <> std::string Utils::to_string<Guid>(const Guid& value);

// ============================================================================
// 4. WeightedList<T> (matches WeightedListLayout, 20 bytes)
// ============================================================================
template <typename T>
class WeightedList {
public:
    explicit WeightedList(Utils::Random* rng = nullptr) noexcept
        : m_rng(rng) {}

    void setRng(Utils::Random* rng) noexcept { m_rng = rng; }

    void add(float weight, T value) {
        m_items.emplace_back(weight, value);
        m_totalWeight += weight;
    }

    T randomPick() {
        const float roll = m_rng ? (*m_rng)(0.0f, m_totalWeight) : 0.0f;
        float accum = 0.0f;
        for (const auto& item : m_items) {
            accum += item.first;
            if (accum >= roll) {
                return item.second;
            }
        }
        return T{};
    }

    void remove(T target) {
        for (auto it = m_items.begin(); it != m_items.end(); ++it) {
            if (it->second == target) {
                m_totalWeight -= it->first;
                m_items.erase(it);
                return;
            }
        }
    }

    float  totalWeight() const noexcept { return m_totalWeight; }
    size_t size() const noexcept { return m_items.size(); }
    bool   empty() const noexcept { return m_items.empty(); }

private:
    Utils::Random*                   m_rng = nullptr;
    std::list<std::pair<float, T>>   m_items;
    float                            m_totalWeight = 0.0f;
};

extern template class WeightedList<Customization*>;

} // namespace hcr2
