// =============================================================================
// GhostCar.cpp — Clean C++20 implementation of GhostCar (13 unique VAs / 15 syms)
// =============================================================================


#include "hcr2/ReplaysAndGhosts.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace hcr2 {

// -----------------------------------------------------------------------------
// GhostCar::setVisible(bool)
// -----------------------------------------------------------------------------
void GhostCar::setVisible(bool visible) {
    if (m_rootNode != nullptr) {
        m_rootNode->setVisible(visible);
    }
}

// -----------------------------------------------------------------------------
// GhostCar::updateOpacity(b2Vec2 const&)
// -----------------------------------------------------------------------------
void GhostCar::updateOpacity(const b2Vec2& /*pos*/) {
    // No-op in original binary.
}

// -----------------------------------------------------------------------------
// GhostCar::getReplayData()
// -----------------------------------------------------------------------------
std::shared_ptr<::Replay> GhostCar::getReplayData() {
    return m_replay;
}

// -----------------------------------------------------------------------------
// GhostCar::getTime() const
// -----------------------------------------------------------------------------
float GhostCar::getTime() const {
    if (m_replay == nullptr) {
        return 0.0f;
    }
    if (m_replay->time() > 0.0f) {
        return m_replay->time() * m_timeScale;
    }
    if (m_replay->has_framedata() && m_replay->framedata().frames_size() > 0) {
        const auto& fd = m_replay->framedata();
        return fd.frames(fd.frames_size() - 1).timestamp() * m_timeScale;
    }
    if (m_replay->frames_size() > 0) {
        return m_replay->frames(m_replay->frames_size() - 1).timestamp() * m_timeScale;
    }
    return 0.0f;
}

// -----------------------------------------------------------------------------
// GhostCar::~GhostCar()
// -----------------------------------------------------------------------------
GhostCar::~GhostCar() {
    if (m_rootNode != nullptr) {
        m_rootNode->removeFromParentAndCleanup(true);
    }
}

// -----------------------------------------------------------------------------
// GhostCar::addAttachment(const string&, AttachmentDefinition&)
// -----------------------------------------------------------------------------
void GhostCar::addAttachment(const std::string& /*name*/, AttachmentDefinition& def) {
    Json::Value* jsonVal = RubeManager::getInstance().getValue(def.source);
    detail::ghostCarAddAttachmentFromJson(this, jsonVal);
}

// -----------------------------------------------------------------------------
// GhostCar::addTyreTracks(const string& wheel, float dt)
// -----------------------------------------------------------------------------
void GhostCar::addTyreTracks(const std::string& wheel, float dt) {
    cocos2d::Node* chassis = m_sprites["chassis"];
    const float posX = (chassis != nullptr) ? chassis->getPosition().x : 0.0f;

    TerrainBlock* terrain = detail::gameContentLayerGetTerrain(m_contentLayer, posX);
    if (terrain == nullptr) {
        return;
    }

    auto it = m_sprites.find(wheel);
    if (it == m_sprites.end() || it->second == nullptr) {
        return;
    }

    cocos2d::Node* wheelNode = it->second;
    const float wheelY  = wheelNode->getPositionY();
    const float wheelX  = wheelNode->getPositionX();
    const float groundY = terrain->getHeightAt(wheelX);
    if ((wheelY - 1.0f) > groundY) {
        return;
    }

    const int32_t tyreStyle = (m_carDef != nullptr) ? m_carDef->numTyreTracks : 0;
    terrain->addTyreTracksAt(wheelX + 0.25f, dt * 10.0f, 1, tyreStyle, true);
}

// -----------------------------------------------------------------------------
// GhostCar::getNode()
// -----------------------------------------------------------------------------
cocos2d::Node* GhostCar::getNode() {
    auto it = m_sprites.find("chassis");
    return (it != m_sprites.end()) ? it->second : nullptr;
}

// -----------------------------------------------------------------------------
// GhostCar::interpolateTransform(const VehicleTransform&, const VehicleTransform&, float)
//
// -----------------------------------------------------------------------------
void GhostCar::interpolateTransform(const ::VehicleTransform& trA,
                                    const ::VehicleTransform& trB,
                                    float t) {
    const float z = GameData::getInstance().ghostPositionZ;

    constexpr float kPosScale = 0.01f;
    constexpr float kRadToDeg = 57.2958f;

    const int countA = trA.bodytransforms_size();
    const int countB = trB.bodytransforms_size();
    for (int i = 0; i < countA; ++i) {
        const ::BodyTransform& btA = trA.bodytransforms(i);
        auto it = m_sprites.find(btA.bodyid());
        if (it == m_sprites.end() || it->second == nullptr) {
            continue;
        }
        cocos2d::Node* node = it->second;

        const ::BodyTransform* btBPtr = nullptr;
        if (i < countB && trB.bodytransforms(i).bodyid() == btA.bodyid()) {
            btBPtr = &trB.bodytransforms(i);
        } else {
            for (int j = 0; j < countB; ++j) {
                if (trB.bodytransforms(j).bodyid() == btA.bodyid()) {
                    btBPtr = &trB.bodytransforms(j);
                    break;
                }
            }
        }
        const ::BodyTransform& btB = (btBPtr != nullptr) ? *btBPtr : btA;

        const float ax = btA.position().x() * kPosScale;
        const float ay = btA.position().y() * kPosScale;
        const float aa = btA.angle() * kPosScale;

        const float bx = btB.position().x() * kPosScale;
        const float by = btB.position().y() * kPosScale;
        const float ba = btB.angle() * kPosScale;

        const float ix = ax + t * (bx - ax);
        const float iy = ay + t * (by - ay);
        const float ia = aa + t * (ba - aa);

        node->setPosition3D(cocos2d::Vec3(ix, iy, z));
        node->setRotation(-(ia * kRadToDeg));
    }
}

// -----------------------------------------------------------------------------
// GhostCar::interpolateStep(float)
// -----------------------------------------------------------------------------
void GhostCar::interpolateStep(float time) {
    const ::FrameData& rdata = m_replay->framedata();
    const ::ReplayFrame& f0  = rdata.frames(m_frameIndex);
    const ::ReplayFrame& f1  = rdata.frames(m_frameIndex + 1);

    const float t0    = f0.timestamp() * m_timeScale;
    const float t1    = f1.timestamp() * m_timeScale;
    const float denom = t1 - t0;
    float alpha       = (denom > 1e-6f) ? ((time - t0) / denom) : 0.0f;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    interpolateTransform(f0.transform(), f1.transform(), alpha);
}

// -----------------------------------------------------------------------------
// GhostCar::stepOldVersion(float, float)
// -----------------------------------------------------------------------------
void GhostCar::stepOldVersion(float time, float dt) {
    const int count = m_replay->frames_size();
    if (count < 2 || m_frameIndex >= count - 1) {
        return;
    }

    while (m_frameIndex < count - 2 &&
           time >= m_replay->frames(m_frameIndex + 1).timestamp() * m_timeScale) {
        ++m_frameIndex;
    }

    const ::ReplayFrame& f0 = m_replay->frames(m_frameIndex);
    const ::ReplayFrame& f1 = m_replay->frames(m_frameIndex + 1);
    const float t0    = f0.timestamp() * m_timeScale;
    const float t1    = f1.timestamp() * m_timeScale;
    const float denom = t1 - t0;
    float alpha       = (denom > 1e-6f) ? ((time - t0) / denom) : 0.0f;
    if (alpha < 0.0f) alpha = 0.0f;
    if (alpha > 1.0f) alpha = 1.0f;

    interpolateTransform(f0.transform(), f1.transform(), alpha);

    auto chIt = m_sprites.find("chassis");
    cocos2d::Node* chassis = (chIt != m_sprites.end()) ? chIt->second : nullptr;
    const float posX = (chassis != nullptr) ? chassis->getPosition().x : 0.0f;

    TerrainBlock* terrain = detail::gameContentLayerGetTerrain(m_contentLayer, posX);
    if (terrain == nullptr) {
        return;
    }

    auto it = m_sprites.find("rearWheel");
    if (it == m_sprites.end() || it->second == nullptr) {
        return;
    }

    cocos2d::Node* wheelNode = it->second;
    const float wheelY  = wheelNode->getPositionY();
    const float wheelX  = wheelNode->getPositionX();
    const float groundY = terrain->getHeightAt(wheelX);
    if ((wheelY - 1.0f) > groundY) {
        return;
    }

    const int32_t tyreStyle = (m_carDef != nullptr) ? m_carDef->numTyreTracks : 0;
    terrain->addTyreTracksAt(wheelX + 0.25f, dt * 10.0f, 1, tyreStyle, true);
}

// -----------------------------------------------------------------------------
// GhostCar::step(float, float)
// -----------------------------------------------------------------------------
void GhostCar::step(float time, float dt) {
    if (m_active) {
        m_elapsedTime += dt;
    }

    if (m_replay == nullptr) {
        return;
    }

    if (!m_replay->has_framedata() || m_replay->framedata().frames_size() == 0) {
        stepOldVersion(time, dt);
        return;
    }

    const ::FrameData& rdata = m_replay->framedata();
    const int count = rdata.frames_size();
    if (count < 2 || m_frameIndex >= count - 1) {
        return;
    }

    while (m_frameIndex < count - 2 &&
           time >= rdata.frames(m_frameIndex + 1).timestamp() * m_timeScale) {
        ++m_frameIndex;
    }

    if (m_replay->vehicle() == "minitank") {
        auto w2It = m_sprites.find("wheel2");
        auto w4It = m_sprites.find("wheel4");
        cocos2d::Node* w2 = (w2It != m_sprites.end()) ? w2It->second : nullptr;
        cocos2d::Node* w4 = (w4It != m_sprites.end()) ? w4It->second : nullptr;
        const float sumBefore = ((w2 != nullptr) ? w2->getRotation() : 0.0f) +
                                ((w4 != nullptr) ? w4->getRotation() : 0.0f);

        interpolateStep(time);

        w2It = m_sprites.find("wheel2");
        w4It = m_sprites.find("wheel4");
        w2 = (w2It != m_sprites.end()) ? w2It->second : nullptr;
        w4 = (w4It != m_sprites.end()) ? w4It->second : nullptr;
        const float sumAfter = ((w2 != nullptr) ? w2->getRotation() : 0.0f) +
                               ((w4 != nullptr) ? w4->getRotation() : 0.0f);

        if (m_chainTrack != nullptr) {
            m_chainTrack->addTrackMovement(dt * (sumAfter - sumBefore));
            m_chainTrack->updateVertices(false);
        }

        addTyreTracks("wheel3", dt);
    } else {
        interpolateStep(time);
        addTyreTracks("rearWheel", dt);
    }

    // Update physics body transform from chassis node position & rotation
    auto chIt = m_sprites.find("chassis");
    cocos2d::Node* chassis = (chIt != m_sprites.end()) ? chIt->second : nullptr;
    if (chassis != nullptr && m_bodyWrapper != nullptr && m_bodyWrapper->m_body != nullptr) {
        const cocos2d::Vec2 pos = chassis->getPosition();
        const float rotDeg = chassis->getRotation();
        constexpr float kDegToRad = 0.0174532924f;
        const float rad = -(rotDeg * kDegToRad);
        m_bodyWrapper->m_body->SetTransform(b2Vec2(pos.x, pos.y), rad);
    }
}

// -----------------------------------------------------------------------------
// GhostCar::GhostCar(GameContentLayer*, shared_ptr<Replay>, float)
// -----------------------------------------------------------------------------
GhostCar::GhostCar(GameContentLayer* layer, std::shared_ptr<::Replay> replay, float timeScale)
    : m_contentLayer(layer),
      m_replay(std::move(replay)),
      m_timeScale(timeScale) {
    m_rootNode = cocos2d::Node::create();
    if (m_rootNode != nullptr) {
        m_rootNode->setCameraMask(2u, true);
    }
    detail::gameContentLayerAddContent(m_contentLayer, m_rootNode, 5);

    Json::Value* jsonVal = nullptr;
    if (m_replay != nullptr) {
        jsonVal = RubeManager::getInstance().getValue(m_replay->vehicle());
    }
    detail::ghostCarLoad(this, jsonVal);

    if (m_replay != nullptr && m_replay->has_zippedframedata() &&
        (!m_replay->has_framedata() || m_replay->framedata().frames_size() == 0)) {
        const std::string& comp = m_replay->zippedframedata();
        unsigned char* outBuf = nullptr;
        unsigned long outLen = 0;
        if (Utils::decompressData(reinterpret_cast<const unsigned char*>(comp.data()),
                                  static_cast<int>(comp.size()),
                                  &outBuf, outLen) &&
            outBuf != nullptr) {
            (void)m_replay->mutable_framedata()->ParseFromArray(outBuf, static_cast<int>(outLen));
            std::free(outBuf);
        }
    }

    m_frameIndex = 0;
    step(0.0f, 0.0f);
}

} // namespace hcr2
