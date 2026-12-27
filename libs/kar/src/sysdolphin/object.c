#include <sysdolphin/object.h>

void ObjInfoInit(void);

HSD_ClassInfo hsdObj = { ObjInfoInit };
char hsdObj_library_string[] = "sysdolphin_base_library";
char HSD_ObjClassName[] = "hsd_obj";

void ObjInfoInit(void)
{
    hsdInitClassInfo(&hsdObj, &hsdClass,
        hsdObj_library_string, HSD_ObjClassName,
        sizeof(HSD_ObjInfo), sizeof(HSD_Obj));
}
