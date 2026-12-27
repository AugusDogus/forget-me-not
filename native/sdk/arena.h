#pragma once

// Only game object files have their calls to delete redirected to these hooks.
extern "C" void AwlGameDelete(void* address);
extern "C" void AwlGameDeleteArray(void* address);
