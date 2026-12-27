#pragma once

// C++98 boundary for the original game. Each marker follows its corresponding
// GX load, before any other command can be written to the FIFO.
namespace awl { namespace gx { namespace between {
void begin(int scene, int mode, unsigned interval);
bool model(const void* object, const void* section, const float view[3][4], const float world[3][4]);
void normal();
void skin(const void* vertices, unsigned count);
void wave(const float matrix[3][4], unsigned slot);
void end();
}}} // namespace awl::gx::between
