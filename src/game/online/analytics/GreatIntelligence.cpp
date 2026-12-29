// ============================================================================
// Phase 2 Clean C++20 Reimplementation: GreatIntelligence (24/24 symbols, 22 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineCore.h"
#include "hcr2/UtilsAndDefs.h"

#include <cstring>
#include <locale>
#include <sstream>
#include <string_view>

namespace hcr2 {

namespace {

constexpr const char* kCsvFileName = "hcrwc_analytics.csv";
constexpr const char* kAppVersion  = "0.43.0 (22/42)";
constexpr const char* kFixedCsvHeaders =
    "player_id,time,wc_rank,total_time,total_play_time,session_time,"
    "coins,session_coins,total_coins,gems,session_gems,total_gems,event_name";
constexpr size_t kFixedHeaderPrefixLen = 147u;

} // namespace

// ----------------------------------------------------------------------------
// GreatIntelligence::LogEvent
// ----------------------------------------------------------------------------

GreatIntelligence::LogEvent::LogEvent(GreatIntelligence* owner_, const char* name)
    : m_eventName(name != nullptr ? name : "")
    , m_owner(owner_)
    , m_flushed(false) {}

GreatIntelligence::LogEvent::~LogEvent() {
    flush();
}

GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set(std::string key, const char* value) {
    std::string quoted;
    const char* raw = (value != nullptr) ? value : "";
    quoted.reserve(std::strlen(raw) + 2u);
    quoted.push_back('"');
    quoted.append(raw);
    quoted.push_back('"');
    m_params[std::move(key)] = std::move(quoted);
    return *this;
}

GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set(std::string key, const std::string& value) {
    std::string quoted;
    quoted.reserve(value.size() + 2u);
    quoted.push_back('"');
    quoted.append(value);
    quoted.push_back('"');
    m_params[std::move(key)] = std::move(quoted);
    return *this;
}

template <>
GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set<float>(std::string key, float value) {
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << value;
    m_params[std::move(key)] = oss.str();
    return *this;
}

template <>
GreatIntelligence::LogEvent& GreatIntelligence::LogEvent::set<int>(std::string key, int value) {
    m_params[std::move(key)] = std::to_string(value);
    return *this;
}

void GreatIntelligence::LogEvent::flush() {
    if (m_flushed) {
        return;
    }
    m_flushed = true;
    if (m_owner != nullptr) {
        m_owner->write(m_eventName, m_params);
    }
}

// ----------------------------------------------------------------------------
// GreatIntelligence
// ----------------------------------------------------------------------------

GreatIntelligence& GreatIntelligence::getInstance() {
    static GreatIntelligence instance;
    return instance;
}

GreatIntelligence::GreatIntelligence()
    : m_minPriority(0)
    , m_dataFile(nullptr)
    , m_lastForegroundTime(static_cast<uint32_t>(Utils::getLocalTimeStampNow()))
    , m_initialized(false) {}

GreatIntelligence::~GreatIntelligence() {
    if (m_dataFile != nullptr) {
        std::fclose(m_dataFile);
        m_dataFile = nullptr;
    }
}

std::shared_ptr<GreatIntelligence::LogEvent> GreatIntelligence::logEvent(const char* name) {
    return std::make_shared<LogEvent>(this, name);
}

void GreatIntelligence::didEnterForeground() {
    m_lastForegroundTime = static_cast<uint32_t>(Utils::getLocalTimeStampNow());
}

void GreatIntelligence::sendChangesToServer() {
    // Offline PC no-op (matches original binary).
}

void GreatIntelligence::logRevenue(double /*amount*/, const std::string& /*currency*/) {
    // Offline PC no-op.
}

std::string GreatIntelligence::getDataFileName() const {
    std::string path;
    if (auto* fu = cocos2d::FileUtils::getInstance()) {
        path = fu->getWritablePath();
    }
    path.append(kCsvFileName);
    return path;
}

void GreatIntelligence::writeHeaders() {
    const std::string fileName = getDataFileName();

    if (m_dataFile != nullptr) {
        std::fclose(m_dataFile);
        m_dataFile = nullptr;
    }

    std::string existing;
    if (std::FILE* rf = std::fopen(fileName.c_str(), "rb")) {
        std::fseek(rf, 0, SEEK_END);
        const long sz = std::ftell(rf);
        std::fseek(rf, 0, SEEK_SET);
        if (sz > 0) {
            existing.resize(static_cast<size_t>(sz));
            const size_t nread = std::fread(existing.data(), 1u, existing.size(), rf);
            existing.resize(nread);
        }
        std::fclose(rf);
    }

    m_dataFile = std::fopen(fileName.c_str(), "wb");
    if (m_dataFile == nullptr) {
        return;
    }

    std::fputs(kFixedCsvHeaders, m_dataFile);
    for (const std::string& h : m_headers) {
        std::fprintf(m_dataFile, ",%s", h.c_str());
    }
    std::fputc('\n', m_dataFile);

    if (!existing.empty()) {
        const size_t nl = existing.find('\n');
        if (nl != std::string::npos && (nl + 1u) < existing.size()) {
            const size_t rem = existing.size() - (nl + 1u);
            std::fwrite(existing.data() + nl + 1u, 1u, rem, m_dataFile);
        }
    }

    std::fflush(m_dataFile);
}

int32_t GreatIntelligence::getEventPriority(const std::string& eventName) const {
    auto it = m_eventPriorities.find(eventName);
    return (it != m_eventPriorities.end()) ? it->second : 0;
}

void GreatIntelligence::sendFileContents(const std::string& fileName) {
    // Offline PC mode: never block or POST to the defunct remote analytics server.
    if (m_pendingFiles.count(fileName) != 0u) {
        return;
    }
    m_pendingFiles.insert(fileName);
}

std::map<std::string, std::string> GreatIntelligence::getGlobalParameters() {
    std::map<std::string, std::string> out;
    PlayerInfo& pi = PlayerInfo::getInstance();
    std::shared_ptr<::GameStatus> gs = pi.getGameStatus();
    if (!gs) {
        return out;
    }

    const uint32_t nowLocal = static_cast<uint32_t>(Utils::getLocalTimeStampNow());
    const uint32_t delta    = (nowLocal >= m_lastForegroundTime) ? (nowLocal - m_lastForegroundTime) : 0u;
    const int32_t  newTotal = gs->totaltime() + static_cast<int32_t>(delta);
    gs->set_totaltime(newTotal);
    m_lastForegroundTime = nowLocal;

    const int32_t nowTs       = static_cast<int32_t>(Utils::getTimeStampNow());
    const int32_t totalPlayI  = static_cast<int32_t>(gs->totalplaytime());
    const int32_t coins       = pi.getCoins();
    const int32_t totalCoins  = gs->totalcoinsearned();
    const int32_t gems        = pi.getDiamonds();
    const int32_t totalGems   = gs->totalgemsearned();

    std::ostringstream wcOss;
    wcOss.imbue(std::locale::classic());
    wcOss << pi.getWcRank();

    out["time"]            = std::to_string(nowTs);
    out["wc_rank"]         = wcOss.str();
    out["total_time"]      = std::to_string(newTotal);
    out["total_play_time"] = std::to_string(totalPlayI);
    out["session_time"]    = "0";
    out["coins"]           = std::to_string(coins);
    out["session_coins"]   = "0";
    out["total_coins"]     = std::to_string(totalCoins);
    out["gems"]            = std::to_string(gems);
    out["session_gems"]    = "0";
    out["total_gems"]      = std::to_string(totalGems);

    return out;
}

void GreatIntelligence::write(const std::string& eventName,
                              const std::map<std::string, std::string>& params) {
    if (getEventPriority(eventName) < m_minPriority) {
        return;
    }

    std::map<std::string, std::string> allParams = getGlobalParameters();
    if (eventName == "game_started") {
        return;
    }

    for (const auto& kv : params) {
        allParams[kv.first] = kv.second;
    }

    for (auto& kv : allParams) {
        std::string& v = kv.second;
        if (v.size() >= 2u && v.front() == '"' && v.back() == '"') {
            v = v.substr(1u, v.size() - 2u);
        }
    }
}

void GreatIntelligence::logVideoAdOffered(VideoGroup group) {
    auto ev = logEvent("video_ad_offered");
    if (ev) {
        ev->set("placement", enumToString(group));
    }
}

void GreatIntelligence::initPriorities() {
    m_initialized = true;
}

void GreatIntelligence::start() {
    if (!m_initialized) {
        initPriorities();
    }

    if (auto gs = PlayerInfo::getInstance().getGameStatus()) {
        BusinessIntelligence::setPlayerId(gs->playerid());
    }

    auto ev = logEvent("game_started");
    if (ev) {
        ev->set("type", kAppVersion);
    }
}

void GreatIntelligence::initializeFile() {
    const std::string fileName = getDataFileName();
    bool exists = false;
    if (auto* fu = cocos2d::FileUtils::getInstance()) {
        exists = fu->isFileExist(fileName);
    }

    if (exists) {
        if (std::FILE* rf = std::fopen(fileName.c_str(), "rb")) {
            char lineBuf[256] = {};
            if (std::fgets(lineBuf, sizeof(lineBuf), rf) != nullptr) {
                size_t len = std::strlen(lineBuf);
                while (len > 0u && (lineBuf[len - 1u] == '\n' || lineBuf[len - 1u] == '\r')) {
                    lineBuf[--len] = '\0';
                }
                if (len > kFixedHeaderPrefixLen) {
                    std::string_view extra(lineBuf + kFixedHeaderPrefixLen, len - kFixedHeaderPrefixLen);
                    size_t pos = 0u;
                    while (pos <= extra.size()) {
                        const size_t comma = extra.find(',', pos);
                        const std::string_view token = (comma == std::string_view::npos)
                            ? extra.substr(pos)
                            : extra.substr(pos, comma - pos);

                        bool found = false;
                        for (const std::string& h : m_headers) {
                            if (h == token) {
                                found = true;
                                break;
                            }
                        }
                        if (!found && !token.empty()) {
                            m_headers.emplace_back(token);
                        }
                        if (comma == std::string_view::npos) {
                            break;
                        }
                        pos = comma + 1u;
                    }
                }
            }
            std::fclose(rf);
        }
    }

    if (m_dataFile != nullptr) {
        std::fclose(m_dataFile);
        m_dataFile = nullptr;
    }
    m_dataFile = std::fopen(fileName.c_str(), "ab+");
    if (!exists) {
        writeHeaders();
    }
}

} // namespace hcr2
