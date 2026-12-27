#ifdef AWL_HOST
#include "game/SaveGame.h"

extern "C" void CollectOrderBalance(s32 kind) {
    if (kind != 0 && kind != 1) return;
    LimitedValue<s32>& total = gSaveGame->money.amount;
    Money& balance = kind == 0 ? gSaveGame->field11A4C : gSaveGame->field11A30;
    total.Set(total.value + balance.amount.value);
    balance.amount.Set(0);
}
#else
#include "dolphin/types.h"
#include "game/Singleton.h"

namespace {
struct OrderBalance {
    s32 value;
    s32 maximum;
    s32 minimum;

    s32 Amount() const {
        return value;
    }

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else if (amount <= maximum - value) {
            value += amount;
        } else {
            value = maximum;
        }
    }

    void Reset() {
        value = 0;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }
};
} // namespace

struct AccountBalances {
    u8 prefix[0x11A18];
    OrderBalance total;
    u8 reserved24[0x10];
    OrderBalance first;
    u8 reserved40[0x10];
    OrderBalance second;
};

extern "C" {
extern AccountBalances* gSaveGame;

void CollectOrderBalance(s32 kind) {
    AccountBalances* save = Singleton<AccountBalances, &gSaveGame>::Instance();
    switch (kind) {
    case 0:
        save->total.Add(save->second.Amount());
        save->second.Reset();
        break;
    case 1:
        save->total.Add(save->first.Amount());
        save->first.Reset();
        break;
    }
}
}
#endif
