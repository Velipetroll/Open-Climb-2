// ============================================================================
// Phase 2 Clean C++20 Reimplementation: Guid (13/13 symbols)
// Reconstructed from 
// ============================================================================


#include "hcr2/UtilsAndDefs.h"

#include <cstring>

namespace hcr2 {

namespace {

inline unsigned char hexCharToNibble(char ch) noexcept {
    if (ch >= '0' && ch <= '9') return static_cast<unsigned char>(ch - '0');
    if (ch >= 'a' && ch <= 'f') return static_cast<unsigned char>(ch - 'a' + 10);
    if (ch >= 'A' && ch <= 'F') return static_cast<unsigned char>(ch - 'A' + 10);
    return 0u;
}

inline unsigned char hexPairToChar(char a, char b) noexcept {
    return static_cast<unsigned char>((hexCharToNibble(a) << 4u) | hexCharToNibble(b));
}

} // namespace

Guid::Guid()
    : m_bytes(BYTE_LEN, 0u) {}

Guid::Guid(const std::vector<unsigned char>& bytes)
    : m_bytes(bytes) {}

Guid::Guid(const Guid& other)
    : m_bytes(other.m_bytes) {}

Guid::Guid(const unsigned char* bytes)
    : m_bytes(BYTE_LEN, 0u) {
    if (bytes != nullptr) {
        std::memcpy(m_bytes.data(), bytes, BYTE_LEN);
    }
}

Guid::Guid(const std::string& fromString) {
    bool lookingForFirst = true;
    char firstChar = 0;

    for (char ch : fromString) {
        if (ch == '-') {
            continue;
        }
        if (lookingForFirst) {
            firstChar = ch;
            lookingForFirst = false;
        } else {
            m_bytes.push_back(hexPairToChar(firstChar, ch));
            lookingForFirst = true;
        }
    }
}

Guid& Guid::operator=(const Guid& other) {
    if (this != &other) {
        m_bytes = other.m_bytes;
    }
    return *this;
}

bool Guid::operator==(const Guid& other) const {
    if (m_bytes.size() != other.m_bytes.size()) {
        return false;
    }
    if (m_bytes.empty()) {
        return true;
    }
    return std::memcmp(m_bytes.data(), other.m_bytes.data(), m_bytes.size()) == 0;
}

bool Guid::operator!=(const Guid& other) const {
    return !(*this == other);
}

} // namespace hcr2
