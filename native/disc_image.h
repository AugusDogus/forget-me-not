#pragma once

#include "bytes.h"

#include <filesystem>
#include <memory>

namespace awl {

// The game's DVD streams and ARC files borrow stable, overlapping disc ranges.
class DiscImage {
public:
    static constexpr std::size_t size = 1'459'978'240;
    explicit DiscImage(const std::filesystem::path& path);
    ~DiscImage();
    Bytes view(std::size_t offset, std::size_t length) const;
    void verify() const;

private:
    struct Unmap { void operator()(std::uint8_t* data) const; };
    struct Packed;
    std::unique_ptr<std::uint8_t, Unmap> iso;
    std::unique_ptr<Packed> packed;
};

} // namespace awl
