#include "game/Storage.h"
#include "game/Item.h"

extern const s32 AnimalSupplyIds[3];
extern const s32 FarmToolIds[8];

s32 Stock::CountItems() {
    s32 count = 0;
    for (s32 i = 0; i < Count; ++i) {
        s16 quantity = quantities[i];
        if (quantity > 0) {
            ++count;
        }
    }
    return count;
}

bool Stock::Read(s32* item, s32* quantity, u32 slot) {
    if (slot < Products) {
        *item = ProductId(slot);
    } else {
        *item = CropId(slot - Products);
    }
    s16 amount = quantities[slot];
    *quantity = amount;
    return true;
}

bool Stock::HasProducts() {
    for (u32 i = 0; i < Products; ++i) {
        s16 quantity = quantities[i];
        if (quantity > 0) {
            return true;
        }
    }
    return false;
}

bool Stock::HasCrops() {
    for (u32 i = Products; i < Products + Crops; ++i) {
        u16 quantity = quantities[i];
        if (quantity != 0) {
            return true;
        }
    }
    return false;
}

Stock& Stock::operator+=(Stock& other) {
    for (s32 i = 0; i < Count; ++i) {
        s32 quantity = quantities[i];
        s16 amount = other.quantities[i];
        quantity += amount;
        quantities[i] = quantity;
    }
    return *this;
}

Quantity Quantities::operator[](u32 index) {
    return Quantity(PackedArray::operator[](index));
}

AnimalSupplies& AnimalSupplies::Add(s32 slot, s32 amount) {
    s32 value = counts[slot] + amount;
    // Retail allows 100 through 127 and resets larger totals to 99.
    if (value > 127) {
        value = 99;
    }
    if (value < 0) {
        value = 0;
    }
    counts[slot] = value;
    return *this;
}

s32 AnimalSupplies::Quantity(s32 slot) const {
    return counts[slot];
}

s32 AnimalSupplies::Item(u32 slot) const {
    return AnimalSupplyId(slot);
}

s32 AnimalSupplies::Find(s32 item) const {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyId(i)) {
            return i;
        }
    }
    return -1;
}

bool AnimalSupplies::Empty() const {
    for (s32 i = 0; i < 3; ++i) {
        if (counts[i] > 0) {
            return false;
        }
    }
    return true;
}

bool AnimalSupplies::Depleted(s32 slot) const {
    return counts[slot] <= 0;
}

s32 AnimalSupplyId(u16 index) {
    if (index >= 3U) {
        return NoItem;
    }
    return AnimalSupplyIds[index];
}

s32 FarmToolId(u16 index) {
    if (index >= 8U) {
        return NoItem;
    }
    return FarmToolIds[index];
}

s32 FindAnimalSupply(s32 item) {
    for (s32 i = 0; i < 3; ++i) {
        if (item == AnimalSupplyIds[i]) {
            return i;
        }
    }
    return -1;
}

extern const s32 productIds[] = {
    7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    19, 20, 21, 22, 23, 24, 28, 29, 30, 1284, 1285, 1286,
    1288, 1289, 1290, 1291, 1292, 1294, 1295,
};

extern const s32 cropIds[] = {
    139, 140, 141, 142, 143, 144, 145, 146, 147, 148, 149, 150,
    151, 152, 153, 154, 155, 156, 157, 158, 159, 160, 161, 162,
    163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174,
    175, 176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186,
    187, 188, 189, 190, 191, 192, 193, 194, 195, 196, 197, 198,
    199, 200, 201, 202, 203, 204, 205, 206, 207, 208, 209, 210,
    256, 257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267,
    268, 269, 270, 271, 272, 273, 274, 275, 276, 277, 278, 279,
    280, 281, 282, 715, 716, 717, 718, 719, 720, 721, 722, 723,
    724, 725, 726, 727, 728, 729, 730, 731, 732, 733, 734, 735,
    736, 737, 738, 739, 740, 741, 742, 743, 744, 745, 746, 747,
    748, 749, 750, 751, 752, 753, 754, 755, 756, 757, 758, 759,
    760, 761, 762, 763, 764, 765, 766, 767, 768, 769, 770, 771,
    772, 773, 774, 775, 776, 777, 778, 779, 780, 781, 782, 783,
    784, 785, 786, 787, 788, 789, 790, 791, 792, 793, 794, 795,
    796, 797, 798, 799, 800, 801, 802, 803, 804, 805, 806, 807,
    808, 809, 810, 811, 812, 813, 814, 815, 816, 817, 818, 819,
    820, 821, 822, 823, 824, 825, 826, 827, 828, 829, 830, 831,
    832, 833, 834, 835, 836, 837, 838, 839, 840, 841, 842, 843,
    844, 845, 846, 847, 848, 849, 850, 851, 852, 853, 854, 855,
    856, 857, 858, 859, 860, 861, 862, 863, 864, 865, 866, 867,
    868, 869, 870, 871, 872, 873, 874, 875, 876, 877, 878, 879,
    880, 881, 882, 883, 884, 885, 886, 887, 888, 889, 890, 891,
    892, 893, 894, 895, 896, 897, 898, 899, 900, 901, 902, 903,
    904, 905, 906, 907, 908, 909, 910, 911, 912, 913, 914, 915,
    916, 917, 918, 919, 920, 921, 922, 923, 924, 925, 926, 927,
    928, 929, 930, 931, 932, 933, 934, 935, 936, 937, 938, 939,
    940, 941, 942, 943, 944, 945, 946, 947, 948, 949, 950, 951,
    952, 953, 954, 955, 956, 957, 958, 959, 960, 961, 962, 963,
    964, 965, 966, 967, 968, 969, 970, 971, 972, 973, 974, 975,
    976, 977, 978, 979, 980, 981, 982, 983, 984, 985, 986, 987,
    988, 989, 990, 991, 992, 993, 994, 995, 996, 997, 998, 999,
    1000, 1001, 1002, 1048, 1049, 1050, 1051, 1052, 1053, 1054, 1055, 1056,
    1057, 1058, 1059, 1060, 1061, 1062, 1063, 1064, 1065, 1066, 1067, 1068,
    1069, 1070, 1071, 1072, 1073, 1074,
};

s32 ProductId(u16 index) {
    return productIds[index];
}

s32 CropId(u16 index) {
    return cropIds[index];
}
