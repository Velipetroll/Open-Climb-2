// ============================================================================
// Phase 2 Clean C++20 Reimplementation: ProtobufUtils (5/5 symbols, 5 unique VAs)
// Reconstructed from 
// ============================================================================


#include "hcr2/OnlineServices.h"

#include "base/base64.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace hcr2 {

void ProtobufUtils::xorBuffer(char* buf, int32_t len) {
    if (!buf || len <= 0) {
        return;
    }
    DataManager::xorBuffer(buf, static_cast<size_t>(len));
}

std::shared_ptr<::GameStatus> ProtobufUtils::loadProtobufZippedBase64(const std::string& input) {
    if (input.size() <= 15u) {
        return nullptr;
    }
    const std::string prefix = input.substr(0u, 16u);
    const std::string b64Part = input.substr(16u);
    const int32_t expectedLen = std::atoi(prefix.c_str());
    if (expectedLen <= 0 || b64Part.empty()) {
        return nullptr;
    }

    unsigned char* decoded = nullptr;
    const int decodedLen = cocos2d::base64Decode(
        reinterpret_cast<const unsigned char*>(b64Part.data()),
        static_cast<unsigned int>(b64Part.size()),
        &decoded);
    if (!decoded || decodedLen <= 0) {
        if (decoded) {
            std::free(decoded);
        }
        cocos2d::log("ERROR: Failed to parse protobuf base64 string");
        return nullptr;
    }

    const int32_t xorLen = (expectedLen < decodedLen) ? expectedLen : decodedLen;
    xorBuffer(reinterpret_cast<char*>(decoded), xorLen);

    auto status = std::make_shared<::GameStatus>();
    const bool parsed = status->ParseFromArray(decoded, xorLen);
    std::free(decoded);

    if (!parsed) {
        cocos2d::log("ERROR: Failed to parse protobuf base64 string");
        return nullptr;
    }
    return status;
}

std::string ProtobufUtils::saveProtobufZippedBase64(std::shared_ptr<google::protobuf::Message> msg) {
    if (!msg) {
        return {};
    }
    const size_t byteSize = msg->ByteSizeLong();
    if (byteSize == 0u) {
        return {};
    }

    std::vector<char> buf(byteSize);
    if (!msg->SerializeToArray(buf.data(), static_cast<int>(byteSize))) {
        return {};
    }
    xorBuffer(buf.data(), static_cast<int32_t>(byteSize));

    char* encoded = nullptr;
    const int encodedLen = cocos2d::base64Encode(
        reinterpret_cast<const unsigned char*>(buf.data()),
        static_cast<unsigned int>(byteSize),
        &encoded);
    if (!encoded || encodedLen <= 0) {
        if (encoded) {
            std::free(encoded);
        }
        return {};
    }

    std::string lenStr = std::to_string(static_cast<int32_t>(byteSize));
    while (lenStr.size() < 16u) {
        lenStr.insert(lenStr.begin(), '0');
    }
    std::string result = lenStr + std::string(encoded, static_cast<size_t>(encodedLen));
    std::free(encoded);
    return result;
}

void ProtobufUtils::saveProtobufEncrypted(std::shared_ptr<google::protobuf::Message> msg,
                                          const std::string& filename) {
    if (!msg) {
        return;
    }
    const size_t byteSize = msg->ByteSizeLong();
    if (byteSize == 0u) {
        return;
    }

    std::vector<char> buf(byteSize);
    if (!msg->SerializeToArray(buf.data(), static_cast<int>(byteSize))) {
        return;
    }
    xorBuffer(buf.data(), static_cast<int32_t>(byteSize));

    std::string fullPath = filename;
    if (auto* fileUtils = cocos2d::FileUtils::getInstance()) {
        fullPath = fileUtils->getWritablePath() + filename;
    }

    if (std::FILE* fp = std::fopen(fullPath.c_str(), "wb")) {
        std::fwrite(buf.data(), 1u, byteSize, fp);
        std::fclose(fp);
    }
}

std::shared_ptr<::GameStatus> ProtobufUtils::loadProtobufEncrypted(const std::string& filename) {
    std::string fullPath = filename;
    if (auto* fileUtils = cocos2d::FileUtils::getInstance()) {
        fullPath = fileUtils->getWritablePath() + filename;
    }

    std::FILE* fp = std::fopen(fullPath.c_str(), "rb");
    if (!fp) {
        cocos2d::log("ERROR: Failed to parse protobuf file: %s", filename.c_str());
        return nullptr;
    }

    std::fseek(fp, 0, SEEK_END);
    const long fileSize = std::ftell(fp);
    std::fseek(fp, 0, SEEK_SET);

    if (fileSize <= 0) {
        std::fclose(fp);
        cocos2d::log("ERROR: Failed to parse protobuf file: %s", filename.c_str());
        return nullptr;
    }

    std::vector<char> buf(static_cast<size_t>(fileSize));
    const size_t nread = std::fread(buf.data(), 1u, buf.size(), fp);
    std::fclose(fp);

    xorBuffer(buf.data(), static_cast<int32_t>(nread));

    auto status = std::make_shared<::GameStatus>();
    if (!status->ParseFromArray(buf.data(), static_cast<int>(nread))) {
        cocos2d::log("ERROR: Failed to parse protobuf file: %s", filename.c_str());
        return nullptr;
    }
    return status;
}

} // namespace hcr2
