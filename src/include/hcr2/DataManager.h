#pragma once
// ============================================================================
// Phase 2 PC Native Header: DataManager
// 1:1 mechanical PC port from src/game/data/managers/DataManager.cpp + FNX XOR codec
// & Json::Value asset loader.
// ============================================================================

#include <json/json.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace hcr2 {

class DataManager {
public:
    // Exact 263-byte XOR key from ProtobufUtils::xorBuffer(char*, int)
    // (.rodata in original binary).
    static const uint8_t* getFnxXorKey(size_t& outLen) noexcept;

    class IVariable {
    public:
        virtual ~IVariable() = default;
        virtual void save(bool force) = 0;
    };

    template <typename T>
    class Variable : public IVariable {
    public:
        Variable(DataManager* manager, const std::string& key, T& valueRef)
            : m_key(key), m_manager(manager), m_valuePtr(&valueRef), m_savedValue(valueRef) {}

        ~Variable() override = default;

        void save(bool force) override {
            const T curVal = *m_valuePtr;
            if (!force && curVal == m_savedValue) {
                return;
            }
            m_manager->set(m_key.c_str(), curVal);
            m_savedValue = *m_valuePtr;
        }

        const std::string& key() const noexcept { return m_key; }
        T* valuePtr() const noexcept { return m_valuePtr; }
        T savedValue() const noexcept { return m_savedValue; }
        void setSavedValue(T val) noexcept { m_savedValue = val; }

    private:
        std::string  m_key;
        DataManager* m_manager = nullptr;
        T*           m_valuePtr = nullptr;
        T            m_savedValue{};
    };

    static DataManager& getInstance();

    DataManager();
    ~DataManager();

    DataManager(const DataManager&) = delete;
    DataManager& operator=(const DataManager&) = delete;

    // ------------------------------------------------------------------------
    // 1:1 DataManager Settings & Bound Variables (from DataManager.cpp)
    // ------------------------------------------------------------------------
    int         get(const char* key, int defaultValue);
    bool        get(const char* key, bool defaultValue);
    float       get(const char* key, float defaultValue);
    std::string get(const char* key, const std::string& defaultValue);
    std::string get(const char* key, const char* defaultValue);

    void set(const char* key, int value);
    void set(const char* key, bool value);
    void set(const char* key, float value);
    void set(const char* key, const std::string& value);
    void set(const char* key, const char* value);

    template <typename T>
    void add(const std::string& key, T& ref, T defaultValue);

    void flush();

    // ------------------------------------------------------------------------
    // Asset Root & FNX / JSON File Loading
    // ------------------------------------------------------------------------
    static void setAssetRoot(const std::string& root);
    static const std::string& getAssetRoot();
    static std::string resolveAssetPath(std::string_view relativePath);

    static void xorBuffer(char* data, size_t len) noexcept;
    static void xorBuffer(uint8_t* data, size_t len) noexcept;
    static std::string decodeFnxBytes(std::string_view rawBytes);
    static std::string encodeFnxBytes(std::string_view plainBytes);

    static bool readFnxFile(const std::string& relativeOrFullPath, std::string& outDecoded);
    static std::string readFnxFile(const std::string& relativeOrFullPath);

    static bool parseJsonString(const std::string& jsonText, Json::Value& outRoot, std::string* outErrors = nullptr);
    static std::unique_ptr<Json::Value> parseJsonFile(const std::string& filename,
                                                      bool allowMissing = false,
                                                      bool reload = false);
    const Json::Value& getJson(const std::string& filename, bool reload = false);
    void clearJsonCache();

private:
    std::vector<IVariable*> m_variables;
    std::unordered_map<std::string, Json::Value> m_jsonCache;
};

extern template void DataManager::add<int>(const std::string&, int&, int);
extern template void DataManager::add<bool>(const std::string&, bool&, bool);
extern template void DataManager::add<float>(const std::string&, float&, float);

// Free-function convenience wrappers matching guest JsonParser entry points
std::string getJsonString(const std::string& filename, bool allowMissing = false);
std::unique_ptr<Json::Value> parseJsonString(const std::string& jsonText, bool allowMissing = false);
std::unique_ptr<Json::Value> parseJsonFile(const std::string& filename,
                                           bool allowMissing = false,
                                           bool reload = false);

} // namespace hcr2
