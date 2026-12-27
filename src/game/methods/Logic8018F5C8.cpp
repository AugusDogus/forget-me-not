#include "game/PathBlocks.h"

template <class T> void PathBlocks<T>::Append(const T& value) {
    count++;
    if (count + offset > blocks * PathBlock<T>::Capacity) {
        if (first) {
            PathBlock<T>* last = first;
            while (last->next) {
                last = last->next;
            }
            last->next = new ("SimpleArray.h", 174) PathBlock<T>;
        } else {
            first = new ("SimpleArray.h", 178) PathBlock<T>;
        }
        blocks++;
    }
    At(count - 1) = value;
}

template struct PathBlocks<u32>;
template struct PathBlocks<PathRecord>;
