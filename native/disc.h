#pragma once

#include "disc_image.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>

struct ARCHandle;

namespace awl {

// Views borrow stable ranges from the raw or packed disc image. Keep the Disc
// alive and the image unchanged for as long as those views are in use.
class Disc {
public:
    explicit Disc(const std::filesystem::path& path);
    ~Disc();

    // Check the full disc against the retail SHA-1 before using trusted decoders.
    void verify() const;

    // Separate nested archives with '!', e.g. "boy_0.arc!boy_0.gpl".
    Bytes file(std::string_view path) const;
    // The index is local to the archive's FST. Duplicate names like '@' are common.
    Bytes entry(std::string_view archive, std::uint32_t index) const;

    // The SDK keeps its current directory in a private copy of this handle.
    // Its table and names are borrowed. DVD offsets address the complete image.
    ARCHandle filesystem() const;
    Bytes bytes(std::size_t offset = 0, std::size_t length = DiscImage::size) const;

private:
    struct Image;
    std::unique_ptr<Image> image;
};

} // namespace awl
