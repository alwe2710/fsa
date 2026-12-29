#include "game/GameAudio.h"
#include "game/save_data_803B8C74.h"
#include "game/GameState.h"
#include "game/GameGlobals.h"
#include "JSystem/ResTIMG.h"
#include "dolphin/card.h"
#include "dolphin/os.h"
#include "stdio.h"
#include "string.h"

// The memory card save file's images: fn_803BAE68 / fn_803BAEF4 read them with
// CARDRead, fn_803BBF08 builds and writes them with CARDWrite (0x2000-byte
// card sectors; card DMA buffers are 32-byte aligned).

struct SaveSector_803BACF8 {
    /* 0x0000 */ u16 mHeader;
    /* 0x0002 */ u8 field_0x2;
    /* 0x0003 */ u8 field_0x3;
    /* 0x0004 */ u8 field_0x4;
    /* 0x0005 */ u8 pad_0x5[5];
    /* 0x000A */ u8 mData[0x258]; // the three SaveFile_803B950C
    /* 0x0262 */ u8 mBodies[0x1D4C];
    /* 0x1FAE */ u8 pad_0x1FAE[0x4E];
    /* 0x1FFC */ u32 mChecksum;

    SaveFile_803B950C* getFiles() { return (SaveFile_803B950C*)mData; }

    u32 calcChecksum() const {
        const u16* halfwords = (const u16*)this;
        u32 sum = 0;
        u16 inv = 0;
        for (u32 i = 0; i < 0x1FFC; i += 2) {
            sum += *halfwords;
            inv += ~*halfwords;
            halfwords++;
        }
        return (sum << 16) | inv;
    }
};

// The two save images (card offsets 0x2000 and 0x4000; fn_803BAE68 reads the second
// when the first fails). fn_803BBF08 copies the save data to +0xA and the bodies
// (lbl_805242C0 / lbl_80526020) to +0x262 of each.
SaveSector_803BACF8 lbl_8051E2C0 ATTRIBUTE_ALIGN(32);
SaveSector_803BACF8 lbl_805202C0 ATTRIBUTE_ALIGN(32);
// The card file's first sector (card offset 0): fn_803BBF08 copies two resources that
// getMain2DResource_804030C4 returns to +0x0 and +0xE00 and writes it.
u8 lbl_805222C0[0x2000] ATTRIBUTE_ALIGN(32);
// The three save-file bodies of each image (memset / memcpy of 0x1D4C = 3 * 0x9C4).
SaveFileBody_803B950C lbl_805242C0[3] ATTRIBUTE_ALIGN(32);
SaveFileBody_803B950C lbl_80526020[3] ATTRIBUTE_ALIGN(32);

static inline bool isCardStatusValid(CARDFileInfo* file) {
    CARDStat stat;
    CARDGetStatus(lbl_8051C1A0.getField_0x1ff4(), file->fileNo, &stat);
    if (stat.iconAddr != 0 || stat.commentAddr != 0x1C00 ||
    CARDGetBannerFormat(&stat) != CARD_STAT_BANNER_C8 ||
        CARDGetIconAnim(&stat) != CARD_STAT_ANIM_LOOP ||
        CARDGetIconFormat(&stat, 0) != CARD_STAT_ICON_C8 ||
        CARDGetIconFormat(&stat, 1) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 2) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 3) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 4) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 5) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 6) != CARD_STAT_ICON_NONE ||
        CARDGetIconFormat(&stat, 7) != CARD_STAT_ICON_NONE ||
        CARDGetIconSpeed(&stat, 0) != CARD_STAT_SPEED_SLOW ||
        CARDGetIconSpeed(&stat, 1) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 2) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 3) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 4) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 5) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 6) != CARD_STAT_SPEED_END ||
        CARDGetIconSpeed(&stat, 7) != CARD_STAT_SPEED_END) {
        return false;
    }
    return true;
}

// FIXME: 94.17 %, missing/extra; behaviour near.
s32 fn_803BBF08(CARDFileInfo* file, void* src, void* bodySrc, u32 size, u32 bodySize) {
    snprintf((char*)(lbl_805222C0 + 0x1C00), 0x20, "Four Swords Adventures");
    OSCalendarTime cal;
    OSTicksToCalendarTime(OSGetTime(), &cal);
    snprintf((char*)(lbl_805222C0 + 0x1C20), 0x20, "%d/%d Save Data", cal.mon + 1, cal.mday);

    const ResTIMG* banner = (const ResTIMG*)getMain2DResource_804030C4('TIMG', "kk_diskbanner_01.bti");
    const ResTIMG* icon = (const ResTIMG*)getMain2DResource_804030C4('TIMG', "kk_ipl_icon_01.bti");
    memcpy(lbl_805222C0, (const u8*)banner + banner->mImageDataOffset, (banner->mPaletteEntryCount << 1) + 0xC00);
    memcpy(lbl_805222C0 + 0xE00, (const u8*)icon + icon->mImageDataOffset, (icon->mPaletteEntryCount << 1) + 0x400);

    s32 res = CARDWrite(file, lbl_805222C0, 0x2000, 0);
    if (res != 0) {
        return res;
    }

    if (!isCardStatusValid(file)) {
        memset(&lbl_8051E2C0, 0, 0x2000);
        res = CARDWrite(file, &lbl_8051E2C0, 0x2000, 0x2000);
        if (res != 0) {
            return res;
        }
        res = CARDWrite(file, &lbl_8051E2C0, 0x2000, 0x4000);
        if (res != 0) {
            return res;
        }
        memset(lbl_805242C0, 0, 0x1D4C);
        memset(lbl_80526020, 0, 0x1D4C);
    }

    SaveSector_803BACF8* const img1 = &lbl_8051E2C0;
    SaveSector_803BACF8* const img2 = &lbl_805202C0;
    img1->mHeader = 0;
    img2->mHeader = 0;
    memcpy(img1->mData, src, size);
    memcpy(img2->mData, src, size);
    memcpy(img1->mBodies, lbl_805242C0, 0x1D4C);
    memcpy(img2->mBodies, lbl_80526020, 0x1D4C);
    img2->field_0x2 = lbl_80529DEC.getSoundMode();
    img1->field_0x2 = lbl_80529DEC.getSoundMode();
    img2->field_0x3 = lbl_80529DEC.field_0x244;
    img1->field_0x3 = lbl_80529DEC.field_0x244;
    img2->field_0x4 = lbl_80529DEC.getField_0x246();
    img1->field_0x4 = lbl_80529DEC.getField_0x246();

    u32 chk1 = img1->calcChecksum();
    img1->mChecksum = chk1;
    u32 chk2 = img2->calcChecksum();
    img2->mChecksum = chk2;

    res = CARDWrite(file, &lbl_8051E2C0, 0x2000, 0x2000);
    if (res != 0) {
        return res;
    }
    res = CARDRead(file, &lbl_8051E2C0, 0x2000, 0x2000);
    if (res != 0) {
        return res;
    }
    if (chk1 != lbl_8051E2C0.calcChecksum()) {
        return res;
    }

    res = CARDWrite(file, &lbl_805202C0, 0x2000, 0x4000);
    if (res != 0) {
        return res;
    }
    res = CARDRead(file, &lbl_805202C0, 0x2000, 0x4000);
    if (res != 0) {
        return res;
    }
    if (chk2 != lbl_805202C0.calcChecksum()) {
        return res;
    }

    CARDStat stat;
    CARDGetStatus(lbl_8051C1A0.field_0x1ff4, file->fileNo, &stat);
    CARDSetBannerFormat(&stat, CARD_STAT_BANNER_C8);
    CARDSetIconAnim(&stat, CARD_STAT_ANIM_LOOP);
    CARDSetIconFormat(&stat, 0, CARD_STAT_ICON_C8);
    CARDSetIconFormat(&stat, 1, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 2, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 3, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 4, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 5, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 6, CARD_STAT_ICON_NONE);
    CARDSetIconFormat(&stat, 7, CARD_STAT_ICON_NONE);
    CARDSetIconSpeed(&stat, 0, CARD_STAT_SPEED_SLOW);
    CARDSetIconSpeed(&stat, 1, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 2, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 3, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 4, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 5, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 6, CARD_STAT_SPEED_END);
    CARDSetIconSpeed(&stat, 7, CARD_STAT_SPEED_END);
    CARDSetIconAddress(&stat, 0);
    CARDSetCommentAddress(&stat, 0x1C00);
    CARDSetStatus(lbl_8051C1A0.field_0x1ff4, file->fileNo, &stat);
    return res;
}


// Reads both save images, repairs each file of the first from the second (or
// clears it) when its checksum fails, writes the images back when it took a copy,
// clamps every file's counters, and hands the save data and bodies out.
// FIXME: 94.15 %, missing/extra; behaviour near.
s32 fn_803BAEF4(CARDFileInfo* file, void* dst, void* bodyDst, u32 size, u32 bodySize) {
    SaveSector_803BACF8* img1 = &lbl_8051E2C0;
    SaveSector_803BACF8* img2 = &lbl_805202C0;
    s32 needWrite = 0;

    s32 res = CARDRead(file, img1, 0x2000, 0x2000);
    if (res != 0) {
        return res;
    }
    s32 ok1_0 = isSaveChecksumValid_803BADAC(&img1->getFiles()[0]);
    s32 ok1_1 = isSaveChecksumValid_803BADAC(&img1->getFiles()[1]);
    s32 ok1_2 = isSaveChecksumValid_803BADAC(&img1->getFiles()[2]);

    res = CARDRead(file, img2, 0x2000, 0x4000);
    if (res != 0) {
        return res;
    }
    s32 ok2_0 = isSaveChecksumValid_803BADAC(&img2->getFiles()[0]);
    s32 ok2_1 = isSaveChecksumValid_803BADAC(&img2->getFiles()[1]);
    s32 ok2_2 = isSaveChecksumValid_803BADAC(&img2->getFiles()[2]);

    if (!ok1_0) {
        u32 sum = 0;
        const u8* bytes = &img1->mData[0 * sizeof(SaveFile_803B950C)];
        for (int i = 0; i < 0xC8; i++, bytes++) {
            sum += *bytes;
        }
        if (sum == 0) {
            lbl_8050EC80.fn_803B933C(img1->getFiles(), 0);
            writeSaveChecksum_803BACF8(img1->getFiles(), 0);
            isSaveChecksumValid_803BADAC(&img1->getFiles()[0]);
        } else if (ok2_0) {
            memcpy(&img1->getFiles()[0], &img2->getFiles()[0], sizeof(SaveFile_803B950C));
            needWrite = 1;
        }
    } else {
        memcpy(&img2->getFiles()[0], &img1->getFiles()[0], sizeof(SaveFile_803B950C));
    }

    if (!ok1_1) {
        u32 sum = 0;
        const u8* bytes = &img1->mData[1 * sizeof(SaveFile_803B950C)];
        for (int i = 0; i < 0xC8; i++, bytes++) {
            sum += *bytes;
        }
        if (sum == 0) {
            lbl_8050EC80.fn_803B933C(img1->getFiles(), 1);
            writeSaveChecksum_803BACF8(img1->getFiles(), 1);
            isSaveChecksumValid_803BADAC(&img1->getFiles()[1]);
        } else if (ok2_1) {
            memcpy(&img1->getFiles()[1], &img2->getFiles()[1], sizeof(SaveFile_803B950C));
            needWrite = 1;
        }
    } else {
        memcpy(&img2->getFiles()[1], &img1->getFiles()[1], sizeof(SaveFile_803B950C));
    }

    if (!ok1_2) {
        u32 sum = 0;
        const u8* bytes = &img1->mData[2 * sizeof(SaveFile_803B950C)];
        for (int i = 0; i < 0xC8; i++, bytes++) {
            sum += *bytes;
        }
        if (sum == 0) {
            lbl_8050EC80.fn_803B933C(img1->getFiles(), 2);
            writeSaveChecksum_803BACF8(img1->getFiles(), 2);
            isSaveChecksumValid_803BADAC(&img1->getFiles()[2]);
        } else if (ok2_2) {
            memcpy(&img1->getFiles()[2], &img2->getFiles()[2], sizeof(SaveFile_803B950C));
            needWrite = 1;
        }
    } else {
        memcpy(&img2->getFiles()[2], &img1->getFiles()[2], sizeof(SaveFile_803B950C));
    }

    if (!isCardStatusValid(file)) {
        return CARD_RESULT_FATAL_ERROR;
    }

    if (needWrite) {
        res = CARDWrite(file, img1, 0x2000, 0x2000);
        if (res != 0) {
            return res;
        }
        res = CARDWrite(file, img1, 0x2000, 0x4000);
        if (res != 0) {
            return res;
        }
    }

    for (int i = 0; i < 3; i++) {
        SaveFile_803B950C* f = (SaveFile_803B950C*)&img1->mData[i * sizeof(SaveFile_803B950C)];
        u8 locked = 0;
        u8 dirty = 0;
        if (f->field_0x65 & 1) {
            if (!(f->field_0x65 & 2)) {
                f->field_0x14[0] = 0;
                locked = 1;
                dirty = 1;
                f->field_0x14[1] = 0;
                f->field_0x58 = 0;
                f->field_0x59 = 50;
                f->field_0x66 = 0;
                f->field_0x67 = 0;
            }
        } else {
            f->field_0x65 = 0;
            locked = 1;
            f->field_0x14[0] = 0;
            f->field_0x14[1] = 0;
            f->field_0x58 = 0;
            f->field_0x59 = 50;
            f->field_0x66 = 0;
            f->field_0x67 = 0;
        }

        for (int stage = 0; stage < 8; stage++) {
            u8 newlyLocked = 0;
            for (int sub = 0; sub < 4; sub++) {
                if ((stage < 7 && sub == 2) || (stage == 7 && sub == 1)) {
                    f->mFlags |= 1 << (stage * 4 + sub);
                } else if (f->mFlags & (1 << (stage * 4 + sub))) {
                    if (locked == 1) {
                        f->mFlags &= ~(1 << (stage * 4 + sub));
                        dirty = 1;
                    }
                } else if (!locked) {
                    locked = 1;
                    newlyLocked = 1;
                }
            }
            u8 bit = 1 << stage;
            if (f->field_0x5a[0] & bit) {
                if (stage < 7) {
                    if (!(f->mFlags & (1 << (stage * 4 + 1)))) {
                        f->field_0x5a[0] &= ~bit;
                        dirty = 1;
                    }
                } else if (!(f->mFlags & (1 << (stage * 4 + 2)))) {
                    f->field_0x5a[0] &= ~bit;
                    dirty = 1;
                }
            }
            if ((f->field_0x62[0] & bit) && locked == 1 && !newlyLocked) {
                f->field_0x62[0] &= ~bit;
                dirty = 1;
            }
        }

        if (f->field_0xc > 99999) {
            f->field_0xc = 0;
            dirty = 1;
        }
        if (f->field_0x10 > 99999) {
            f->field_0x10 = 99999;
            dirty = 1;
        }
        if (f->field_0x5a[1] > 1) {
            f->field_0x5a[1] = 0;
            dirty = 1;
        }
        if (f->field_0x66 > 99) {
            f->field_0x66 = 0;
            dirty = 1;
        }
        if (f->field_0x67 > 1) {
            f->field_0x67 = 1;
            dirty = 1;
        }
        if (f->field_0x59 > 119) {
            f->field_0x59 = 50;
            dirty = 1;
        }
        if (f->field_0x58 > 99) {
            f->field_0x58 = 0;
            dirty = 1;
        }
        for (int mode = 0; mode < 2; mode++) {
            if (f->field_0x14[mode] > 999) {
                f->field_0x14[mode] = 999;
                dirty = 1;
            }
            if (f->field_0x5c[mode] > 1) {
                if (mode == 0) {
                    f->field_0x5c[mode] = 1;
                } else {
                    f->field_0x5c[mode] = 0;
                }
                dirty = 1;
            }
            if (f->field_0x5e[mode] > 1) {
                f->field_0x5e[mode] = 0;
                dirty = 1;
            }
            if (f->field_0x68[mode] > 1) {
                f->field_0x68[mode] = 1;
                dirty = 1;
            }
        }
        for (int j = 0; j < 32; j++) {
            if (f->field_0x18[j] > 99999) {
                f->field_0x18[j] = 0;
                dirty = 1;
            }
        }
        if (dirty) {
            // The result is not used: an empty 0xC0-count loop is all that is left of it.
            isSaveChecksumValid_803BADAC(f);
        }
    }

    memcpy(dst, img1->mData, size);
    lbl_8051C1A0.field_0x2000 = img1->mHeader;

    u64 serial;
    CARDGetSerialNo(lbl_8051C1A0.getField_0x1ff4(), &serial);
    if (serial != lbl_8051C1A0.field_0x1ff8) {
        memcpy(lbl_805242C0, img1->mBodies, 0x1D4C);
        memcpy(lbl_80526020, img2->mBodies, 0x1D4C);
    }
    lbl_8051C1A0.field_0x1ff8 = serial;
    return 0;
}

// Reads the save image at card offset 0x2000, or at 0x4000 when that fails, into
// lbl_8051E2C0; on success keeps its bytes 3 and 4 in the game state. Returns the card result.
s32 fn_803BAE68(CARDFileInfo* file) {
    SaveSector_803BACF8* image = &lbl_8051E2C0;
    if (CARDRead(file, image, 0x2000, 0x2000) != 0) {
        s32 result = CARDRead(file, image, 0x2000, 0x4000);
        if (result != 0) {
            return result;
        }
    }
    lbl_80529DEC.field_0x244 = image->field_0x3;
    lbl_80529DEC.field_0x246 = image->field_0x4;
    return 0;
}

// True when the checksum words of the save file match its first 0xC0 bytes.
// FIXME: 94.36 %, regalloc-only; behaviour clean.
bool isSaveChecksumValid_803BADAC(SaveFile_803B950C* file) {
    u32 inverse = 0;
    u32 sum = 0;
    const u8* bytes = (const u8*)file; // byte view for the checksum
    for (int i = 0; i < 0xC0; i++, bytes++) {
        sum += *bytes;
        inverse += ~*bytes;
    }
    return ((sum ^ file->field_0xc0) | (inverse ^ file->field_0xc4)) == 0;
}

// Sums the bytes of a save file ahead of its checksum words, and their complements.
static inline void calcSaveChecksum(const u8* bytes, u32* sum, u32* inverse) {
    *inverse = 0;
    *sum = 0;
    for (int i = 0; i < 0xC0; i++, bytes++) {
        *sum += *bytes;
        *inverse += ~*bytes;
    }
}

// Writes the checksum words of files[file].
void writeSaveChecksum_803BACF8(SaveFile_803B950C* files, u8 file) {
    u32 inverse;
    u32 sum;
    SaveFile_803B950C* f = &files[file];
    calcSaveChecksum((const u8*)f, &sum, &inverse);
    f->field_0xc4 = inverse;
    f->field_0xc0 = sum;
}
