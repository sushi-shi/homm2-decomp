#include <H2/Ints.h>
#include <string.h>
#include <BASE/font.h>
#include <BASE/resourceManager.h>
#include <BASE/icon.h>
#include <BASE/IconEntry.h>
#include <BASE/Icon2b.h>
#include <BASE/icon2bc.h>
#include <BASE/heroWindowManager.h>
#include <BASE/Misc.h>
#include <SOURCE/KB.h>
#include <BASE/display.h>

typedef enum FontConstant {
    LARGE_FONT_HEIGHT_THRESHOLD = 14,
    CENTER_DIVISOR              = 2,
    WRAP_HEIGHT_LINE_COUNT      = 2
} FontConstant;

font::font(u32l id) : resource(RESOURCE_CATEGORY_FONT, id, RESOURCE_REFERENCE_INITIAL, NULL) {
    char name[RESOURCE_MANAGER_READ13_BYTES];
    gpResourceManager->PointToFile(id);
    m_height = gpResourceManager->ReadWord();
    i32 glyphOffsetY [[maybe_unused]] = gpResourceManager->ReadWord();
    if (m_height >= LARGE_FONT_HEIGHT_THRESHOLD)
        m_isLarge = true;
    else
        m_isLarge = false;
    gpResourceManager->Read13(name);
    gbLoadingMonoIcon = true;
    m_glyphIcon = gpResourceManager->GetIcon(name);
    gbLoadingMonoIcon = false;
}

font::~font() {
    gpResourceManager->Dispose(m_glyphIcon);
}


i32 RemapCyrillicCharacter(i32 character) {
    if (character == CP1251_CAPITAL_IO)
        return FONT_CODE_CAPITAL_IO;
    if (character == CP1251_SMALL_IO)
        return FONT_CODE_SMALL_IO;
    if (character < CP1251_CAPITAL_A)
        return FONT_CODE_SMALL_A;
    if (character < CP1251_SMALL_A)
        return character - FONT_CODE_CAPITAL_SHIFT;
    return character - FONT_CODE_SMALL_SHIFT;
}

void font::DrawStringExecute(
    const char* text,
    i32 x,
    i32 y,
    FontDrawMode mode,
    i32 clipX,
    i32 clipY,
    i32 clipW,
    i32 clipH
) {
    i32 character = 0;
    i32 position = x;
    i32 i = 0;
    while (text[i] != 0) {
        character = static_cast<u8>(text[i]);
        if (character == FONT_SPACER_CHAR) {
            position += GetCharacterWidth(character);
            goto next;
        }
        if (character == '{') {
            m_highlight = true;
            goto next;
        }
        if (character == '}') {
            m_highlight = false;
            goto next;
        }


        if (character < ' '
            || (character > CP1251_ASCII_LAST && character < CP1251_CAPITAL_A
                && character != CP1251_SMALL_IO && character != CP1251_CAPITAL_IO)) {
            character = FONT_CODE_UNPRINTABLE;
        } else if (character > CP1251_ASCII_LAST) {
            character = RemapCyrillicCharacter(character);
        }
        character -= ' ';
        if (character != 0) {
            if (mode == FONT_DRAW_DEFAULT && m_highlight == false)
                IconToBitmap(
                    m_glyphIcon,
                    gpWindowManager->m_screen,
                    position,
                    y,
                    character,
                    ICON_DRAW_CLIP,
                    clipX,
                    clipY,
                    clipW,
                    clipH,
                    0
                );
            else if (mode == FONT_DRAW_YELLOW
                     || (mode == FONT_DRAW_DEFAULT && m_highlight != false))
                IconToBitmapColorTable(
                    m_glyphIcon,
                    gpWindowManager->m_screen,
                    position,
                    y,
                    character,
                    ICON_DRAW_CLIP,
                    clipX,
                    clipY,
                    clipW,
                    clipH,
                    0,
                    gColorTableYellow,
                    1
                );
            else if (mode == FONT_DRAW_SCENARIO_WIN)
                IconToBitmapColorTable(
                    m_glyphIcon,
                    gpWindowManager->m_screen,
                    position,
                    y,
                    character,
                    ICON_DRAW_CLIP,
                    clipX,
                    clipY,
                    clipW,
                    clipH,
                    0,
                    gColorTableScenWin,
                    0
                );
            else
                IconToBitmapColorTable(
                    m_glyphIcon,
                    gpWindowManager->m_screen,
                    position,
                    y,
                    character,
                    ICON_DRAW_CLIP,
                    clipX,
                    clipY,
                    clipW,
                    clipH,
                    0,
                    gColorTableDarkGray,
                    1
                );
        }
        position += GetCharacterWidth(text[i]);
    next:
        i++;
    }
}

void font::DrawString(const char* text, i32 x, i32 y, FontDrawMode mode) {
    m_highlight = false;
    DrawStringExecute(text, x, y, mode, 0, 0, LOGICAL_SCREEN_WIDTH, LOGICAL_SCREEN_HEIGHT);
}

i32 font::GetCharacterWidth(u8 character) {
    i32 code = character;
    if (code == '{' || code == '}') {
        return 0;
    }
    if (code == ' ')
        code = 'i';
    if (code == '.')
        code = '_';
    if (code < ' '
        || (code > CP1251_ASCII_LAST && code < CP1251_CAPITAL_A
            && code != CP1251_SMALL_IO && code != CP1251_CAPITAL_IO)) {
        code = FONT_CODE_UNPRINTABLE;
    } else if (code > CP1251_ASCII_LAST) {
        code = RemapCyrillicCharacter(code);
    }
    code -= ' ';
    return reinterpret_cast<struct IconEntry*>(m_glyphIcon->m_data)[code].w + m_isLarge;
}


static inline bool IsVowel(u8 c) {
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u' || c == 'y'
        || c == CP1251_SMALL_A || c == CP1251_SMALL_IE || c == CP1251_SMALL_IO
        || c == CP1251_SMALL_I || c == CP1251_SMALL_O || c == CP1251_SMALL_U
        || c == CP1251_SMALL_YERU || c == CP1251_SMALL_E || c == CP1251_SMALL_YU
        || c == CP1251_SMALL_YA
        || c == 'A' || c == 'E' || c == 'I' || c == 'O' || c == 'U' || c == 'Y'
        || c == CP1251_CAPITAL_A || c == CP1251_CAPITAL_IE || c == CP1251_CAPITAL_IO
        || c == CP1251_CAPITAL_I || c == CP1251_CAPITAL_O || c == CP1251_CAPITAL_U
        || c == CP1251_CAPITAL_YERU || c == CP1251_CAPITAL_E || c == CP1251_CAPITAL_YU
        || c == CP1251_CAPITAL_YA;
}

static inline bool IsHyphen(u8 c) {
    return c == '-';
}

void font::ExtractLine(
    const char* text,
    char* line,
    i32* position,
    i32 maxWidth,
    i32* lineWidth,
    u8 lastLine
) {
    i32 width = 0;
    i32 curPosition = *position;
    i32 wStart = *position;
    i32 savedWidth;
    i32 lastEnd;
    i32 lastWidth;

    if (lastLine != 0) {
        while (text[curPosition] != '\n' && text[curPosition] != 0) {
            width += GetCharacterWidth(text[curPosition]);
            line[curPosition - *position] = text[curPosition];
            curPosition++;
        }
        if (text[curPosition] == '\n') {
            line[curPosition - *position] = 0;
            *position = curPosition + 1;
            *lineWidth = width;
            return;
        }
        if (text[curPosition] == 0) {
            line[curPosition - *position] = 0;
            *position = curPosition;
            *lineWidth = width;
            return;
        }
    }

    while (1) {
        wStart = curPosition;
        savedWidth = width;
        while (text[curPosition] != ' ' && text[curPosition] != '\n' && text[curPosition] != 0) {
            width += GetCharacterWidth(text[curPosition]);
            line[curPosition - *position] = text[curPosition];
            curPosition++;
        }
        if (width > maxWidth) {
            if (wStart != *position) {
                if (line[wStart - *position - 1] == ' ')
                    *lineWidth = savedWidth - GetCharacterWidth(' ');
                else
                    *lineWidth = savedWidth;
                line[wStart - *position - 1] = 0;
                *position = wStart;
                return;
            }
            lastEnd = curPosition;
            lastWidth = width;
            curPosition = curPosition - 2;
            while (width >= maxWidth
                   || (curPosition > wStart + 1
                       && !IsVowel(text[curPosition])
                       && !((!IsVowel(text[curPosition + 1]) && text[curPosition] == text[curPosition + 1])
                            || IsHyphen(text[curPosition])))) {
                width -= GetCharacterWidth(text[curPosition]);
                curPosition--;
            }
            if (curPosition <= wStart + 1) {
                line[lastEnd - *position] = 0;
                *position = lastEnd + 1;
                *lineWidth = lastWidth;
                return;
            }
            if (IsVowel(text[curPosition])) {
                line[curPosition - *position + 1] = '-';
                line[curPosition - *position + 2] = 0;
                *lineWidth = width;
                *position = curPosition + 1;
                return;
            }
            if (IsHyphen(text[curPosition])) {
                line[curPosition - *position + 1] = 0;
                *lineWidth = width;
                *position = curPosition + 1;
                return;
            }
            if (!IsVowel(text[curPosition])) {
                if (!IsVowel(text[curPosition + 1]) && text[curPosition] == text[curPosition + 1]) {
                    line[curPosition - *position + 1] = '-';
                    line[curPosition - *position + 2] = 0;
                    *lineWidth = width;
                    *position = curPosition + 1;
                    return;
                }
            }
        } else {
            if (text[curPosition] == '\n') {
                line[curPosition - *position] = 0;
                *position = curPosition + 1;
                *lineWidth = width;
                return;
            }
            if (text[curPosition] == ' ') {
                line[curPosition - *position] = ' ';
                width += GetCharacterWidth(' ');
                curPosition++;
            }
            if (text[curPosition] == 0) {
                line[curPosition - *position] = 0;
                *position = curPosition;
                *lineWidth = width;
                return;
            }
        }
    }
}

void font::DrawBoundedString(
    const char* text,
    i32 x,
    i32 y,
    i32 width,
    i32 height,
    FontDrawMode mode,
    FontAlignment align,
    const SLimitData* clip
) {
    i32 clipX = x;
    i32 clipY = y;
    i32 clipWidth = width;
    i32 clipHeight = height;
    if (clip != NULL) {
        const i32 right = clip->right < x + width - 1 ? clip->right : x + width - 1;
        const i32 bottom = clip->bottom < y + height - 1 ? clip->bottom : y + height - 1;
        clipX = clip->left > x ? clip->left : x;
        clipY = clip->top > y ? clip->top : y;
        clipWidth = right - clipX + 1;
        clipHeight = bottom - clipY + 1;
        if (clipWidth <= 0 || clipHeight <= 0)
            return;
    }

    i32 length = strlen(text);
    char blank [[maybe_unused]] = ' ';
    i32 lastPosition [[maybe_unused]];
    i32 xPosition = 0;
    i32 yPosition = 0;
    i32 position = 0;
    i32 spaceWidth [[maybe_unused]] = 0;
    i32 wordWidth [[maybe_unused]] = 0;
    i32 lineWidth = 0;
    i32 prevPosition [[maybe_unused]] = 0;
    char* line = static_cast<char*>(H2_ALLOC(strlen(text) + 1));
    strcpy(line, text);
    FontDrawMode drawMode = mode;
    if ((H2EnumIndex((align) & (FONT_ALIGN_VERTICAL_CENTER)))) {
        align -= FONT_ALIGN_VERTICAL_CENTER;
        i32 lineCount = LineLength(text, width);
        i32 totalH = lineCount * m_height;
        if (totalH < height)
            yPosition = (height - totalH) / CENTER_DIVISOR;
    }
    m_highlight = false;
#if HOMM2_FIX_BUGS
    while (position < length && text[position] != 0 && (yPosition + m_height <= height || yPosition == 0)) {
#else
    while (position < length && line[position] != 0 && (yPosition + m_height <= height || yPosition == 0)) {
#endif
        if (yPosition + m_height * WRAP_HEIGHT_LINE_COUNT > height)
            ExtractLine(text, line, &position, width, &lineWidth, 1);
        else
            ExtractLine(text, line, &position, width, &lineWidth, 0);
        switch (align) {
        case FONT_ALIGN_LEFT:
            xPosition = 0;
            break;
        case FONT_ALIGN_CENTER:
            xPosition = (width - lineWidth) / CENTER_DIVISOR + 1;
            break;
        case FONT_ALIGN_RIGHT:
            xPosition = width - lineWidth;
            break;
        }
        DrawStringExecute(
            line, xPosition + x, yPosition + y, drawMode, clipX, clipY, clipWidth, clipHeight
        );
        yPosition += m_height;
        lineWidth = 0;
    }
    H2_FREE(line);
}

i32 font::LineLength(const char* text, i32 maxW) {


    i32 length = strlen(text);
    char blank [[maybe_unused]] = ' ';
    i32 count = 0;
    i32 position = 0;
    i32 spaceWidth [[maybe_unused]] = 0;
    i32 wordWidth [[maybe_unused]] = 0;
    i32 lineWidth = 0;
    i32 prevPosition [[maybe_unused]] = 0;
    char* line = static_cast<char*>(H2_ALLOC(strlen(text) + 1));
    while (position < length && text[position] != 0) {
        ExtractLine(text, line, &position, maxW, &lineWidth, 0);
        count++;
        lineWidth = 0;
    }
    H2_FREE(line);
    return count;
}

i32 font::LineWidth(const char* text) {
    i32 length = strlen(text);
    i32 index = 0, lineWidth = 0;
    const char* cursor = text;

    while (index < length && cursor[index] != 0) {
        while (cursor[index] != 0 && cursor[index] != '\n') {
            lineWidth += GetCharacterWidth(cursor[index]);
            index++;
        }
#if HOMM2_FIX_BUGS
        if (cursor[index] == '\n')
            break;
#endif
    }
    return lineWidth;
}
