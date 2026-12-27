#ifdef AWL_HOST
#include "game/List.inl"
#include "wlp0/BoardSearch.h"

// The native ABI places the virtual pointer before the link fields.
BorderLink::BorderLink() : ListNode<BorderLink>(this) {}
BorderLink::~BorderLink() {}
EdgeLink::EdgeLink() : ListNode<EdgeLink>(this) {}
EdgeLink::~EdgeLink() {}
BorderList::BorderList() {}
BorderList::~BorderList() {}
EdgeList::~EdgeList() {}
#else
#include "game/Field.h"
#include "game/List.h"

struct BorderLink : ListNode<BorderLink> {};
struct EdgeLink : ListNode<EdgeLink> {};

template <class Link>
static inline Link* InitializeBoardLink(Link* self, s32* baseVtable, s32* linkVtable) {
    Field<s32*>(self, 0x10) = baseVtable;
    ListNode<Link>* node = self;
    node->prev = NULL;
    node->next = NULL;
    node->owner = NULL;
    node->value = self;
    Field<s32*>(self, 0x10) = linkVtable;
    return self;
}

extern "C" {
extern s32 lbl_1_data_A14[3];
extern s32 lbl_1_data_A20[3];
extern s32 lbl_1_data_A2C[3];
extern s32 boardEdgeListNodeVtable[3];

BorderLink* ConstructBoardBorderLink(BorderLink* self) {
    return InitializeBoardLink(self, lbl_1_data_A2C, lbl_1_data_A20);
}

EdgeLink* ConstructBoardEdgeLink(EdgeLink* self) {
    return InitializeBoardLink(self, boardEdgeListNodeVtable, lbl_1_data_A14);
}
}
#endif
