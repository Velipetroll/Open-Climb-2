#ifdef HCR2_PC_NATIVE
#include "B2dJsonNative.h"

#include <algorithm>
#include <bit>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace hcr2 {

namespace {

bool isHexFloatString(const std::string& s) {
    if (s.size() != 8u) {
        return false;
    }
    for (unsigned char c : s) {
        if (!std::isxdigit(c)) {
            return false;
        }
    }
    return true;
}

} // namespace

float B2dJsonNative::jsonToFloat(const Json::Value& val, float defaultVal) {
    if (val.isNull()) {
        return defaultVal;
    }
    if (val.isNumeric()) {
        return static_cast<float>(val.asDouble());
    }
    if (val.isString()) {
        const std::string s = val.asString();
        if (s.empty()) {
            return defaultVal;
        }
        if (isHexFloatString(s)) {
            char* end = nullptr;
            const unsigned long bits = std::strtoul(s.c_str(), &end, 16);
            if (end != s.c_str()) {
                return std::bit_cast<float>(static_cast<uint32_t>(bits));
            }
        }
        char* end = nullptr;
        const float parsed = std::strtof(s.c_str(), &end);
        if (end != s.c_str()) {
            return parsed;
        }
    }
    return defaultVal;
}

b2Vec2 B2dJsonNative::jsonToVec2(const Json::Value& val, const b2Vec2& defaultVal) {
    if (val.isObject()) {
        return b2Vec2(jsonToFloat(val["x"], defaultVal.x),
                      jsonToFloat(val["y"], defaultVal.y));
    }
    return defaultVal;
}

void B2dJsonNative::parseCustomProperties(const Json::Value& obj, RubeCustomProperties& out) {
    if (!obj.isObject() || !obj.isMember("customProperties")) {
        return;
    }
    const Json::Value& props = obj["customProperties"];
    if (!props.isArray()) {
        return;
    }
    for (Json::ArrayIndex i = 0; i < props.size(); ++i) {
        const Json::Value& p = props[i];
        if (!p.isObject() || !p.isMember("name")) {
            continue;
        }
        const std::string name = p["name"].asString();
        if (p.isMember("int")) {
            out.ints[name] = p["int"].asInt();
        } else if (p.isMember("float")) {
            out.floats[name] = jsonToFloat(p["float"], 0.0f);
        } else if (p.isMember("string")) {
            out.strings[name] = p["string"].asString();
        } else if (p.isMember("bool")) {
            out.bools[name] = p["bool"].asBool();
        } else if (p.isMember("vec2")) {
            out.vec2s[name] = jsonToVec2(p["vec2"]);
        }
    }
}

bool B2dJsonNative::readFromValue(const Json::Value& root, b2World* world, const b2Vec2& offset) {
    if (!root.isObject() || world == nullptr) {
        return false;
    }

    // 1. Bodies
    if (root.isMember("body") && root["body"].isArray()) {
        const Json::Value& bodies = root["body"];
        m_bodies.reserve(m_bodies.size() + bodies.size());
        for (Json::ArrayIndex i = 0; i < bodies.size(); ++i) {
            b2Body* body = parseBody(bodies[i], world, offset);
            m_bodies.push_back(body);
        }
    }

    // 2. Joints
    if (root.isMember("joint") && root["joint"].isArray()) {
        const Json::Value& joints = root["joint"];
        m_joints.reserve(m_joints.size() + joints.size());
        for (Json::ArrayIndex i = 0; i < joints.size(); ++i) {
            b2Joint* joint = parseJoint(joints[i], world);
            if (joint != nullptr) {
                m_joints.push_back(joint);
            }
        }
    }

    // 3. Images
    if (root.isMember("image") && root["image"].isArray()) {
        const Json::Value& images = root["image"];
        m_images.reserve(m_images.size() + images.size());
        for (Json::ArrayIndex i = 0; i < images.size(); ++i) {
            m_images.push_back(parseImage(images[i]));
        }
    }

    return !m_bodies.empty();
}

b2Body* B2dJsonNative::parseBody(const Json::Value& bodyVal, b2World* world, const b2Vec2& offset) {
    if (!bodyVal.isObject() || world == nullptr) {
        return nullptr;
    }

    b2BodyDef bd;
    const int typeInt = bodyVal.get("type", 0).asInt();
    if (typeInt == 1) {
        bd.type = b2_kinematicBody;
    } else if (typeInt == 2) {
        bd.type = b2_dynamicBody;
    } else {
        bd.type = b2_staticBody;
    }

    bd.position        = jsonToVec2(bodyVal["position"]) + offset;
    bd.angle           = jsonToFloat(bodyVal["angle"], 0.0f);
    bd.linearVelocity  = jsonToVec2(bodyVal["linearVelocity"]);
    bd.angularVelocity = jsonToFloat(bodyVal["angularVelocity"], 0.0f);
    bd.linearDamping   = jsonToFloat(bodyVal["linearDamping"], 0.0f);
    bd.angularDamping  = jsonToFloat(bodyVal["angularDamping"], 0.0f);
    bd.allowSleep      = bodyVal.get("allowSleep", true).asBool();
    bd.awake           = bodyVal.get("awake", true).asBool();
    bd.fixedRotation   = bodyVal.get("fixedRotation", false).asBool();
    bd.bullet          = bodyVal.get("bullet", false).asBool();
    bd.active          = bodyVal.get("active", true).asBool();
    bd.gravityScale    = jsonToFloat(bodyVal["gravityScale"], 1.0f);

    b2Body* body = world->CreateBody(&bd);
    if (body == nullptr) {
        return nullptr;
    }

    if (bodyVal.isMember("name") && bodyVal["name"].isString()) {
        m_bodyNames[body] = bodyVal["name"].asString();
    }

    RubeCustomProperties props;
    parseCustomProperties(bodyVal, props);
    if (!props.ints.empty() || !props.floats.empty() || !props.strings.empty() ||
        !props.bools.empty() || !props.vec2s.empty()) {
        m_customProps[body] = std::move(props);
    }

    // Fixtures
    if (bodyVal.isMember("fixture") && bodyVal["fixture"].isArray()) {
        const Json::Value& fixtures = bodyVal["fixture"];
        for (Json::ArrayIndex i = 0; i < fixtures.size(); ++i) {
            if (b2Fixture* f = parseFixture(fixtures[i], body)) {
                m_fixtures.push_back(f);
            }
        }
    }

    // Optional explicit massData
    if (bd.type == b2_dynamicBody && bodyVal.isMember("massData-mass")) {
        const float mass = jsonToFloat(bodyVal["massData-mass"], 0.0f);
        if (mass > 0.0f) {
            b2MassData md;
            md.mass   = mass;
            md.center = jsonToVec2(bodyVal["massData-center"]);
            md.I      = jsonToFloat(bodyVal["massData-I"], 0.0f);
            body->SetMassData(&md);
        }
    }

    return body;
}

b2Fixture* B2dJsonNative::parseFixture(const Json::Value& fixVal, b2Body* body) {
    if (!fixVal.isObject() || body == nullptr) {
        return nullptr;
    }

    b2FixtureDef fd;
    fd.density     = jsonToFloat(fixVal["density"], 0.0f);
    fd.friction    = jsonToFloat(fixVal["friction"], 0.2f);
    fd.restitution = jsonToFloat(fixVal["restitution"], 0.0f);
    fd.isSensor    = fixVal.get("sensor", false).asBool();

    fd.filter.categoryBits = static_cast<uint16>(fixVal.get("filter-categoryBits", 0x0001).asUInt());
    fd.filter.maskBits     = static_cast<uint16>(fixVal.get("filter-maskBits", 0xFFFF).asUInt());
    fd.filter.groupIndex   = static_cast<int16>(fixVal.get("filter-groupIndex", 0).asInt());

    b2Fixture* fixture = nullptr;

    if (fixVal.isMember("circle") && fixVal["circle"].isObject()) {
        const Json::Value& c = fixVal["circle"];
        b2CircleShape shape;
        shape.m_p      = jsonToVec2(c["center"]);
        shape.m_radius = jsonToFloat(c["radius"], 0.1f);
        fd.shape       = &shape;
        fixture        = body->CreateFixture(&fd);
    } else if (fixVal.isMember("polygon") && fixVal["polygon"].isObject()) {
        const Json::Value& p  = fixVal["polygon"];
        const Json::Value& vx = p["vertices"]["x"];
        const Json::Value& vy = p["vertices"]["y"];
        if (vx.isArray() && vy.isArray()) {
            const int count = std::min<int>(static_cast<int>(std::min(vx.size(), vy.size())), b2_maxPolygonVertices);
            if (count >= 3) {
                b2Vec2 verts[b2_maxPolygonVertices];
                for (int i = 0; i < count; ++i) {
                    verts[i].Set(jsonToFloat(vx[static_cast<Json::ArrayIndex>(i)]),
                                 jsonToFloat(vy[static_cast<Json::ArrayIndex>(i)]));
                }
                b2PolygonShape shape;
                shape.Set(verts, count);
                fd.shape = &shape;
                fixture  = body->CreateFixture(&fd);
            }
        }
    } else if (fixVal.isMember("chain") && fixVal["chain"].isObject()) {
        const Json::Value& ch = fixVal["chain"];
        const Json::Value& vx = ch["vertices"]["x"];
        const Json::Value& vy = ch["vertices"]["y"];
        if (vx.isArray() && vy.isArray()) {
            const size_t count = std::min(vx.size(), vy.size());
            if (count >= 2u) {
                std::vector<b2Vec2> verts(count);
                for (size_t i = 0; i < count; ++i) {
                    verts[i].Set(jsonToFloat(vx[static_cast<Json::ArrayIndex>(i)]),
                                 jsonToFloat(vy[static_cast<Json::ArrayIndex>(i)]));
                }
                b2ChainShape shape;
                shape.CreateChain(verts.data(), static_cast<int32>(count));
                if (ch.get("hasPrevVertex", false).asBool()) {
                    shape.SetPrevVertex(jsonToVec2(ch["prevVertex"]));
                }
                if (ch.get("hasNextVertex", false).asBool()) {
                    shape.SetNextVertex(jsonToVec2(ch["nextVertex"]));
                }
                fd.shape = &shape;
                fixture  = body->CreateFixture(&fd);
            }
        }
    } else if (fixVal.isMember("edge") && fixVal["edge"].isObject()) {
        const Json::Value& e = fixVal["edge"];
        b2EdgeShape shape;
        shape.Set(jsonToVec2(e["vertex1"]), jsonToVec2(e["vertex2"]));
        fd.shape = &shape;
        fixture  = body->CreateFixture(&fd);
    }

    if (fixture != nullptr) {
        if (fixVal.isMember("name") && fixVal["name"].isString()) {
            m_fixtureNames[fixture] = fixVal["name"].asString();
        }
        RubeCustomProperties props;
        parseCustomProperties(fixVal, props);
        if (!props.ints.empty() || !props.floats.empty() || !props.strings.empty() ||
            !props.bools.empty() || !props.vec2s.empty()) {
            m_customProps[fixture] = std::move(props);
        }
    }

    return fixture;
}

b2Joint* B2dJsonNative::parseJoint(const Json::Value& jointVal, b2World* world) {
    if (!jointVal.isObject() || world == nullptr) {
        return nullptr;
    }

    const int idxA = jointVal.get("bodyA", -1).asInt();
    const int idxB = jointVal.get("bodyB", -1).asInt();
    if (idxA < 0 || idxB < 0 ||
        static_cast<size_t>(idxA) >= m_bodies.size() ||
        static_cast<size_t>(idxB) >= m_bodies.size()) {
        return nullptr;
    }

    b2Body* bodyA = m_bodies[static_cast<size_t>(idxA)];
    b2Body* bodyB = m_bodies[static_cast<size_t>(idxB)];
    if (bodyA == nullptr || bodyB == nullptr) {
        return nullptr;
    }

    const std::string type = jointVal.get("type", "").asString();
    const bool collideConnected = jointVal.get("collideConnected", false).asBool();
    const b2Vec2 anchorA = jsonToVec2(jointVal["anchorA"]);
    const b2Vec2 anchorB = jsonToVec2(jointVal["anchorB"]);

    b2Joint* joint = nullptr;

    if (type == "wheel") {
        b2WheelJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.localAxisA       = jsonToVec2(jointVal["localAxisA"], b2Vec2(1.0f, 0.0f));
        jd.enableMotor      = jointVal.get("enableMotor", false).asBool();
        jd.motorSpeed       = jsonToFloat(jointVal["motorSpeed"], 0.0f);
        jd.maxMotorTorque   = jsonToFloat(jointVal["maxMotorTorque"], 0.0f);
        jd.frequencyHz      = jointVal.isMember("springFrequency")
                                  ? jsonToFloat(jointVal["springFrequency"], 2.0f)
                                  : jsonToFloat(jointVal["frequency"], 2.0f);
        jd.dampingRatio     = jointVal.isMember("springDampingRatio")
                                  ? jsonToFloat(jointVal["springDampingRatio"], 0.7f)
                                  : jsonToFloat(jointVal["dampingRatio"], 0.7f);
        joint = world->CreateJoint(&jd);
    } else if (type == "revolute") {
        b2RevoluteJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.referenceAngle   = jsonToFloat(jointVal["refAngle"], 0.0f);
        jd.enableLimit      = jointVal.get("enableLimit", false).asBool();
        jd.lowerAngle       = jsonToFloat(jointVal["lowerLimit"], 0.0f);
        jd.upperAngle       = jsonToFloat(jointVal["upperLimit"], 0.0f);
        jd.enableMotor      = jointVal.get("enableMotor", false).asBool();
        jd.motorSpeed       = jsonToFloat(jointVal["motorSpeed"], 0.0f);
        jd.maxMotorTorque   = jsonToFloat(jointVal["maxMotorTorque"], 0.0f);
        joint = world->CreateJoint(&jd);
    } else if (type == "distance") {
        b2DistanceJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.length           = jsonToFloat(jointVal["length"], 0.0f);
        jd.frequencyHz      = jsonToFloat(jointVal["frequency"], 0.0f);
        jd.dampingRatio     = jsonToFloat(jointVal["dampingRatio"], 0.0f);
        joint = world->CreateJoint(&jd);
    } else if (type == "weld") {
        b2WeldJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.referenceAngle   = jsonToFloat(jointVal["refAngle"], 0.0f);
        jd.frequencyHz      = jsonToFloat(jointVal["frequency"], 0.0f);
        jd.dampingRatio     = jsonToFloat(jointVal["dampingRatio"], 0.0f);
        joint = world->CreateJoint(&jd);
    } else if (type == "prismatic") {
        b2PrismaticJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.localAxisA       = jsonToVec2(jointVal["localAxisA"], b2Vec2(1.0f, 0.0f));
        jd.referenceAngle   = jsonToFloat(jointVal["refAngle"], 0.0f);
        jd.enableLimit      = jointVal.get("enableLimit", false).asBool();
        jd.lowerTranslation = jsonToFloat(jointVal["lowerLimit"], 0.0f);
        jd.upperTranslation = jsonToFloat(jointVal["upperLimit"], 0.0f);
        jd.enableMotor      = jointVal.get("enableMotor", false).asBool();
        jd.motorSpeed       = jsonToFloat(jointVal["motorSpeed"], 0.0f);
        jd.maxMotorForce    = jsonToFloat(jointVal["maxMotorForce"], 0.0f);
        joint = world->CreateJoint(&jd);
    } else if (type == "rope") {
        b2RopeJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.maxLength        = jsonToFloat(jointVal["maxLength"], 0.0f);
        joint = world->CreateJoint(&jd);
    } else if (type == "motor") {
        b2MotorJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.linearOffset     = anchorA;
        jd.angularOffset    = jsonToFloat(jointVal["refAngle"], 0.0f);
        jd.maxForce         = jsonToFloat(jointVal["maxForce"], 1.0f);
        jd.maxTorque        = jsonToFloat(jointVal["maxTorque"], 1.0f);
        jd.correctionFactor = jsonToFloat(jointVal["correctionFactor"], 0.3f);
        joint = world->CreateJoint(&jd);
    } else if (type == "friction") {
        b2FrictionJointDef jd;
        jd.bodyA            = bodyA;
        jd.bodyB            = bodyB;
        jd.collideConnected = collideConnected;
        jd.localAnchorA     = anchorA;
        jd.localAnchorB     = anchorB;
        jd.maxForce         = jsonToFloat(jointVal["maxForce"], 0.0f);
        jd.maxTorque        = jsonToFloat(jointVal["maxTorque"], 0.0f);
        joint = world->CreateJoint(&jd);
    }

    if (joint != nullptr) {
        if (jointVal.isMember("name") && jointVal["name"].isString()) {
            m_jointNames[joint] = jointVal["name"].asString();
        }
        RubeCustomProperties props;
        parseCustomProperties(jointVal, props);
        if (joint->GetType() == e_wheelJoint) {
            auto uIt = props.bools.find("useFullDamping");
            if (uIt != props.bools.end() && uIt->second) {
                float dampIn = 0.0f;
                float dampOut = 0.0f;
                auto inIt = props.floats.find("dampingRatioIn");
                if (inIt != props.floats.end()) dampIn = inIt->second;
                auto outIt = props.floats.find("dampingRatioOut");
                if (outIt != props.floats.end()) dampOut = outIt->second;
                static_cast<b2WheelJoint*>(joint)->SetFullDamping(true, dampIn, dampOut);
            }
        }
        if (!props.ints.empty() || !props.floats.empty() || !props.strings.empty() ||
            !props.bools.empty() || !props.vec2s.empty()) {
            m_customProps[joint] = std::move(props);
        }
    }

    return joint;
}

RubeImage B2dJsonNative::parseImage(const Json::Value& imgVal) {
    RubeImage img;
    if (!imgVal.isObject()) {
        return img;
    }

    img.name        = imgVal.get("name", "").asString();
    img.file        = imgVal.get("file", "").asString();
    img.bodyIndex   = imgVal.get("body", -1).asInt();
    if (img.bodyIndex >= 0 && static_cast<size_t>(img.bodyIndex) < m_bodies.size()) {
        img.body = m_bodies[static_cast<size_t>(img.bodyIndex)];
    }
    img.center      = jsonToVec2(imgVal["center"]);
    img.angle       = jsonToFloat(imgVal["angle"], 0.0f);
    img.scale       = jsonToFloat(imgVal["scale"], 1.0f);
    img.aspectScale = jsonToFloat(imgVal["aspectScale"], 1.0f);
    img.flip        = imgVal.get("flip", false).asBool();
    img.opacity     = jsonToFloat(imgVal["opacity"], 1.0f);
    img.filter      = imgVal.get("filter", 1).asInt();
    img.renderOrder = jsonToFloat(imgVal["renderOrder"], 0.0f);

    if (imgVal.isMember("colorTint") && imgVal["colorTint"].isArray()) {
        const Json::Value& ct = imgVal["colorTint"];
        for (Json::ArrayIndex i = 0; i < 4 && i < ct.size(); ++i) {
            img.colorTint[i] = static_cast<uint8_t>(std::clamp(ct[i].asInt(), 0, 255));
        }
    }

    if (imgVal.isMember("corners") && imgVal["corners"].isObject()) {
        const Json::Value& cx = imgVal["corners"]["x"];
        const Json::Value& cy = imgVal["corners"]["y"];
        if (cx.isArray() && cy.isArray() && cx.size() >= 4 && cy.size() >= 4) {
            for (Json::ArrayIndex i = 0; i < 4; ++i) {
                img.corners[i].Set(jsonToFloat(cx[i]), jsonToFloat(cy[i]));
            }
            img.hasCorners = true;
        }
    }

    parseCustomProperties(imgVal, img.customProps);
    return img;
}

b2Body* B2dJsonNative::getBodyByName(const std::string& name) const {
    for (b2Body* b : m_bodies) {
        auto it = m_bodyNames.find(b);
        if (it != m_bodyNames.end() && it->second == name) {
            return b;
        }
    }
    return nullptr;
}

std::vector<b2Body*> B2dJsonNative::getBodiesByName(const std::string& name) const {
    std::vector<b2Body*> out;
    for (b2Body* b : m_bodies) {
        auto it = m_bodyNames.find(b);
        if (it != m_bodyNames.end() && it->second == name) {
            out.push_back(b);
        }
    }
    return out;
}

b2Joint* B2dJsonNative::getJointByName(const std::string& name) const {
    for (b2Joint* j : m_joints) {
        auto it = m_jointNames.find(j);
        if (it != m_jointNames.end() && it->second == name) {
            return j;
        }
    }
    return nullptr;
}

std::vector<b2Joint*> B2dJsonNative::getJointsByName(const std::string& name) const {
    std::vector<b2Joint*> out;
    for (b2Joint* j : m_joints) {
        auto it = m_jointNames.find(j);
        if (it != m_jointNames.end() && it->second == name) {
            out.push_back(j);
        }
    }
    return out;
}

b2Fixture* B2dJsonNative::getFixtureByName(const std::string& name) const {
    for (b2Fixture* f : m_fixtures) {
        auto it = m_fixtureNames.find(f);
        if (it != m_fixtureNames.end() && it->second == name) {
            return f;
        }
    }
    return nullptr;
}

std::vector<b2Fixture*> B2dJsonNative::getFixturesByName(const std::string& name) const {
    std::vector<b2Fixture*> out;
    for (b2Fixture* f : m_fixtures) {
        auto it = m_fixtureNames.find(f);
        if (it != m_fixtureNames.end() && it->second == name) {
            out.push_back(f);
        }
    }
    return out;
}

std::string B2dJsonNative::getBodyName(b2Body* body) const {
    auto it = m_bodyNames.find(body);
    return (it != m_bodyNames.end()) ? it->second : std::string();
}

std::string B2dJsonNative::getJointName(b2Joint* joint) const {
    auto it = m_jointNames.find(joint);
    return (it != m_jointNames.end()) ? it->second : std::string();
}

std::string B2dJsonNative::getFixtureName(b2Fixture* fixture) const {
    auto it = m_fixtureNames.find(fixture);
    return (it != m_fixtureNames.end()) ? it->second : std::string();
}

bool B2dJsonNative::hasCustomFloat(const void* item, const std::string& propName) const {
    auto it = m_customProps.find(item);
    return (it != m_customProps.end()) && it->second.hasFloat(propName);
}

bool B2dJsonNative::hasCustomInt(const void* item, const std::string& propName) const {
    auto it = m_customProps.find(item);
    return (it != m_customProps.end()) && it->second.hasInt(propName);
}

bool B2dJsonNative::hasCustomBool(const void* item, const std::string& propName) const {
    auto it = m_customProps.find(item);
    return (it != m_customProps.end()) && it->second.hasBool(propName);
}

bool B2dJsonNative::hasCustomString(const void* item, const std::string& propName) const {
    auto it = m_customProps.find(item);
    return (it != m_customProps.end()) && it->second.hasString(propName);
}

bool B2dJsonNative::hasCustomVector(const void* item, const std::string& propName) const {
    auto it = m_customProps.find(item);
    return (it != m_customProps.end()) && it->second.hasVector(propName);
}

float B2dJsonNative::getCustomFloat(const void* item, const std::string& propName, float defaultVal) const {
    auto it = m_customProps.find(item);
    if (it != m_customProps.end()) {
        auto pit = it->second.floats.find(propName);
        if (pit != it->second.floats.end()) {
            return pit->second;
        }
    }
    return defaultVal;
}

int32_t B2dJsonNative::getCustomInt(const void* item, const std::string& propName, int32_t defaultVal) const {
    auto it = m_customProps.find(item);
    if (it != m_customProps.end()) {
        auto pit = it->second.ints.find(propName);
        if (pit != it->second.ints.end()) {
            return pit->second;
        }
    }
    return defaultVal;
}

bool B2dJsonNative::getCustomBool(const void* item, const std::string& propName, bool defaultVal) const {
    auto it = m_customProps.find(item);
    if (it != m_customProps.end()) {
        auto pit = it->second.bools.find(propName);
        if (pit != it->second.bools.end()) {
            return pit->second;
        }
    }
    return defaultVal;
}

std::string B2dJsonNative::getCustomString(const void* item, const std::string& propName, const std::string& defaultVal) const {
    auto it = m_customProps.find(item);
    if (it != m_customProps.end()) {
        auto pit = it->second.strings.find(propName);
        if (pit != it->second.strings.end()) {
            return pit->second;
        }
    }
    return defaultVal;
}

b2Vec2 B2dJsonNative::getCustomVector(const void* item, const std::string& propName, const b2Vec2& defaultVal) const {
    auto it = m_customProps.find(item);
    if (it != m_customProps.end()) {
        auto pit = it->second.vec2s.find(propName);
        if (pit != it->second.vec2s.end()) {
            return pit->second;
        }
    }
    return defaultVal;
}

} // namespace hcr2
#endif // HCR2_PC_NATIVE
