// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ScriptReference (4/4 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/AudioAndTriggers.h"

namespace hcr2 {

ScriptReference::~ScriptReference() = default;

ScriptReference::ScriptReference(const ScriptReference& other)
    : str0(other.str0)
    , str1(other.str1)
    , str2(other.str2)
    , word0(other.word0)
    , word1(other.word1)
    , word2(other.word2)
    , flag(other.flag) {}

} // namespace hcr2
