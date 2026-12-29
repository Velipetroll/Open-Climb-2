#pragma once
// ============================================================================
// Phase 3 Ola E2: Native RUBE (b2dJson) Loader for PC Native
// Matches b2dJson::j2b2World / j2b2Body / j2b2Fixture / j2b2Joint / j2b2dJsonImage
// from original binary.
// ============================================================================

#include <Box2D/Box2D.h>
#include <json/json.h>

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

namespace hcr2 {

struct RubeCustomProperties {
    std::map<std::string, int32_t>     ints;
    std::map<std::string, float>       floats;
    std::map<std::string, std::string> strings;
    std::map<std::string, bool>        bools;
    std::map<std::string, b2Vec2>      vec2s;

    bool hasInt(const std::string& k) const { return ints.find(k) != ints.end(); }
    bool hasFloat(const std::string& k) const { return floats.find(k) != floats.end(); }
    bool hasString(const std::string& k) const { return strings.find(k) != strings.end(); }
    bool hasBool(const std::string& k) const { return bools.find(k) != bools.end(); }
    bool hasVector(const std::string& k) const { return vec2s.find(k) != vec2s.end(); }

    int32_t getInt(const std::string& k, int32_t def = 0) const {
        auto it = ints.find(k);
        return (it != ints.end()) ? it->second : def;
    }
    float getFloat(const std::string& k, float def = 0.0f) const {
        auto it = floats.find(k);
        return (it != floats.end()) ? it->second : def;
    }
    std::string getString(const std::string& k, const std::string& def = "") const {
        auto it = strings.find(k);
        return (it != strings.end()) ? it->second : def;
    }
    bool getBool(const std::string& k, bool def = false) const {
        auto it = bools.find(k);
        return (it != bools.end()) ? it->second : def;
    }
    b2Vec2 getVector(const std::string& k, const b2Vec2& def = b2Vec2_zero) const {
        auto it = vec2s.find(k);
        return (it != vec2s.end()) ? it->second : def;
    }
};

struct RubeImage {
    std::string          name;
    std::string          file;
    b2Body*              body        = nullptr;
    int32_t              bodyIndex   = -1;
    b2Vec2               center      = b2Vec2_zero;
    float                angle       = 0.0f;
    float                scale       = 1.0f;
    float                aspectScale = 1.0f;
    bool                 flip        = false;
    float                opacity     = 1.0f;
    int32_t              filter      = 1;
    float                renderOrder = 0.0f;
    uint8_t              colorTint[4] = {255, 255, 255, 255};
    b2Vec2               corners[4]  = {b2Vec2_zero, b2Vec2_zero, b2Vec2_zero, b2Vec2_zero};
    bool                 hasCorners  = false;
    RubeCustomProperties customProps;
};

class B2dJsonNative {
public:
    B2dJsonNative() = default;
    ~B2dJsonNative() = default;

    // Parse a RUBE Json::Value into an existing b2World* with optional position offset.
    bool readFromValue(const Json::Value& root, b2World* world, const b2Vec2& offset = b2Vec2_zero);

    // Static RUBE JSON value helpers (supports both numeric and IEEE-754 hex strings).
    static float  jsonToFloat(const Json::Value& val, float defaultVal = 0.0f);
    static b2Vec2 jsonToVec2(const Json::Value& val, const b2Vec2& defaultVal = b2Vec2_zero);
    static void   parseCustomProperties(const Json::Value& obj, RubeCustomProperties& out);

    // Query helpers
    b2Body*               getBodyByName(const std::string& name) const;
    std::vector<b2Body*>  getBodiesByName(const std::string& name) const;
    b2Joint*              getJointByName(const std::string& name) const;
    std::vector<b2Joint*> getJointsByName(const std::string& name) const;
    b2Fixture*            getFixtureByName(const std::string& name) const;
    std::vector<b2Fixture*> getFixturesByName(const std::string& name) const;

    const std::vector<b2Body*>&    getAllBodies() const { return m_bodies; }
    const std::vector<b2Joint*>&   getAllJoints() const { return m_joints; }
    const std::vector<b2Fixture*>& getAllFixtures() const { return m_fixtures; }
    const std::vector<RubeImage>&  getAllImages() const { return m_images; }

    std::string getBodyName(b2Body* body) const;
    std::string getJointName(b2Joint* joint) const;
    std::string getFixtureName(b2Fixture* fixture) const;

    // Custom property accessors (bodies, fixtures, joints, images)
    bool        hasCustomFloat(const void* item, const std::string& propName) const;
    bool        hasCustomInt(const void* item, const std::string& propName) const;
    bool        hasCustomBool(const void* item, const std::string& propName) const;
    bool        hasCustomString(const void* item, const std::string& propName) const;
    bool        hasCustomVector(const void* item, const std::string& propName) const;
    float       getCustomFloat(const void* item, const std::string& propName, float defaultVal = 0.0f) const;
    int32_t     getCustomInt(const void* item, const std::string& propName, int32_t defaultVal = 0) const;
    bool        getCustomBool(const void* item, const std::string& propName, bool defaultVal = false) const;
    std::string getCustomString(const void* item, const std::string& propName, const std::string& defaultVal = "") const;
    b2Vec2      getCustomVector(const void* item, const std::string& propName, const b2Vec2& defaultVal = b2Vec2_zero) const;

private:
    b2Body*    parseBody(const Json::Value& bodyVal, b2World* world, const b2Vec2& offset);
    b2Fixture* parseFixture(const Json::Value& fixVal, b2Body* body);
    b2Joint*   parseJoint(const Json::Value& jointVal, b2World* world);
    RubeImage  parseImage(const Json::Value& imgVal);

    std::vector<b2Body*>    m_bodies;
    std::vector<b2Joint*>   m_joints;
    std::vector<b2Fixture*> m_fixtures;
    std::vector<RubeImage>  m_images;

    std::unordered_map<b2Body*, std::string>    m_bodyNames;
    std::unordered_map<b2Joint*, std::string>   m_jointNames;
    std::unordered_map<b2Fixture*, std::string> m_fixtureNames;

    std::unordered_map<const void*, RubeCustomProperties> m_customProps;
};

} // namespace hcr2
