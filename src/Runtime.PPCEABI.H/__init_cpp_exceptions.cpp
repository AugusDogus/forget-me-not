// CodeWarrior exception registration, based on projectPiki/pikmin2.
static int fragmentID = -2;

static asm char* GetR2() {
    nofralloc
    mr r3, r2
    blr
}

extern "C" {
extern char _eti_init_info[];
int __register_fragment(void* info, char* toc);
void __unregister_fragment(int id);
void __destroy_global_chain();

void __init_cpp_exceptions() {
    if (fragmentID == -2) {
        char* toc = GetR2();
        fragmentID = __register_fragment(_eti_init_info, toc);
    }
}

void __fini_cpp_exceptions() {
    if (fragmentID != -2) {
        __unregister_fragment(fragmentID);
        fragmentID = -2;
    }
}
}

typedef void (*Callback)();
__declspec(section ".ctors") extern Callback const __init_cpp_exceptions_reference = __init_cpp_exceptions;
__declspec(section ".dtors") extern Callback const __destroy_global_chain_reference = __destroy_global_chain;
__declspec(section ".dtors") extern Callback const __fini_cpp_exceptions_reference = __fini_cpp_exceptions;
