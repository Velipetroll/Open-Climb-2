// =============================================================================
// RubeManager.cpp — Clean C++20 implementation (Wave 3A-Physics)
// Symbols covered (4 unique VAs / 6 symbols):
//     RubeManager::getInstance()
//     RubeManager::~RubeManager() [D1/D2]
//     RubeManager::getValue(std::string)
//     RubeManager::RubeManager() [C1/C2]
// =============================================================================


#include "hcr2/DataManager.h"
#include "hcr2/GameData.h"
#include "hcr2/Level.h"
#include "hcr2/Physics.h"
#include "hcr2/VehicleDefs.h"

#if defined(_WIN32) && !defined(_WINDOWS)
#define _WINDOWS
#endif
#include <base/CCConsole.h>
#include <json/json.h>

#include <memory>
#include <string>

namespace hcr2 {

namespace detail {
extern VehicleDefinition* createVehicleDefinitionFromJson(const Json::Value& json);
} // namespace detail

//  — RubeManager& RubeManager::getInstance()
RubeManager& RubeManager::getInstance() {
    static RubeManager instance;
    return instance;
}

//  — RubeManager::~RubeManager()
RubeManager::~RubeManager() {
    for (auto& kv : m_values) {
        if (kv.second != nullptr) {
            delete kv.second;
            kv.second = nullptr;
        }
    }
    m_values.clear();
}

//  — Json::Value* RubeManager::getValue(std::string key)
Json::Value* RubeManager::getValue(std::string key) {
    auto it = m_values.find(key);
    if (it != m_values.end() && it->second != nullptr) {
        return it->second;
    }
    if (!key.empty()) {
        std::string contents = DataManager::readFnxFile("json/vehicles/vehicle_" + key + "_model.json");
        if (!contents.empty()) {
            Json::Reader reader;
            auto* jval = new Json::Value();
            if (reader.parse(contents, *jval, true)) {
                m_values[key] = jval;
                return jval;
            }
            delete jval;
        }
    }
    return nullptr;
}

//  — RubeManager::RubeManager()
RubeManager::RubeManager() {
    GameData& gd = GameData::getInstance();
    Json::Reader reader;
    const char* prefix = "json/vehicles/";

    for (const std::string& veh_name : gd.vehicles) {
        std::string path = std::string(prefix) + veh_name;
        std::unique_ptr<Json::Value> veh_json = parseJsonFile(path, false, false);

        VehicleDefinition* vdef = detail::createVehicleDefinitionFromJson(
            veh_json ? *veh_json : Json::Value());

        if (vdef != nullptr && m_values.count(vdef->id) == 0u) {
            auto* jval = new Json::Value();
            std::string rube_path = std::string(prefix) + vdef->rubeFile;
            std::string contents = DataManager::readFnxFile(rube_path);

            if (reader.parse(contents, *jval, true)) {
                m_values[vdef->id] = jval;
            } else {
                const std::string err = reader.getFormattedErrorMessages();
                cocos2d::log("Failed to parse RUBE file: %s", err.c_str());
                delete jval;
            }
        }

        delete vdef;
    }
}

//  — RubeManager::addValue(const std::string&, Json::Value*)
void RubeManager::addValue(const std::string& key, Json::Value* val) {
    m_values[key] = val;
}

namespace detail {

//  — RubeManager::addValue(const std::string&, Json::Value*)
void rubeManagerAddValue(const std::string& path, Json::Value* root) {
    RubeManager::getInstance().addValue(path, root);
}

bool b2dJsonParseImage(const Json::Value& elem, B2dJsonImageInfo& outInfo) {
    if (!elem.isObject() || !elem.isMember("file")) {
        return false;
    }
    outInfo.file = elem["file"].asString();
    outInfo.center = b2Vec2(0.0f, 0.0f);
    if (elem.isMember("center") && elem["center"].isObject()) {
        const Json::Value& c = elem["center"];
        outInfo.center.x = c.isMember("x") ? c["x"].asFloat() : 0.0f;
        outInfo.center.y = c.isMember("y") ? c["y"].asFloat() : 0.0f;
    }
    outInfo.scale = elem.isMember("scale") ? elem["scale"].asFloat() : 1.0f;
    outInfo.flip = elem.isMember("flip") ? elem["flip"].asBool() : false;
    outInfo.opacity = elem.isMember("opacity") ? elem["opacity"].asFloat() : 1.0f;
    return true;
}

} // namespace detail

} // namespace hcr2
