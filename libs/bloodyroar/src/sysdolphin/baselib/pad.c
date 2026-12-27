#include "sysdolphin/baselib/controller.h"
#include "dolphin/os.h"

extern HSD_RumbleData padRumbleLists[PAD_CHANMAX];

void HSD_PadRumbleOffN(u8 no);

void HSD_PadRenewStatus(void)
{
    HSD_PadRenewRawStatus();
    HSD_PadRenewMasterStatus();
    HSD_PadRenewCopyStatus();
}

static inline void discardPadQueue(void)
{
    BOOL enabled = OSDisableInterrupts();
    PadLibData* pad = &HSD_PadLibData;
    pad->qread = pad->qwrite;
    pad->qcount = 0;
    OSRestoreInterrupts(enabled);
}

void HSD_PadReset(void)
{
    PadLibData* pad = &HSD_PadLibData;
    BOOL enabled = OSDisableInterrupts();
    int i;
    HSD_PadRumbleRemoveAll();
    for (i = 0; i < PAD_CHANMAX; ++i) {
        HSD_PadRumbleOffN(i);
    }
    discardPadQueue();
    PADRecalibrate(PAD_CHAN0_BIT | PAD_CHAN1_BIT | PAD_CHAN2_BIT | PAD_CHAN3_BIT);
    pad->reset_switch = 0;
    OSRestoreInterrupts(enabled);
}

void HSD_PadRumbleOffN(u8 no)
{
    BOOL enabled = OSDisableInterrupts();
    HSD_RumbleData* rumble = &padRumbleLists[no];
    rumble->direct_status = PAD_MOTOR_STOP;
    OSRestoreInterrupts(enabled);
}
