#ifndef GAME_SINGLETON_H
#define GAME_SINGLETON_H

// Registration takes place during base construction, before members are built.
template <class T, T** instance> struct Singleton {
    explicit Singleton(T* object) { *instance = object; }
    ~Singleton() { *instance = 0; }
    static T* Instance() { return *instance; }
};

#endif
