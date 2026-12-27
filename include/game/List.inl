#include "game/List.h"

template <class T> void ListNode<T>::Detach() {
    ListNode* left = prev;
    ListNode* right = next;
    if (left) {
        left->next = right;
    }
    if (right) {
        right->prev = left;
    }
    prev = NULL;
    next = NULL;
    owner = NULL;
}

template <class T> void ListNode<T>::InsertAfter(ListNode* node) {
    if (owner) {
        Detach();
    }
    ListNode* right = node->next;
    node->next = this;
    if (right) {
        right->prev = this;
    }
    prev = node;
    next = right;
    owner = node->owner;
}

template <class T> void IntrusiveList<T>::ClearLinks() {
    Link* end = &tail;
    Link* item = head.next;
    while (item != end) {
        item->Detach();
        item = head.next;
    }
}

template <class T> void IntrusiveList<T>::Append(Link* node) {
    node->InsertAfter(tail.prev);
}

template <class T> void IntrusiveList<T>::Insert(Link* after, Link* node) {
    node->InsertAfter(after);
}
