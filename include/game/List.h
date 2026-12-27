#ifndef GAME_LIST_H
#define GAME_LIST_H

#include "dolphin/types.h"

// A node belongs to at most one list. The payload survives a detach.
template <class T> struct ListNode {
    ListNode* prev;
    ListNode* next;
    void* owner;
    T* value;

    ListNode(T* payload = NULL, void* list = NULL)
        : prev(NULL), next(NULL), owner(list), value(payload) {}
    virtual ~ListNode() { Detach(); }
    void Detach();
    void InsertAfter(ListNode* node);
};

template <class T> struct IntrusiveList {
    typedef ListNode<T> Link;
    Link head;
    Link tail;

    IntrusiveList() : head(NULL, this) { tail.InsertAfter(&head); }
    virtual ~IntrusiveList() { ClearLinks(); }
    void ClearLinks();
    void Append(Link* node);
    void Insert(Link* after, Link* node);
};

#endif
