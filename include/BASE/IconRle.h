#ifndef HOMM2_BASE_ICONRLE_H
#define HOMM2_BASE_ICONRLE_H

#include <Domains.h>

typedef enum IconRleCommandConstant {
    ICON_RLE_COMMAND_RUN_MASK         = 0x3f,
    ICON_RLE_COMMAND_SOLID_FLAG       = 0x40,
    ICON_RLE_LONG_SOLID_COMMAND       = 0xc1,
    ICON_RLE_DIM_SHORT_COUNT_MASK     = 0x03,
    ICON_RLE_DIM_LEVEL_MASK           = 0x3c,
    ICON_RLE_DIM_LEVEL_SHIFT          = 2,
    ICON_RLE_DIM_APPLY_FLAG           = 0x40,
    ICON_RLE_DIM_RECOLOR_FLAG         = 0x80,
    ICON_RLE_DIM_PALETTE_LEVEL_STRIDE = 0x40
} IconRleCommandConstant;


#define ICON_FITS_CLIP(left, top, width, height, clipX, clipY, clipW, clipH) \
    ((left) >= (clipX) && (left) + (width) <= (clipX) + (clipW) \
     && (top) >= (clipY) && (top) + (height) <= (clipY) + (clipH))

// Whether a mirrored sprite draws a solid, shadow or mask run in a clipped row.
inline bool MirroredRunDrawn(i32 left, i32 right, i32 clipLeft, i32 clipRight) {
#if HOMM2_FIX_BUGS
    return left <= clipRight && right >= clipLeft;
#else
    // The original leaves out a run that crosses an edge of the clip rectangle.
    return left >= clipLeft && right <= clipRight;
#endif
}

inline u8 ReadIconRleByte(u8*& cursor) {
    cursor++;
    return cursor[-1];
}

#endif
