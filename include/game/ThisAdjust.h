#ifndef GAME_THIS_ADJUST_H
#define GAME_THIS_ADJUST_H

#include "dolphin/types.h"

// A secondary base receives a pointer into its owner. Metrowerks emits an
// adjusting entry point for each override, with an extra lookup for a virtual
// base. Only those compiler-generated entry points are linked. The real
// overrides are resolved to their separate definitions by the unit manifest.
namespace ThisAdjust {

template <int Offset> struct Prefix {
    u8 data[Offset];
};

template <int Size> struct Interface {
    u8 data[Size - 4];
    virtual void Dispatch();
};

template <> struct Interface<4> {
    virtual void Dispatch();
};

} // namespace ThisAdjust

// Defining the first virtual method requests emission of the class vtable,
// including the secondary entry point for the declared override.
#define SECONDARY_ENTRY(Name, Offset)                                      \
    struct Name : ThisAdjust::Prefix<Offset>, ThisAdjust::Interface<4> {   \
        virtual void EmitTable();                                         \
        virtual void Dispatch();                                          \
    };                                                                    \
    void Name::EmitTable() {}

#define VIRTUAL_ENTRY(Name, Offset, Size)                                  \
    struct Name : virtual ThisAdjust::Interface<Size> {                     \
        u8 data[Offset - 8];                                              \
        virtual void EmitTable();                                         \
        virtual void Dispatch();                                          \
    };                                                                    \
    void Name::EmitTable() {}

#define VIRTUAL_ROOT_ENTRY(Name, Size)                                  \
    struct Name : virtual ThisAdjust::Interface<Size> {                     \
        virtual void EmitTable();                                         \
        virtual void Dispatch();                                          \
    };                                                                    \
    void Name::EmitTable() {}

#endif
