#include "data/files.h"
#include "data/formats.h"

#include "game/FileManager.h"

#include <cstring>
#include <limits>

namespace awl::data {
namespace {

void* prepare(void* buffer, unsigned size, const char* path, FileManager* owner, bool block) {
    if (!buffer) throw std::runtime_error("Missing file buffer for " + std::string(path));
    auto image = convert(Bytes(static_cast<const u8*>(buffer), size), path);
    if (!image) return buffer;
    if (image->size() > size) {
        if (!owner || image->size() > std::numeric_limits<u32>::max()) {
            throw std::runtime_error("The native image of " + std::string(path) +
                                     " exceeds its buffer. Use FileManager::Load for this resource.");
        }
        const auto bytes = static_cast<u32>(image->size());
        void* expanded = block ? owner->AllocateBlock(bytes, path) : owner->Allocate(bytes, path);
        if (!expanded) throw std::runtime_error("Cannot allocate host image for " + std::string(path));
        owner->Release(buffer);
        buffer = expanded;
    }
    std::memcpy(buffer, image->data(), image->size());
    return buffer;
}

} // namespace

void* convertFile(void* buffer, unsigned size, const char* path, bool block) {
    return prepare(buffer, size, path, gFiles, block);
}

void convertInPlace(void* buffer, unsigned size, const char* path) {
    prepare(buffer, size, path, nullptr, false);
}

} // namespace awl::data
