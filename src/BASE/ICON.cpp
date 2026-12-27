#include <H2/Ints.h>
#include <BASE/icon.h>
#include <BASE/IconDraw.h>
#include <BASE/resource.h>
#include <BASE/resourceManager.h>
#include <BASE/Misc.h>
#include <BASE/Icon2b.h>
#include <BASE/Iconf2b.h>
#include <BASE/Icond2b.h>
#include <BASE/Icondf2b.h>
#include <BASE/Iconm2b.h>
#include <BASE/Iconmf2b.h>
#include <BASE/icon2bc.h>
#include <BASE/iconf2bc.h>
#include <BASE/icon2by.h>
#include <BASE/iconf2by.h>
#include <BASE/heroWindowManager.h>
#include <SOURCE/KB.h>
#include <SOURCE/X_GLOBAL.h>
#include <BASE/display.h>

enum class IconColorTableMode : i32 {
    COLOR_TABLE_SKIP_SHADOWS  = 0,
    COLOR_TABLE_DRAW_SHADOWS = 1
};
using enum IconColorTableMode;

typedef enum IconDrawExtentConstant {
    DRAW_COMBAT_HEIGHT = 444
} IconDrawExtentConstant;

icon::icon(u32l id) : resource(RESOURCE_CATEGORY_ICON, id, RESOURCE_REFERENCE_INITIAL, NULL) {
    gpResourceManager->PointToFile(id);
    m_frameCount = gpResourceManager->ReadWord();
    u32 length = gpResourceManager->ReadLong();
    m_data = static_cast<u8*>(H2_ALLOC(length));
    gpResourceManager->ReadBlock(m_data, length);
}

 icon::~icon() {
    H2_FREE(m_data);
}

void icon::DrawToBuffer(
    i32 x, i32 y, i32 frame, IconDrawOrientation orientation
) {
    if (orientation == ICON_DRAW_NORMAL) {
        IconToBitmap(
            this,
            gpWindowManager->m_screen,
            x,
            y,
            frame,
            ICON_DRAW_NO_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            LOGICAL_SCREEN_HEIGHT,
            0
        );
        return;
    }
    FlipIconToBitmap(
        this,
        gpWindowManager->m_screen,
        x,
        y,
        frame,
        ICON_DRAW_NO_CLIP,
        0,
        0,
        LOGICAL_SCREEN_WIDTH,
        LOGICAL_SCREEN_HEIGHT,
        0
    );
}

IconDrawResult icon::CombatClipDrawToBuffer(
    i32 x,
    i32 y,
    i32 frame,
    struct SLimitData* limits,
    IconDrawOrientation orientation,
    i32 outlineColor,
    u8* colorTable,
    i8* shear
) {
    if (gbComputeExtent != false) {
        if (orientation != ICON_DRAW_NORMAL) {
            limits->right = x - reinterpret_cast<IconEntry*>(m_data)[frame].x;
            limits->left = limits->right - reinterpret_cast<IconEntry*>(m_data)[frame].w + 1;
            limits->top = y + reinterpret_cast<IconEntry*>(m_data)[frame].y;
            limits->bottom = limits->top + reinterpret_cast<IconEntry*>(m_data)[frame].h - 1;
        } else {
            limits->left = x + reinterpret_cast<IconEntry*>(m_data)[frame].x;
            limits->right = limits->left + reinterpret_cast<IconEntry*>(m_data)[frame].w - 1;
            limits->top = y + reinterpret_cast<IconEntry*>(m_data)[frame].y;
            limits->bottom = limits->top + reinterpret_cast<IconEntry*>(m_data)[frame].h - 1;
        }
        if (gbSaveBiggestExtent != false) {
            if (limits->left < giMinExtentX)
                giMinExtentX = limits->left;
            if (limits->top < giMinExtentY)
                giMinExtentY = limits->top;
            if (limits->right > giMaxExtentX)
                giMaxExtentX = limits->right;
            if (limits->bottom > giMaxExtentY)
                giMaxExtentY = limits->bottom;
        }
        if (gbReturnAfterComputeExtent != false)
            return ICON_DRAW_SKIPPED;
    }

    if (gbLimitToExtent != false
        && (gbCurrArmyDrawn == false || limits->left > giMaxExtentX || limits->right < giMinExtentX
            || limits->top > giMaxExtentY || limits->bottom < giMinExtentY))
        return ICON_DRAW_SKIPPED;

    i32 clipX = 0;
    i32 clipY = 0;
    i32 clipW = LOGICAL_SCREEN_WIDTH;
    i32 clipH = DRAW_COMBAT_HEIGHT;
#if HOMM2_FIX_BUGS
    // DrawFrame restores only this rectangle. The original draws distorted and
    // recoloured sprites past it, so their shadows pile up there.
    if (gbLimitToExtent != false) {
        clipX = giMinExtentX;
        clipY = giMinExtentY;
        clipW = giMaxExtentX - giMinExtentX + 1;
        clipH = giMaxExtentY - giMinExtentY + 1;
    }
#endif

    if (shear != NULL) {
        if (orientation == ICON_DRAW_NORMAL)
            IconToBitmapYModify(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                clipX,
                clipY,
                clipW,
                clipH,
                outlineColor,
                shear
            );
        else
            FlipIconToBitmapYModify(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                clipX,
                clipY,
                clipW,
                clipH,
                outlineColor,
                shear
            );
    } else if (colorTable != NULL) {
        if (orientation == ICON_DRAW_NORMAL)
            IconToBitmapColorTable(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                clipX,
                clipY,
                clipW,
                clipH,
                outlineColor,
                colorTable,
                H2EnumIndex(COLOR_TABLE_DRAW_SHADOWS)
            );
        else
            FlipIconToBitmapColorTable(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                clipX,
                clipY,
                clipW,
                clipH,
                outlineColor,
                colorTable
            );
    } else if (gbLimitToExtent != false) {
        if (orientation == ICON_DRAW_NORMAL)
            IconToBitmap(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                giMinExtentX,
                giMinExtentY,
                giMaxExtentX - giMinExtentX + 1,
                giMaxExtentY - giMinExtentY + 1,
                outlineColor
            );
        else
            FlipIconToBitmap(
                this,
                gpWindowManager->m_screen,
                x,
                y,
                frame,
                ICON_DRAW_CLIP,
                giMinExtentX,
                giMinExtentY,
                giMaxExtentX - giMinExtentX + 1,
                giMaxExtentY - giMinExtentY + 1,
                outlineColor
            );
    } else if (orientation == ICON_DRAW_NORMAL) {
        IconToBitmap(
            this,
            gpWindowManager->m_screen,
            x,
            y,
            frame,
            ICON_DRAW_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            DRAW_COMBAT_HEIGHT,
            outlineColor
        );
    } else {
        FlipIconToBitmap(
            this,
            gpWindowManager->m_screen,
            x,
            y,
            frame,
            ICON_DRAW_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            DRAW_COMBAT_HEIGHT,
            outlineColor
        );
    }
    return ICON_DRAW_COMPLETED;
}

void icon::ClipFillToBuffer(
    i32 x,
    i32 y,
    i32 frame,
    i32 color,
    IconDrawOrientation orientation [[maybe_unused]],
    i32 clipX,
    i32 clipY,
    i32 clipW,
    i32 clipH
) {
    MonoIconToBitmap(
        this,
        gpWindowManager->m_screen,
        x,
        y,
        frame,
        color,
        ICON_DRAW_CLIP,
        clipX,
        clipY,
        clipW,
        clipH
    );
}

void icon::FillToBuffer(
    i32 x,
    i32 y,
    i32 frame,
    i32 color,
    IconDrawOrientation orientation,
    struct SLimitData* limits
) {
    if (orientation != ICON_DRAW_NORMAL) {
        FlipMonoIconToBitmap(
            this,
            gpWindowManager->m_screen,
            x,
            y,
            frame,
            color,
            ICON_DRAW_NO_CLIP,
            0,
            0,
            0,
            0
        );
        return;
    }
    if (gbLimitToExtent != false && limits != NULL) {
        limits->left = x + reinterpret_cast<IconEntry*>(m_data)[frame].x;
        limits->right = limits->left + reinterpret_cast<IconEntry*>(m_data)[frame].w - 1;
        limits->top = y + reinterpret_cast<IconEntry*>(m_data)[frame].y;
        limits->bottom = limits->top + reinterpret_cast<IconEntry*>(m_data)[frame].h - 1;
        if (gbCurrArmyDrawn == false || limits->left > giMaxExtentX || limits->right < giMinExtentX
            || limits->top > giMaxExtentY || limits->bottom < giMinExtentY)
            return;
    }
    MonoIconToBitmap(
        this,
        gpWindowManager->m_screen,
        x,
        y,
        frame,
        color,
        ICON_DRAW_NO_CLIP,
        0,
        0,
        0,
        0
    );
}

void icon::DimToBuffer(
    i32 x, i32 y, i32 frame, IconDrawOrientation orientation
) {
    if (orientation == ICON_DRAW_NORMAL) {
        DimIconToBitmap(
            this,
            gpWindowManager->m_screen,
            x,
            y,
            frame,
            0,
            ICON_DRAW_NO_CLIP,
            0,
            0,
            0,
            0
        );
        return;
    }
    FlipDimIconToBitmap(
        this,
        gpWindowManager->m_screen,
        x,
        y,
        frame,
        0,
        ICON_DRAW_NO_CLIP,
        0,
        0,
        0,
        0
    );
}
