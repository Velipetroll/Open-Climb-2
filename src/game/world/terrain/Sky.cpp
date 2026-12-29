// ============================================================================
// Phase 2 Clean Implementation — Sky (4 tracker symbols / 3 unique VAs)
// ============================================================================


#include "hcr2/RenderTerrain.h"

#include <cstring>

namespace hcr2 {

namespace {

inline float clamp_005_095(float v) {
    if (v > 0.95f) return 0.95f;
    if (v < 0.05f) return 0.05f;
    return v;
}

inline void writeFloatAt(uint8_t* base, size_t offset, float value) {
    std::memcpy(base + offset, &value, sizeof(float));
}

} // namespace

Sky::~Sky() {
    for (auto& layer : layers) {
        if (layer.vb != nullptr) {
            delete layer.vb;
            layer.vb = nullptr;
        }
        if (layer.texture != nullptr) {
            layer.texture->release();
            layer.texture = nullptr;
        }
    }
    layers.clear();
}

void Sky::updateVertices() {
    for (auto& layer : layers) {
        auto* data = static_cast<uint8_t*>(layer.vb->getData());

        if (layer.mode != 0u) {
            const float halfU    = (layer.zoom * screenW) * 0.5f;
            const float negHalfV = (layer.zoom * screenH) * -0.5f;
            const float centerU  = (layer.parallax * camX) / camScaleX + 0.5f;
            const float centerV  = 1.0f - ((camY + 300.0f) * layer.parallax) / camScaleY;

            const float u0   = centerU - halfU;
            const float u1   = centerU + halfU;
            const float vTop = clamp_005_095(centerV - negHalfV);
            const float vBot = clamp_005_095(centerV + negHalfV);

            writeFloatAt(data, 0x0cu, u0);
            writeFloatAt(data, 0x10u, vTop);
            writeFloatAt(data, 0x20u, u1);
            writeFloatAt(data, 0x24u, vTop);
            writeFloatAt(data, 0x34u, u0);
            writeFloatAt(data, 0x38u, vBot);
            writeFloatAt(data, 0x48u, u1);
            writeFloatAt(data, 0x4cu, vBot);
        } else {
            const float u0 = (camX * layer.parallax) / camScaleX + layer.offU;
            const float du = (screenW * 1.5f) / layer.texW;
            const float dv = (screenH * 1.5f) / layer.texH;
            const float u1 = u0 + du;
            const float v0 = layer.offV;
            const float v1 = layer.offV + dv;

            writeFloatAt(data, 0x0cu, u0);
            writeFloatAt(data, 0x10u, v0);
            writeFloatAt(data, 0x20u, u1);
            writeFloatAt(data, 0x24u, v0);
            writeFloatAt(data, 0x34u, u0);
            writeFloatAt(data, 0x38u, v1);
            writeFloatAt(data, 0x48u, u1);
            writeFloatAt(data, 0x4cu, v1);
        }

        layer.vb->uploadToGPU(0, -1);
    }
}

} // namespace hcr2
