#include "data/formats.h"
#include "data/layout.h"
#include "game/MapResources.h"

namespace awl::data {
namespace {

// COL has a depth-first quadtree. Children are relative to the file, while
// face and vertex offsets are relative to the start of their own node.
template<class T>
std::size_t appendNode(Bytes data, Buffer& image, std::size_t at, unsigned depth) {
    using Node = CollisionNode<T>;
    constexpr auto header = Layout<Node>::size;
    constexpr auto vertexSize = std::is_same_v<T, s16> ? 4 * sizeof(s16) : 3 * sizeof(f32);
    auto node = record<Node>(data, at);
    const bool branch = node.children[0] != nullptr;
    const auto faceBytes = node.faceCount * sizeof(u16) * 4;
    if (depth >= 16 || (branch && (node.faceCount || node.vertexCount)) ||
        reinterpret_cast<std::uintptr_t>(node.faces) != header ||
        reinterpret_cast<std::uintptr_t>(node.vertices) != header + faceBytes ||
        node.extraCount || node.extraData) {
        throw std::runtime_error("Invalid COL node at byte " + std::to_string(at));
    }
    const auto faces = slice(data, at + header, faceBytes);
    const auto vertices = slice(data, at + header + faceBytes, node.vertexCount * vertexSize);
    auto next = at + header + faceBytes + vertices.size();
    const auto start = image.size();
    const auto faceStart = start + sizeof(Node);
    const auto vertexStart = faceStart + faceBytes;
    image.resize(vertexStart + vertices.size());
    node.faces = reinterpret_cast<u16*>(sizeof(Node));
    node.vertices = reinterpret_cast<T*>(sizeof(Node) + faceBytes);
    for (std::size_t i = 0; i < faces.size(); i += sizeof(u16)) {
        const auto value = be16(faces, i);
        if (i % 8 && value >= node.vertexCount) {
            throw std::runtime_error("Invalid COL vertex index at byte " + std::to_string(at + header + i));
        }
        write(image, faceStart + i, value);
    }
    for (std::size_t i = 0; i < vertices.size(); i += sizeof(T)) {
        T value;
        readField(value, vertices, i);
        write(image, vertexStart + i, value);
    }
    for (auto& child : node.children) {
        if (reinterpret_cast<std::uintptr_t>(child) != (branch ? next : 0)) {
            throw std::runtime_error("Invalid COL child at byte " + std::to_string(at));
        }
        if (branch) {
            // An odd number of float vertices ends four bytes short of the
            // pointer alignment required by the next native node.
            constexpr auto mask = alignof(Node) - 1;
            image.resize((image.size() + mask) & ~mask);
            child = reinterpret_cast<Node*>(image.size());
            next = appendNode<T>(data, image, next, depth + 1);
        }
    }
    write(image, start, node);
    return next;
}

} // namespace

Buffer convertCollision(Bytes data) {
    const auto header = record<CollisionFile>(data);
    if (header.marker != 0xe7e3f1f4 || header.type > 1 || header.shift >= 31) {
        throw std::runtime_error("Invalid COL header or coordinate scale");
    }
    Buffer image(sizeof(header));
    write(image, 0, header);
    const auto end = header.type ? appendNode<s16>(data, image, Layout<CollisionFile>::size, 0)
                                 : appendNode<f32>(data, image, Layout<CollisionFile>::size, 0);
    if (end != data.size()) throw std::runtime_error("Unexpected trailing COL data");
    return image;
}

// SPL stores one entry per room, then the variable-length trigger paths.
// Both pointer arrays are file relative and are relocated by MapEntryList.
Buffer convertMapEntries(Bytes data) {
    const auto marker = be32(data, 0);
    const auto count = be32(data, 4);
    const auto rooms = slice(data, 8, std::size_t(count) * 4);
    if (marker != 0xf0f0e1ec || !count) throw std::runtime_error("Invalid SPL header");
    Buffer image(offsetof(MapEntryList, entries) + count * sizeof(MapEntry*));
    write(image, 0, marker);
    write(image, 4, count);
    std::size_t cursor = 8 + rooms.size();
    for (std::size_t room = 0; room < count; ++room) {
        if (be32(rooms, room * 4) != cursor) {
            throw std::runtime_error("Invalid SPL entry for room " + std::to_string(room));
        }
        const auto paths = be32(data, cursor);
        cursor += 4 + slice(data, cursor + 4, std::size_t(paths) * 4).size();
        const auto start = image.size();
        write(image, offsetof(MapEntryList, entries) + room * sizeof(MapEntry*), start);
        image.resize(start + offsetof(MapEntry, records) + paths * sizeof(MapTrigger*));
        write(image, start, paths);
    }
    std::size_t entry = offsetof(MapEntryList, entries) + count * sizeof(MapEntry*);
    for (std::size_t room = 0; room < count; ++room) {
        const std::size_t offset = be32(rooms, room * 4);
        const auto paths = be32(data, offset);
        entry += offsetof(MapEntry, records);
        for (std::size_t i = 0; i < paths; ++i, entry += sizeof(MapTrigger*)) {
            if (be32(data, offset + 4 + i * 4) != cursor) {
                throw std::runtime_error("Invalid SPL path for room " + std::to_string(room));
            }
            const auto points = be32(data, cursor + 4);
            const auto path = slice(data, cursor, 8 + points * sizeof(Vec));
            const auto start = image.size();
            write(image, entry, start);
            image.resize(start + path.size());
            for (std::size_t j = 0; j < path.size(); j += 4) {
                write(image, start + j, be32(path, j));
            }
            cursor += path.size();
        }
    }
    if (cursor != data.size()) throw std::runtime_error("Unexpected trailing SPL data");
    return image;
}

} // namespace awl::data
