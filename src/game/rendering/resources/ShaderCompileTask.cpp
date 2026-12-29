// ============================================================================
// Phase 2 Clean Implementation — ShaderCompileTask (5 tracker symbols / 4 unique VAs)
// ============================================================================


#include "hcr2/AssetLoading.h"

namespace hcr2 {

ShaderCompileTask::~ShaderCompileTask() = default;

bool ShaderCompileTask::load() {
    if (compiled && program) {
        program->reset();
    }

    cocos2d::FileUtils* fileUtils = cocos2d::FileUtils::getInstance();
    std::string vshFullPath = fileUtils->fullPathForFilename(vshPath);
    std::string vshSrc = fileUtils->getStringFromFile(vshFullPath);
    detail::preprocessShaderSource(vshSrc);

    std::string fshFullPath = fileUtils->fullPathForFilename(fshPath);
    std::string fshSrc = fileUtils->getStringFromFile(fshFullPath);
    detail::preprocessShaderSource(fshSrc);

    if (program) {
        program->initWithByteArrays(vshSrc.c_str(), fshSrc.c_str(), "");
        for (const auto& param : parameters) {
            program->bindAttribLocation(param.first, param.second);
        }
    }

    compiled = true;
    return true;
}

void ShaderCompileTask::addParameter(const char* name, unsigned int index) {
    parameters.emplace_back(name ? name : "", static_cast<uint32_t>(index));
}

} // namespace hcr2
