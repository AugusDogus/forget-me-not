#ifndef GAME_MODULE_H
#define GAME_MODULE_H

typedef void (*ModuleCallback)();

extern "C" ModuleCallback _ctors[];
extern "C" ModuleCallback _dtors[];

#endif
