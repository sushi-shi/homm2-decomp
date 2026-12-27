#include <H2/Ints.h>
#include <IRONFIST/creatures.h>
#include <IRONFIST/state.h>
#include <BASE/Utf8.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <memory>
#include <BASE/message.h>
#include <BASE/Icon2b.h>
#include <BASE/Icond2b.h>
#include <BASE/Iconm2b.h>
#include <BASE/Misc.h>
#include <BASE/bitmap.h>
#include <BASE/font.h>
#include <BASE/heroWindow.h>
#include <BASE/heroWindowManager.h>
#include <BASE/mouseManager.h>
#include <BASE/resourceManager.h>
#include <SOURCE/KB.h>
#include <SOURCE/NOOPT.h>
#include <SOURCE/X_GLOBAL.h>
#include <SOURCE/advManager.h>
#include <SOURCE/combatManager.h>
#include <SOURCE/hero.h>
#include <PLATFORM/Runtime.h>
#include <SOURCE/searchArray.h>
#include <SOURCE/town.h>
#include <SOURCE/kbTypes.h>
#include <BASE/display.h>
#include <SOURCE/combatTypes.h>

enum class CombatDrawLayer : i32 {
    DRAW_FIRST_LAYER        = 0,
    DRAW_LAYER_COUNT        = 9,
    DRAW_RIGHT_HERO_LAYER   = 1,
    DRAW_LEFT_HERO_LAYER    = 2,
    DRAW_DRAWBRIDGE_LAYER     = 4,
    DRAW_DRAWBRIDGE_FRONT_LAYER  = 5,
    DRAW_KEEP_LAYER         = 6,
    DRAW_CATAPULT_LAYER     = 7,
};
using enum CombatDrawLayer;
ENABLE_ENUM_STEPS(CombatDrawLayer)

enum class CombatSmallViewText : i32 {
    SMALL_VIEW_TEXT_QUANTITY_PLURAL   = 0,
    SMALL_VIEW_TEXT_QUANTITY_SINGULAR = 1,
    SMALL_VIEW_TEXT_ATTACK            = 2,
    SMALL_VIEW_TEXT_DEFENSE           = 3,
    SMALL_VIEW_TEXT_HIT_POINTS        = 4,
    SMALL_VIEW_TEXT_DAMAGE            = 5,
    SMALL_VIEW_TEXT_MORALE            = 6,
    SMALL_VIEW_TEXT_LUCK              = 7,
    SMALL_VIEW_TEXT_SHOTS             = 8
};
using enum CombatSmallViewText;

enum class CombatSmallViewModifierFrame : i32 {
    SMALL_VIEW_BAD_LUCK_FRAME       = 0,
    SMALL_VIEW_GOOD_LUCK_FRAME      = 1,
    SMALL_VIEW_NEUTRAL_LUCK_FRAME   = 2,
    SMALL_VIEW_BAD_MORALE_FRAME     = 3,
    SMALL_VIEW_GOOD_MORALE_FRAME    = 4,
    SMALL_VIEW_NEUTRAL_MORALE_FRAME = 5
};
using enum CombatSmallViewModifierFrame;

enum class CombatMessageText : i32 {
    MESSAGE_TEXT_DEFAULT          = 0,
    MESSAGE_TEXT_MOVE             = 1,
    MESSAGE_TEXT_FLY              = 2,
    MESSAGE_TEXT_ATTACK           = 3,
    MESSAGE_TEXT_SHOOT            = 4,
    MESSAGE_TEXT_HERO_OPTIONS     = 5,
    MESSAGE_TEXT_OPPOSING_HERO    = 6,
    MESSAGE_TEXT_VIEW_INFO        = 7,
    MESSAGE_TEXT_NO_SHOTS         = 8,
    MESSAGE_TEXT_CAPTAIN_OPTIONS  = 9,
    MESSAGE_TEXT_OPPOSING_CAPTAIN = 10,
    MESSAGE_TEXT_BALLISTA         = 11
};
using enum CombatMessageText;

typedef enum CombatDrawingConstant {
    DRAWBRIDGE_FRAME_BASE   = 21,
    WALL_COORDINATE_COUNT         = 8,
    WALL_FRAME_OFFSET_COUNT       = 7,
    TOP_WALL_BASE_FRAME           = 5,
    SECOND_WALL_BASE_FRAME        = 6,
    THIRD_WALL_BASE_FRAME         = 7,
    BOTTOM_WALL_BASE_FRAME        = 8,
    GATE_VISIBLE_FRAME            = 4,
    DRAWBRIDGE_TOP_CLIP_OFFSET    = 9,
    DRAWBRIDGE_BOTTOM_CLIP_OFFSET = 5,
    SPELL_POSITION_AXIS_COUNT     = 2
} CombatDrawingConstant;

typedef enum CombatWallCoordinateIndex {
    WALL_TOP_X    = 0,
    WALL_TOP_Y    = 1,
    WALL_SECOND_X = 2,
    WALL_SECOND_Y = 3,
    WALL_THIRD_X  = 4,
    WALL_THIRD_Y  = 5,
    WALL_BOTTOM_X = 6,
    WALL_BOTTOM_Y = 7
} CombatWallCoordinateIndex;

typedef enum CombatSmallViewStatRow {
    STAT_ROW_ATTACK     = 0,
    STAT_ROW_DEFENSE    = 1,
    STAT_ROW_HIT_POINTS = 2,
    STAT_ROW_DAMAGE     = 3,
    STAT_ROW_MORALE     = 4,
    STAT_ROW_LUCK       = 5
} CombatSmallViewStatRow;

void combatManager::NoShowCombatLog(const char* message) {
    char logMessage[COMBAT_MESSAGE_LOG_BUFFER_SIZE];
    utf8::Format(logMessage, "NC: %s", message);
    LogStr(logMessage);
}

void combatManager::ClearCombatMessages(i32 force) {
    m_combatMessagePending = 0;
    if (strlen(m_currentCombatMessage) <= 1 && strlen(m_previousCombatMessage) <= 1)
        return;
    if (force != 0 || m_combatMessageExpiration < platform::Ticks()) {
        strcpy(
            m_previousCombatMessage,
            ""
        );
        strcpy(
            m_currentCombatMessage,
            ""
        );
        m_previousCombatMessageExpiration = 0;
        m_combatMessageExpiration = 0;
        CombatMessage(
            "",
            1,
            false,
            false
        );
    }
}

void combatManager::CheckUpdateCombatMessages(void) {
    if (m_combatMessagePending != 0 && m_combatMessageExpiration != 0
        && m_combatMessageExpiration < platform::Ticks())
        CombatMessage(
            "",
            1,
            false,
            true
        );
}

static char gCombatMessageText[COMBAT_MESSAGE_WRAP_BUFFER_SIZE];

void combatManager::CombatMessage(
    const char* message, i32 updateScreen, b32 retainPrevious, b32 clear
) {
    char wrappedMessage[COMBAT_MESSAGE_WRAP_BUFFER_SIZE];
    char* newlinePointer;
    tag_message windowMessage;
    b32 oldLimit;
    b32 oldCompute;

    strcpy(gCombatMessageText, message);
    if (gbNoShowCombat != false) {
        if (retainPrevious != false)
            NoShowCombatLog(gCombatMessageText);
        return;
    }
    if (m_combatWindowOpen == false)
        return;
    if (m_combatFinished != false)
        return;

    if (clear != false) {
        strcpy(
            m_previousCombatMessage,
            ""
        );
        strcpy(m_currentCombatMessage, gCombatMessageText);
        m_previousCombatMessageExpiration = 0;
        m_combatMessageExpiration = 0;
        m_combatMessagePending = 0;
    } else {
        if (retainPrevious == false) {
            if (m_combatMessageExpiration > platform::Ticks()) {
                return;
            } else {
                strcpy(
                    m_previousCombatMessage,
                    ""
                );
                m_previousCombatMessageExpiration = 0;
                m_combatMessageExpiration = 0;
            }
        } else {
            if (m_combatMessageExpiration != 0)
                strcpy(m_previousCombatMessage, m_currentCombatMessage);
            else
                strcpy(
                    m_previousCombatMessage,
                    ""
                );
            m_previousCombatMessageExpiration = m_combatMessageExpiration;
            m_combatMessageExpiration = platform::Ticks() + COMBAT_MESSAGE_TIMEOUT;
        }

        newlinePointer = FindToken(gCombatMessageText, '\n');
        if (newlinePointer != NULL) {
            *newlinePointer = 0;
            strcpy(wrappedMessage, gCombatMessageText);
            if (newlinePointer > gCombatMessageText && newlinePointer[-1] == '.')
                strcat(wrappedMessage, "  ");
            else
                strcat(wrappedMessage, " ");
            strcat(wrappedMessage, newlinePointer + 1);
            if (bigFont->LineLength(wrappedMessage, COMBAT_MESSAGE_LINE_WIDTH) <= 1) {
                strcpy(m_currentCombatMessage, wrappedMessage);
            } else {
                strcpy(m_previousCombatMessage, gCombatMessageText);
                strcpy(m_currentCombatMessage, newlinePointer + 1);
            }
            *newlinePointer = '\n';
        } else {
            strcpy(m_currentCombatMessage, gCombatMessageText);
        }
    }

    SET_WIDGET_MESSAGE(windowMessage, WIDGET_COMMAND_SET_TEXT, COMBAT_MESSAGE_WIDGET_FIRST);
    windowMessage.payload.widget.data.text = m_previousCombatMessage;
    m_combatWindow->BroadcastMessage(windowMessage);
    windowMessage.payload.widget.id = COMBAT_MESSAGE_WIDGET_SECOND;
    windowMessage.payload.widget.data.text = m_currentCombatMessage;
    m_combatWindow->BroadcastMessage(windowMessage);

    oldCompute = gbComputeExtent;
    oldLimit = gbLimitToExtent;
    gbLimitToExtent = false;
    gbComputeExtent = gbLimitToExtent;
    m_combatWindow->DrawWindow(
        WINDOW_DRAW_BUFFER_ONLY,
        COMBAT_MESSAGE_DRAW_FIRST_WIDGET,
        COMBAT_MESSAGE_WIDGET_SECOND
    );
    SaveCombatBorder();
    if (updateScreen != 0)
        gpWindowManager->UpdateScreenRegion(
            COMBAT_MESSAGE_WINDOW_X,
            COMBAT_MESSAGE_WINDOW_Y,
            COMBAT_MESSAGE_LINE_WIDTH,
            COMBAT_MESSAGE_WINDOW_HEIGHT
        );
    gbComputeExtent = oldCompute;
    gbLimitToExtent = oldLimit;
}

void combatManager::CombatMessage(CombatMessageCommand messageType) {
    army* currentArmy;
    army* targetArmy;
    CreatureType actingMonsterType;
    CreatureType targetMonsterType;

    if (m_combatWindowOpen == false)
        return;
    if (gbNoShowCombat != false)
        return;

    currentArmy = &m_armies[H2EnumIndex(m_currentArmySide)][m_currentArmyIndex];
    actingMonsterType = currentArmy->m_monsterType;
    targetArmy = NULL;
    targetMonsterType = CreatureType(0);
    if (currentArmy->m_targetSide >= COMBAT_ATTACKER_SIDE
        && currentArmy->m_targetIndex >= 0) {
        targetArmy = &m_armies[H2EnumIndex(currentArmy->m_targetSide)][currentArmy->m_targetIndex];
        targetMonsterType = targetArmy->m_monsterType;
    }

    switch (messageType) {
        case COMBAT_MESSAGE_COMMAND_DEFAULT:
            if ((H2EnumIndex((currentArmy->m_monster.attributes) & (MONSTER_FLAGS_SHOOTER))) != 0
                && currentArmy->m_monster.shots == 0 && targetArmy != NULL)
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_NO_SHOTS)]);
            else
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_DEFAULT)]);
            break;
        case COMBAT_MESSAGE_COMMAND_MOVE:
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cCombatMessage[H2EnumIndex(MESSAGE_TEXT_MOVE)],
                gArmyNames[H2EnumIndex(actingMonsterType)]
            );
            break;
        case COMBAT_MESSAGE_COMMAND_FLY:
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cCombatMessage[H2EnumIndex(MESSAGE_TEXT_FLY)],
                gArmyNames[H2EnumIndex(actingMonsterType)]
            );
            break;
        case COMBAT_MESSAGE_COMMAND_ATTACK:
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cCombatMessage[H2EnumIndex(MESSAGE_TEXT_ATTACK)],
                gArmyNamesPlural[H2EnumIndex(targetMonsterType)]
            );
            break;
        case COMBAT_MESSAGE_COMMAND_SHOOT:
        case COMBAT_MESSAGE_COMMAND_SHOOT_THROUGH_WALL:
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cCombatMessage[H2EnumIndex(MESSAGE_TEXT_SHOOT)],
                gArmyNamesPlural[H2EnumIndex(targetMonsterType)],
                currentArmy->m_monster.shots
            );
            break;
        case COMBAT_MESSAGE_COMMAND_OPTIONS:
            if (m_heroes[H2EnumIndex(m_currentSide)] != NULL && m_heroes[H2EnumIndex(m_currentSide)]->m_isCaptain != 0)
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_CAPTAIN_OPTIONS)]);
            else
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_HERO_OPTIONS)]);
            break;
        case COMBAT_MESSAGE_COMMAND_OPPOSING_OPTIONS:
            if (m_heroes[H2EnumIndex(OppositeCombatSide(m_currentSide))] != NULL
                && m_heroes[H2EnumIndex(OppositeCombatSide(m_currentSide))]->m_isCaptain != 0)
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_OPPOSING_CAPTAIN)]);
            else
                strcpy(gText, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_OPPOSING_HERO)]);
            break;
        case COMBAT_MESSAGE_COMMAND_VIEW_INFO:
            if (m_selectedHex == COMBAT_BALLISTA_HEX) {
                utf8::Copy(gText, GLOBAL_TEXT_BUFFER_SIZE, cCombatMessage[H2EnumIndex(MESSAGE_TEXT_BALLISTA)]);
            } else {
                actingMonsterType =
                    m_armies[H2EnumIndex(m_currentArmySide)][m_hexCells[m_selectedHex].m_occupantIndex]
                        .m_monsterType;
                if (actingMonsterType >= CREATURE_PEASANT)
                    utf8::Format(
                        gText, GLOBAL_TEXT_BUFFER_SIZE,
                        cCombatMessage[H2EnumIndex(MESSAGE_TEXT_VIEW_INFO)],
                        gArmyNames[H2EnumIndex(actingMonsterType)]
                    );
                else
                    gText[0] = 0;
            }
            break;
        default:
            break;
    }
    CombatMessage(gText, 1, false, false);
}

void combatManager::ResetLimitCreature(void) {
    CombatSide side;
    i32 armySlotIndex;

    for (side = COMBAT_ATTACKER_SIDE; H2EnumIndex(side) < COMBAT_SIDE_COUNT; side++) {
        for (armySlotIndex = 0; armySlotIndex < COMBAT_ARMY_SLOT_COUNT; armySlotIndex++) {
            m_limitCreatureCount[H2EnumIndex(side)][armySlotIndex]
                = (H2EnumIndex((m_armies[H2EnumIndex(side)][armySlotIndex].m_monster.attributes) & (MONSTER_FLAGS_DEAD)))
                        != 0
                    ? -1
                    : 0;
        }
    }
    m_drawHero[0] = false;
    m_drawHero[1] = false;
    m_drawHeroFlag[0] = 0;
    m_drawHeroFlag[1] = 0;
    giMaxExtentY = 0;
    giMaxExtentX = giMaxExtentY;
    giMinExtentX = LOGICAL_SCREEN_MAX_X;
    giMinExtentY = COMBAT_MAX_EXTENT_Y;
}

void combatManager::UpdateCombatArea(void) {
    if (gbNoShowCombat != false)
        return;
    if (m_combatWindowOpen == false)
        return;

    gbEnlargeScreenBlit = false;
    gpWindowManager->UpdateScreenRegion(0, 0, LOGICAL_SCREEN_WIDTH, COMBAT_AREA_HEIGHT);
    gbEnlargeScreenBlit = true;
}

void combatManager::SetupGridForArmy(army* armyPointer) {
    i32 attackMask;
    CombatSide oldSide;
    i32 oldIndex;
    i32 j;
    i32 hexIndex;

    if (gbNoShowCombat != false)
        return;
    if (gConfig.combatShadeLevel < 1)
        return;

    attackMask =
        armyPointer->GetAttackMask(armyPointer->m_hex, ARMY_ATTACK_TARGET_OCCUPIED, ARMY_HEX_INVALID);
    memset(m_gridState, H2EnumIndex(GRID_SHADE_NONE), sizeof(m_gridState));
    oldSide = armyPointer->m_targetSide;
    oldIndex = armyPointer->m_targetIndex;
    CLEAR_ARMY_TARGET(*armyPointer);
    gpSearchArray->SeedCombatPosition(armyPointer);
    armyPointer->m_targetSide = oldSide;
    armyPointer->m_targetIndex = oldIndex;

    for (j = 0; j < COMBAT_HEX_COUNT; j++) {
        if (j == armyPointer->m_hex) {
            m_gridState[j] = GRID_SHADE_OCCUPIED;
        } else if (m_hexCells[j].m_movementOrAttackReachable != 0) {
            if (m_hexCells[j].m_occupantSide != COMBAT_SIDE_NONE) {
                if (m_hexCells[j].m_occupantSide != armyPointer->m_side)
                    m_gridState[j] = GRID_SHADE_OCCUPIED;
            } else {
                m_gridState[j] = GRID_SHADE_MOVE;
            }
        } else if (m_hexCells[j].m_occupantSide != COMBAT_SIDE_NONE
                   && m_hexCells[j].m_occupantSide != OppositeCombatSide(m_currentSide)
                   && (attackMask & (1 << m_hexCells[j].m_occupantIndex)) != 0) {
            m_gridState[j] = GRID_SHADE_OCCUPIED;
        }
    }

    // A charger also reaches any enemy along a clear straight line.
    if (ironfist::HasCreatureAttribute(armyPointer->m_monsterType, ironfist::CreatureAttribute::Charger)) {
        for (hexIndex = 0; hexIndex < COMBAT_HEX_COUNT; hexIndex++) {
            if (m_hexCells[hexIndex].m_occupantSide != COMBAT_SIDE_NONE
                && m_hexCells[hexIndex].m_occupantSide != armyPointer->m_side
                && !armyPointer->FlightThroughObstacles(hexIndex)
                && armyPointer->TargetOnStraightLine(hexIndex)) {
                armyPointer->m_moveTargetHex = hexIndex;
                armyPointer->m_targetSide = m_hexCells[hexIndex].m_occupantSide;
                armyPointer->m_targetIndex = m_hexCells[hexIndex].m_occupantIndex;
                if (armyPointer->ValidFlight(hexIndex, ARMY_PATH_ANY_TARGET_HEX)
                    && armyPointer->GetStraightLineDistanceToHex(hexIndex)
                           <= armyPointer->m_monster.speed) {
                    m_gridState[hexIndex] = GRID_SHADE_OCCUPIED;
                    m_hexCells[hexIndex].m_movementOrAttackReachable = 1;
                }
            }
        }
    }
}

b32 combatManager::UpdateGrid(b32 resetGridDisplay, b32 rebuildGrid) {
    b32 didRedraw;
    b32 oldShading;
    i32 maxY;
    b32 gridChanged;
    i32 minY;
    i32 minX;
    i32 maxX;
    i32 cell;
    b32 doShading;

    if (gbNoShowCombat != false)
        return false;

    if (rebuildGrid != false) {
        if (m_playerId[H2EnumIndex(m_currentSide)] == -1 || gbThisNetHumanPlayer[m_playerId[H2EnumIndex(m_currentSide)]] == false
            || m_autoCombat != false) {
            memset(m_gridState, H2EnumIndex(GRID_SHADE_NONE), sizeof(m_gridState));
        } else {
            SetupGridForArmy(&m_armies[H2EnumIndex(m_currentArmySide)][m_currentArmyIndex]);
        }
    }
    if (resetGridDisplay != false)
        bGridWasShowing = false;
    if (gConfig.combatShadeLevel < 1 && gConfig.showCombatGrid == 0)
        return false;

    didRedraw = false;
    minX = LOGICAL_SCREEN_MAX_X;
    minY = COMBAT_MAX_EXTENT_Y;
    maxX = 0;
    maxY = 0;
    doShading = false;
    oldShading = false;
    gridChanged = false;

    if (gConfig.combatShadeLevel < 1)
        goto DrawCombatGrid;

    for (cell = 0; cell < COMBAT_HEX_COUNT; cell++) {
        if (m_previousGridState[cell] != m_gridState[cell])
            gridChanged = true;
        if (m_gridState[cell] != GRID_SHADE_NONE)
            doShading = true;
        if (m_previousGridState[cell] != GRID_SHADE_NONE)
            oldShading = true;
    }

    if (resetGridDisplay != false) {
        if (doShading == false)
            goto DrawCombatGrid;
    } else {
        if (gridChanged == false)
            return false;
        if (oldShading != false) {
            for (cell = 0; cell < COMBAT_HEX_COUNT; cell++) {
                if (m_previousGridState[cell] != m_gridState[cell]
                    || m_gridState[cell] != GRID_SHADE_NONE) {
                    if (m_hexCells[cell].m_gridLeft < minX)
                        minX = m_hexCells[cell].m_gridLeft;
                    if (m_hexCells[cell].m_gridTop < minY)
                        minY = m_hexCells[cell].m_gridTop;
                    if (m_hexCells[cell].m_gridRight > maxX)
                        maxX = m_hexCells[cell].m_gridRight;
                    if (m_hexCells[cell].m_gridBottom > maxY)
                        maxY = m_hexCells[cell].m_gridBottom;
                }
            }
            if (minX < COMBAT_GRID_COPY_LEFT)
                minX = COMBAT_GRID_COPY_LEFT;
            if (minY < COMBAT_GRID_COPY_TOP)
                minY = COMBAT_GRID_COPY_TOP;
            if (maxX > COMBAT_GRID_COPY_RIGHT)
                maxX = COMBAT_GRID_COPY_RIGHT;
            if (maxY > COMBAT_GRID_COPY_BOTTOM)
                maxY = COMBAT_GRID_COPY_BOTTOM;
            m_combatBuffer->CopyToCareful(
                m_backgroundBuffer,
                minX,
                minY,
                minX - COMBAT_GRID_COPY_LEFT,
                minY - COMBAT_GRID_COPY_TOP,
                maxX - minX + 1,
                maxY - minY + 1
            );
            didRedraw = true;
        }
    }

    if (doShading == false)
        goto DrawCombatGrid;
    for (cell = 0; cell < COMBAT_HEX_COUNT; cell++) {
        if (m_gridState[cell] != GRID_SHADE_NONE) {
            DimIconToBitmap(
                m_combatIcons[H2EnumIndex(COMBAT_ICON_GRID)],
                m_backgroundBuffer,
                m_hexCells[cell].m_gridLeft,
                m_hexCells[cell].m_gridTop,
                1,
                H2EnumIndex(m_gridState[cell]) - 1,
                ICON_DRAW_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT
            );
            didRedraw = true;
        }
    }

DrawCombatGrid:
    if (gConfig.showCombatGrid != 0) {
        if (bGridWasShowing != false && didRedraw == false)
            goto CopyGridState;
        for (cell = 0; cell < COMBAT_HEX_COUNT; cell++) {
            if (cell % COMBAT_GRID_ROW_LENGTH != 0
                && cell % COMBAT_GRID_ROW_LENGTH != COMBAT_GRID_ROW_LENGTH - 1) {
                MonoIconToBitmap(
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_GRID)],
                    m_backgroundBuffer,
                    m_hexCells[cell].m_gridLeft,
                    m_hexCells[cell].m_gridTop,
                    COMBAT_GRID_LINE_FRAME,
                    COMBAT_GRID_LINE_COLOR,
                    ICON_DRAW_CLIP,
                    0,
                    0,
                    LOGICAL_SCREEN_WIDTH,
                    COMBAT_AREA_HEIGHT
                );
            }
        }
        didRedraw = true;
        bGridWasShowing = true;
    }

CopyGridState:
    memcpy(m_previousGridState, m_gridState, sizeof(m_previousGridState));
    return didRedraw;
}

void combatManager::DrawBackground(void) {
    icon* backgroundIcon;

    if (gbNoShowCombat != false)
        return;
    if (m_backgroundDrawn != false)
        return;

    backgroundIcon = gpResourceManager->GetIcon(m_battlefieldBackgroundName);
    IconToBitmap(
        backgroundIcon,
        m_backgroundBuffer,
        0,
        0,
        0,
        ICON_DRAW_CLIP,
        0,
        0,
        LOGICAL_SCREEN_WIDTH,
        COMBAT_AREA_HEIGHT,
        0
    );
    gpResourceManager->Dispose(backgroundIcon);

    if (m_elevationOverlayIndex != 0) {
        utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "covr%04d.icn", m_elevationOverlayIndex);
        backgroundIcon = gpResourceManager->GetIcon(gText);
        IconToBitmap(
            backgroundIcon,
            m_backgroundBuffer,
            0,
            0,
            0,
            ICON_DRAW_NO_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            COMBAT_AREA_HEIGHT,
            0
        );
        gpResourceManager->Dispose(backgroundIcon);
    }
    if (m_battlefieldFringe != FRINGE_NONE) {
        utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "frng%04d.icn", H2EnumIndex(m_battlefieldFringe));
        backgroundIcon = gpResourceManager->GetIcon(gText);
        if (m_inCastleCombat != false)
            IconToBitmap(
                backgroundIcon,
                m_backgroundBuffer,
                0,
                0,
                0,
                ICON_DRAW_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH / H2EnumIndex(COMBAT_SIDE_COUNT),
                COMBAT_AREA_HEIGHT,
                0
            );
        else
            IconToBitmap(
                backgroundIcon,
                m_backgroundBuffer,
                0,
                0,
                0,
                ICON_DRAW_NO_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT,
                0
            );
        gpResourceManager->Dispose(backgroundIcon);
    }
    if (m_inCastleCombat != false) {
        utf8::Format(
            gText, GLOBAL_TEXT_BUFFER_SIZE,
            "castbkg%c.icn",
            cHeroTypeInitial[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
        );
        backgroundIcon = gpResourceManager->GetIcon(gText);
        IconToBitmap(
            backgroundIcon,
            m_backgroundBuffer,
            0,
            0,
            COMBAT_CASTLE_BACKGROUND_BASE_FRAME,
            ICON_DRAW_NO_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            COMBAT_AREA_HEIGHT,
            0
        );
        if (m_hasMoat != false)
            IconToBitmap(
                m_combatIcons[H2EnumIndex(COMBAT_ICON_MOAT_WHOLE)],
                m_backgroundBuffer,
                0,
                0,
                0,
                ICON_DRAW_NO_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT,
                0
            );
        if (m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type == FACTION_KNIGHT
            && (H2EnumIndex((m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_buildings) & (H2EnumIndex(TOWN_BUILDING_FORTIFICATIONS))))
                   != 0)
            IconToBitmap(
                backgroundIcon,
                m_backgroundBuffer,
                0,
                0,
                COMBAT_CASTLE_BACKGROUND_BUILDING_FRAME,
                ICON_DRAW_NO_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT,
                0
            );
        else
            IconToBitmap(
                backgroundIcon,
                m_backgroundBuffer,
                0,
                0,
                COMBAT_CASTLE_BACKGROUND_DEFAULT_FRAME,
                ICON_DRAW_NO_CLIP,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT,
                0
            );
        gpResourceManager->Dispose(backgroundIcon);
    }

    m_backgroundBuffer->CopyToCareful(
        m_combatBuffer,
        0,
        0,
        COMBAT_GRID_COPY_LEFT,
        COMBAT_GRID_COPY_TOP,
        COMBAT_BACKGROUND_COPY_WIDTH,
        COMBAT_BACKGROUND_COPY_HEIGHT
    );
    UpdateGrid(true, false);
#if !HOMM2_FIX_BUGS
    // The original puts bare terrain over the whole screen here, also when
    // DrawFrame draws the sprites of one rectangle only.
    m_backgroundBuffer->CopyToCareful(
        gpWindowManager->m_screen,
        0,
        0,
        0,
        0,
        LOGICAL_SCREEN_WIDTH,
        COMBAT_AREA_HEIGHT
    );
#endif
    m_backgroundDrawn = true;
}

void combatManager::UpdateMouseGrid(i32 hexIndex, b32 forceUpdate) {
    b32 savedLimit;
    i32 copyHeight;
    i32 oldMaxX;
    i32 savedMinX;
    i32 backupMaxY;
    b32 oldCompute;
    i32 savedMinY;

    if (m_combatFinished != false)
        return;
    if (gbNoShowCombat != false)
        return;
    if (gConfig.showCombatMouseHex == 0)
        return;
    if (gbProcessingCombatAction != false && forceUpdate == false)
        return;

    if (!IS_INTERIOR_COMBAT_HEX(hexIndex))
        hexIndex = -1;
    if (hexIndex == m_mouseGridHex)
        return;

    if (m_mouseGridBuffer == NULL)
        m_mouseGridBuffer =
            new bitmap(BITMAP_TYPE_NONE, COMBAT_MOUSE_HEX_WIDTH, COMBAT_MOUSE_HEX_HEIGHT);

    if (m_mouseGridHex != -1) {
        if (m_hexCells[m_mouseGridHex].m_gridTop + COMBAT_MOUSE_HEX_MAX_Y_OFFSET
            > COMBAT_MAX_EXTENT_Y)
            copyHeight = COMBAT_MAX_EXTENT_Y - m_hexCells[m_mouseGridHex].m_gridTop + 1;
        else
            copyHeight = COMBAT_MOUSE_HEX_HEIGHT;
        m_mouseGridBuffer->CopyToCareful(
            m_backgroundBuffer,
            m_hexCells[m_mouseGridHex].m_gridLeft,
            m_hexCells[m_mouseGridHex].m_gridTop,
            0,
            0,
            COMBAT_MOUSE_HEX_WIDTH,
            copyHeight
        );
    }
    if (hexIndex != -1) {
        if (m_hexCells[hexIndex].m_gridTop + COMBAT_MOUSE_HEX_MAX_Y_OFFSET > COMBAT_MAX_EXTENT_Y)
            copyHeight = COMBAT_MAX_EXTENT_Y - m_hexCells[hexIndex].m_gridTop + 1;
        else
            copyHeight = COMBAT_MOUSE_HEX_HEIGHT;
        m_backgroundBuffer->CopyToCareful(
            m_mouseGridBuffer,
            0,
            0,
            m_hexCells[hexIndex].m_gridLeft,
            m_hexCells[hexIndex].m_gridTop,
            COMBAT_MOUSE_HEX_WIDTH,
            copyHeight
        );
        DimIconToBitmap(
            m_combatIcons[H2EnumIndex(COMBAT_ICON_GRID)],
            m_backgroundBuffer,
            m_hexCells[hexIndex].m_gridLeft,
            m_hexCells[hexIndex].m_gridTop,
            1,
            COMBAT_GRID_MOUSE_FRAME,
            ICON_DRAW_CLIP,
            0,
            0,
            LOGICAL_SCREEN_WIDTH,
            COMBAT_AREA_HEIGHT
        );
    }

    savedMinX = giMinExtentX;
    savedMinY = giMinExtentY;
    oldMaxX = giMaxExtentX;
    backupMaxY = giMaxExtentY;
    savedLimit = gbLimitToExtent;
    oldCompute = gbComputeExtent;
    if (m_mouseGridHex != -1) {
        giMinExtentX = m_hexCells[m_mouseGridHex].m_gridLeft;
        giMinExtentY = m_hexCells[m_mouseGridHex].m_gridTop;
        giMaxExtentX = m_hexCells[m_mouseGridHex].m_gridLeft + COMBAT_MOUSE_HEX_MAX_X_OFFSET;
        giMaxExtentY = m_hexCells[m_mouseGridHex].m_gridTop + COMBAT_MOUSE_HEX_MAX_Y_OFFSET;
    } else {
        giMinExtentX = LOGICAL_SCREEN_WIDTH;
        giMinExtentY = LOGICAL_SCREEN_HEIGHT;
        giMaxExtentX = 0;
        giMaxExtentY = 0;
    }
    if (hexIndex != -1) {
        if (giMinExtentX > m_hexCells[hexIndex].m_gridLeft)
            giMinExtentX = m_hexCells[hexIndex].m_gridLeft;
        if (giMinExtentY > m_hexCells[hexIndex].m_gridTop)
            giMinExtentY = m_hexCells[hexIndex].m_gridTop;
        if (giMaxExtentX < m_hexCells[hexIndex].m_gridLeft + COMBAT_MOUSE_HEX_MAX_X_OFFSET)
            giMaxExtentX = m_hexCells[hexIndex].m_gridLeft + COMBAT_MOUSE_HEX_MAX_X_OFFSET;
        if (giMaxExtentY < m_hexCells[hexIndex].m_gridTop + COMBAT_MOUSE_HEX_MAX_Y_OFFSET)
            giMaxExtentY = m_hexCells[hexIndex].m_gridTop + COMBAT_MOUSE_HEX_MAX_Y_OFFSET;
    }
    if (giMaxExtentY > COMBAT_MAX_EXTENT_Y)
        giMaxExtentY = COMBAT_MAX_EXTENT_Y;

    gbLimitToExtent = true;
    gbComputeExtent = true;
    m_backgroundBuffer->CopyTo(
        gpWindowManager->m_screen,
        giMinExtentX,
        giMinExtentY,
        giMinExtentX,
        giMinExtentY,
        giMaxExtentX - giMinExtentX + 1,
        giMaxExtentY - giMinExtentY + 1
    );
    DrawFrame(false, false, false, false, COMBAT_MOUSE_REDRAW_DELAY, true, true);
    UPDATE_INCLUSIVE_REGION(giMinExtentX, giMinExtentY, giMaxExtentX, giMaxExtentY);
    giMinExtentX = savedMinX;
    giMinExtentY = savedMinY;
    giMaxExtentX = oldMaxX;
    giMaxExtentY = backupMaxY;
    gbLimitToExtent = savedLimit;
    gbComputeExtent = oldCompute;
    m_mouseGridHex = hexIndex;
}

void combatManager::DrawFrame(
    b32 updateScreen,
    b32 computeExtent,
    b32 redrawExtent,
    b32 extentOnly,
    i32 delay,
    b32 drawBackground,
    b32 waitForTimer
) {
    i32 column;
    CombatDrawLayer row;

    H2SteppedEnumStorage<ArmyDrawState, i32> state;
    b32 extentChanged;

    i32 endColumn;
    b32 skipSpecialOccupants;
    i32 columnStep;
    i32 startColumn;
    i32 armyIndex;

    if (m_combatFinished != false)
        return;
    if (gbNoShowCombat != false)
        return;
    if (m_combatWindowOpen == false)
        return;

    // Extent calculation and drawing share one temporary reference. Release
    // it on every exit, including the early jumps to finish.
    auto releaseWallIcon = [](icon* value) { gpResourceManager->Dispose(value); };
    std::unique_ptr<icon, decltype(releaseWallIcon)> wallIcon(nullptr, releaseWallIcon);
    auto getWallIcon = [&]() {
        if (!wallIcon)
            wallIcon.reset(gpResourceManager->GetIcon(gCombatFxNames[H2EnumIndex(COMBAT_EFFECT_FIRE_BOMB)]));
        return wallIcon.get();
    };

    PollSound();
    gpMouseManager->m_cursorReady = false;

    if (computeExtent != false) {
        extentChanged = false;
        for (state = 0; H2EnumIndex(state) < COMBAT_SIDE_COUNT; state++) {
            for (armyIndex = 0; armyIndex < COMBAT_ARMY_SLOT_COUNT; armyIndex++) {
                if (m_limitCreatureCount[H2EnumIndex(state)][armyIndex] > 0) {
                    extentChanged = true;
                    gbComputeExtent = true;
                    gbSaveBiggestExtent = true;
                    gbReturnAfterComputeExtent = true;
                    m_armies[H2EnumIndex(state)][armyIndex].DrawToBuffer(
                        m_hexCells[m_armies[H2EnumIndex(state)][armyIndex].m_hex].m_x,
                        m_hexCells[m_armies[H2EnumIndex(state)][armyIndex].m_hex].m_y,
                        false
                    );
                    gbReturnAfterComputeExtent = false;
                    gbComputeExtent = false;
                    gbSaveBiggestExtent = false;
                }
            }
        }

        for (state = 0; H2EnumIndex(state) < COMBAT_SIDE_COUNT; state++) {
            if (m_drawHero[H2EnumIndex(state)] != false) {
                extentChanged = true;
                gbComputeExtent = true;
                gbSaveBiggestExtent = true;
                gbReturnAfterComputeExtent = true;
                m_heroIcons[H2EnumIndex(state)]->CombatClipDrawToBuffer(
                    H2EnumIndex(state) == 0 ? COMBAT_HERO_LEFT_X : COMBAT_HERO_RIGHT_X,
                    H2EnumIndex(state) == 0 ? COMBAT_HERO_LEFT_Y : COMBAT_HERO_RIGHT_Y,
                    sCmbtHero[m_heroSpriteIndex[H2EnumIndex(state)]]
                        .animationFrames[m_heroAnimationState[H2EnumIndex(state)]]
                                        [m_heroAnimationFrame[H2EnumIndex(state)]],
                    &m_heroLimits[H2EnumIndex(state)],
                    ICON_DRAW_FLIPPED
                );
                gbReturnAfterComputeExtent = false;
                gbComputeExtent = false;
                gbSaveBiggestExtent = false;
            }

            if (m_drawHeroFlag[H2EnumIndex(state)] != 0) {
                extentChanged = true;
                gbComputeExtent = true;
                gbSaveBiggestExtent = true;
                gbReturnAfterComputeExtent = true;
                m_heroFlagIcons[H2EnumIndex(state)]->CombatClipDrawToBuffer(
                    H2EnumIndex(state) == 0 ? COMBAT_HERO_LEFT_X
                                    : ((m_heroes[H2EnumIndex(state)]->m_isCaptain ? -1 : 0)
                                       & (COMBAT_HERO_RIGHT_ALT_X - COMBAT_HERO_RIGHT_X))
                                          + COMBAT_HERO_RIGHT_X,
                    H2EnumIndex(state) == 0 ? COMBAT_HERO_LEFT_Y
                                    : ((m_heroes[H2EnumIndex(state)]->m_isCaptain ? -1 : 0)
                                       & (COMBAT_HERO_RIGHT_ALT_Y - COMBAT_HERO_RIGHT_Y))
                                          + COMBAT_HERO_RIGHT_Y,
                    m_heroFlagFrame[H2EnumIndex(state)],
                    &m_heroFlagLimits[H2EnumIndex(state)],
                    ICON_DRAW_FLIPPED
                );
                gbReturnAfterComputeExtent = false;
                gbComputeExtent = false;
                gbSaveBiggestExtent = false;
            }
        }

        if (extentOnly != false)
            goto finish;
        if (extentChanged == false)
            goto finish;

        giMinExtentX--;
        giMinExtentY--;
        giMaxExtentX++;
        giMaxExtentY++;

        // The fire walls burn inside the redraw extent too.
        if (!ironfist::state::Get().combat.FireWalls().empty()) {
            IconEntry* wallEntry = GetIconEntry(getWallIcon(), 0);
            for (auto& wall : ironfist::state::Get().combat.FireWalls()) {
                hexcell* wallCell = &m_hexCells[wall.hexIdx];
                i32 drawX = wallCell->m_x + wallEntry->x;
                i32 drawY = wallCell->m_gridTop + wallEntry->y;
                i32 drawMaxX = drawX + wallEntry->w;
                i32 drawMaxY = drawY + wallEntry->h;
                if (giMinExtentX > drawX)
                    giMinExtentX = drawX;
                if (giMaxExtentX < drawMaxX)
                    giMaxExtentX = drawMaxX;
                if (giMinExtentY > drawY)
                    giMinExtentY = drawY;
                if (giMaxExtentY < drawMaxY)
                    giMaxExtentY = drawMaxY;
            }
        }

        if (giMinExtentX < 0)
            giMinExtentX = 0;
        if (giMinExtentY < 0)
            giMinExtentY = 0;
        if (giMaxExtentX > LOGICAL_SCREEN_MAX_X)
            giMaxExtentX = LOGICAL_SCREEN_MAX_X;
        if (giMaxExtentY > COMBAT_MAX_EXTENT_Y)
            giMaxExtentY = COMBAT_MAX_EXTENT_Y;
    }

    if (drawBackground != false) {
        // Walking temporarily caches other armies in the background buffer, so
        // it may have to be drawn again.
        if (m_backgroundDrawn == false)
            DrawBackground();

        if (computeExtent != false || redrawExtent != false || gbLimitToExtent != false) {
            m_backgroundBuffer->CopyTo(
                gpWindowManager->m_screen,
                giMinExtentX,
                giMinExtentY,
                giMinExtentX,
                giMinExtentY,
                giMaxExtentX - giMinExtentX + 1,
                giMaxExtentY - giMinExtentY + 1
            );
        } else {
            m_backgroundBuffer->CopyTo(
                gpWindowManager->m_screen,
                0,
                0,
                0,
                0,
                LOGICAL_SCREEN_WIDTH,
                COMBAT_AREA_HEIGHT
            );
        }
    }

    if (computeExtent != false) {
        gbLimitToExtent = true;
        gbComputeExtent = true;
    }

    // The lingering fire walls burn under the creatures.
    for (auto& wall : ironfist::state::Get().combat.FireWalls()) {
        SLimitData wallLimits;
        getWallIcon()
            ->CombatClipDrawToBuffer(
                m_hexCells[wall.hexIdx].m_x,
                m_hexCells[wall.hexIdx].m_gridTop,
                wall.currentFrame,
                &wallLimits,
                ICON_DRAW_NORMAL,
                0,
                NULL,
                NULL
            );
    }

    for (row = DRAW_FIRST_LAYER; row < DRAW_LAYER_COUNT; row++) {
        if (row == DRAW_RIGHT_HERO_LAYER && m_heroes[H2EnumIndex(COMBAT_DEFENDER_SIDE)] != NULL) {
            m_heroIcons[1]->CombatClipDrawToBuffer(
                ((m_heroes[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_isCaptain ? -1 : 0)
                 & (COMBAT_HERO_RIGHT_ALT_X - COMBAT_HERO_RIGHT_X))
                    + COMBAT_HERO_RIGHT_X,
                ((m_heroes[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_isCaptain ? -1 : 0)
                 & (COMBAT_HERO_RIGHT_ALT_Y - COMBAT_HERO_RIGHT_Y))
                    + COMBAT_HERO_RIGHT_Y,
                sCmbtHero[m_heroSpriteIndex[H2EnumIndex(COMBAT_DEFENDER_SIDE)]]
                    .animationFrames[m_heroAnimationState[H2EnumIndex(COMBAT_DEFENDER_SIDE)]]
                                    [m_heroAnimationFrame[H2EnumIndex(COMBAT_DEFENDER_SIDE)]],
                &m_heroLimits[H2EnumIndex(COMBAT_DEFENDER_SIDE)],
                ICON_DRAW_FLIPPED
            );
            m_heroFlagIcons[1]->CombatClipDrawToBuffer(
                COMBAT_HERO_RIGHT_X,
                COMBAT_HERO_RIGHT_Y,
                m_heroFlagFrame[1],
                &m_heroFlagLimits[1],
                ICON_DRAW_FLIPPED
            );
        }

        if (row == DRAW_LEFT_HERO_LAYER && m_heroes[H2EnumIndex(COMBAT_ATTACKER_SIDE)] != NULL) {
            m_heroIcons[0]->CombatClipDrawToBuffer(
                COMBAT_HERO_LEFT_X,
                COMBAT_HERO_LEFT_Y,
                sCmbtHero[m_heroSpriteIndex[H2EnumIndex(COMBAT_ATTACKER_SIDE)]]
                    .animationFrames[m_heroAnimationState[H2EnumIndex(COMBAT_ATTACKER_SIDE)]]
                                    [m_heroAnimationFrame[H2EnumIndex(COMBAT_ATTACKER_SIDE)]],
                &m_heroLimits[H2EnumIndex(COMBAT_ATTACKER_SIDE)],
                ICON_DRAW_NORMAL
            );
            m_heroFlagIcons[0]->CombatClipDrawToBuffer(
                COMBAT_HERO_LEFT_X,
                COMBAT_HERO_LEFT_Y,
                m_heroFlagFrame[0],
                &m_heroFlagLimits[0],
                ICON_DRAW_NORMAL
            );
        }

        startColumn = COMBAT_GRID_FIRST_COLUMN;
        endColumn = COMBAT_GRID_COLUMN_END;
        columnStep = 1;
        if (m_inCastleCombat != false && H2EnumIndex(row) >= H2EnumIndex(COMBAT_CASTLE_REVERSE_ROW)) {
            startColumn = COMBAT_GRID_REVERSE_FIRST_COLUMN;
            endColumn = COMBAT_GRID_REVERSE_COLUMN_END;
            columnStep = -1;
        }

        if (m_inCastleCombat != false && row == DRAW_CATAPULT_LAYER) {
            m_combatIcons[H2EnumIndex(COMBAT_ICON_CATAPULT)]->CombatClipDrawToBuffer(
                COMBAT_CATAPULT_X,
                COMBAT_CATAPULT_Y,
                m_catapultFrame[H2EnumIndex(COMBAT_ATTACKER_SIDE)],
                &m_catapultLimits,
                ICON_DRAW_NORMAL
            );
        }
        if (m_inCastleCombat != false && row == DRAW_DRAWBRIDGE_LAYER
            && m_drawbridgeState != COMBAT_CASTLE_GATE_CLOSED) {
            m_combatIcons[H2EnumIndex(COMBAT_ICON_TOWER)]->CombatClipDrawToBuffer(
                0,
                0,
                H2EnumIndex(m_drawbridgeState) + DRAWBRIDGE_FRAME_BASE,
                &m_drawbridgeLimits,
                ICON_DRAW_NORMAL
            );
        }
        if (m_inCastleCombat != false && row == DRAW_DRAWBRIDGE_FRONT_LAYER
            && m_drawbridgeState == COMBAT_DRAWBRIDGE_LOWERED) {
            m_combatIcons[H2EnumIndex(COMBAT_ICON_TOWER)]->CombatClipDrawToBuffer(
                0,
                0,
                COMBAT_DRAWBRIDGE_LOWERED_FRONT_FRAME,
                &m_drawbridgeFrontLimits,
                ICON_DRAW_NORMAL
            );
        }
        if (m_inCastleCombat != false && row == DRAW_KEEP_LAYER) {
            m_combatIcons[H2EnumIndex(COMBAT_ICON_TOWER)]->CombatClipDrawToBuffer(
                0,
                0,
                m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_KEEP)] == COMBAT_WALL_STATE_KEEP_STANDING
                    ? COMBAT_CASTLE_KEEP_FRAME
                    : COMBAT_CASTLE_KEEP_DESTROYED_FRAME,
                &m_keepLimits,
                ICON_DRAW_NORMAL
            );
        }

        skipSpecialOccupants = false;
        if (m_inCastleCombat != false
            && m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_FOURTH)]
                   != COMBAT_WALL_STATE_DESTROYED
            && m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_FOURTH)]
                   != COMBAT_WALL_STATE_SECTION_DESTROYED) {
            skipSpecialOccupants = true;
            for (state = ARMY_DRAW_BEHIND; state < ARMY_DRAW_PHASE_COUNT; state++) {
                m_hexCells[H2EnumIndex(COMBAT_CASTLE_SPECIAL_HEX_FIRST)].DrawOccupant(state, false);
                m_hexCells[H2EnumIndex(COMBAT_CASTLE_SPECIAL_HEX_SECOND)].DrawOccupant(state, false);
            }
        }

        for (column = startColumn; column != endColumn; column += columnStep)
            m_hexCells[H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column].DrawLowerDeadOccupants();

        for (column = startColumn; column != endColumn; column += columnStep)
            m_hexCells[H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column].DrawUpperDeadOccupant();

        for (state = ARMY_DRAW_BEHIND; state < ARMY_DRAW_PHASE_COUNT; state++) {
            if (state == ARMY_DRAW_NORMAL) {
                for (column = startColumn; column != endColumn; column += columnStep) {
                    if (m_hexCells[H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column].m_obstacleIndex
                        != -1) {
                        m_hexCells[H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column].DrawObstacle();
                    }
                }
            }

            for (column = startColumn; column != endColumn; column += columnStep) {
                u16 wallCoordinates[H2EnumIndex(FACTION_COUNT)][WALL_COORDINATE_COUNT] = {
                    {443, 153, 399, 237, 399, 321, 443, 405},
                    {443, 153, 399, 237, 399, 321, 443, 405},
                    {443, 153, 399, 237, 399, 321, 443, 405},
                    {443, 153, 399, 237, 399, 321, 443, 405},
                    {443, 153, 399, 237, 399, 321, 443, 405},
                    {443, 153, 399, 237, 399, 321, 443, 405}
                };
                u8 wallFrameOffsets[WALL_FRAME_OFFSET_COUNT] = {0, 4, 8, 23, 27, 35, 31};
                i32 wallX;
                i32 wallFrame;
                i32 wallY;
                H2EnumStorage<CombatCastleHex, i32> castleHex;

                if (m_inCastleCombat != false && state == ARMY_DRAW_BEHIND) {
                    castleHex = H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column;
                    wallFrame = 0;
                    wallX = 0;
                    wallY = 0;
                    switch (castleHex) {
                        case COMBAT_CASTLE_HEX_TOP_WALL:
                            wallFrame =
                                wallFrameOffsets[H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_FIRST)])]
                                + TOP_WALL_BASE_FRAME;
                            break;
                        case COMBAT_CASTLE_HEX_SECOND_WALL:
                            wallFrame =
                                wallFrameOffsets[H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_SECOND)])]
                                + SECOND_WALL_BASE_FRAME;
                            break;
                        case COMBAT_CASTLE_HEX_THIRD_WALL:
                            wallFrame =
                                wallFrameOffsets[H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_THIRD)])]
                                + THIRD_WALL_BASE_FRAME;
                            break;
                        case COMBAT_CASTLE_HEX_BOTTOM_WALL:
                            wallFrame =
                                wallFrameOffsets[H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECTION_FOURTH)])]
                                + BOTTOM_WALL_BASE_FRAME;
                            break;
                        case COMBAT_CASTLE_HEX_TOP_TOWER:
                            wallFrame = H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_TOP_TOWER)])
                                         + COMBAT_CASTLE_WALL_BASE_FRAME;
                            wallX =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_TOP_X];
                            wallY =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_TOP_Y];
                            break;
                        case COMBAT_CASTLE_HEX_SECOND_TOWER:
                            wallFrame = H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_SECOND_TOWER)])
                                         + COMBAT_CASTLE_WALL_BASE_FRAME;
                            wallX =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_SECOND_X];
                            wallY =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_SECOND_Y];
                            break;
                        case COMBAT_CASTLE_HEX_THIRD_TOWER:
                            wallFrame = H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_THIRD_TOWER)])
                                         + COMBAT_CASTLE_WALL_BASE_FRAME;
                            wallX =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_THIRD_X];
                            wallY =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_THIRD_Y];
                            break;
                        case COMBAT_CASTLE_HEX_BOTTOM_TOWER:
                            wallFrame = H2EnumIndex(m_wallStates[H2EnumIndex(COMBAT_WALL_SLOT_BOTTOM_TOWER)])
                                         + COMBAT_CASTLE_WALL_BASE_FRAME;
                            wallX =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_BOTTOM_X];
                            wallY =
                                wallCoordinates[H2EnumIndex(m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_type)]
                                                [WALL_BOTTOM_Y];
                            break;
                        case COMBAT_CASTLE_HEX_GATE:
                            if (m_drawbridgeState != COMBAT_CASTLE_GATE_DESTROYED)
                                wallFrame = GATE_VISIBLE_FRAME;
                            break;
                        default:
                            break;
                    }
                    if (wallFrame != 0) {
                        m_combatIcons[H2EnumIndex(COMBAT_ICON_TOWER)]->CombatClipDrawToBuffer(
                            wallX,
                            wallY,
                            wallFrame,
                            &m_hexCells[H2EnumIndex(castleHex)].m_limits[0],
                            ICON_DRAW_NORMAL
                        );
                    }
                }

                if (skipSpecialOccupants == false
                    || (H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column
                            != H2EnumIndex(COMBAT_CASTLE_SPECIAL_HEX_FIRST)
                        && H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column
                               != H2EnumIndex(COMBAT_CASTLE_SPECIAL_HEX_SECOND))) {
                    m_hexCells[H2EnumIndex(row) * COMBAT_GRID_ROW_LENGTH + column].DrawOccupant(
                        state,
                        false
                    );
                }
            }
        }

        if (m_inCastleCombat == false
            || (H2EnumIndex((m_combatTowns[H2EnumIndex(COMBAT_DEFENDER_SIDE)]->m_buildings) & (H2EnumIndex(TOWN_BUILDING_MOAT))))
                   == 0)
            goto endRow;
        if (H2EnumIndex(row) == H2EnumIndex(COMBAT_CASTLE_GATE_ROW) && m_drawbridgeState != COMBAT_CASTLE_GATE_CLOSED)
            goto endRow;

        if (giWalkingTo == moatCell[H2EnumIndex(row)] || giWalkingTo2 == moatCell[H2EnumIndex(row)]
            || giWalkingFrom == moatCell[H2EnumIndex(row)] || giWalkingFrom2 == moatCell[H2EnumIndex(row)]) {
            if (abs(giWalkingTo - giWalkingFrom) <= 1)
                goto drawMoat;
            if (H2EnumIndex(row)
                != (giWalkingTo / COMBAT_GRID_ROW_LENGTH > giWalkingFrom / COMBAT_GRID_ROW_LENGTH
                        ? giWalkingTo / COMBAT_GRID_ROW_LENGTH
                        : giWalkingFrom / COMBAT_GRID_ROW_LENGTH))
                goto endRow;

            if (gpCombatManager->m_drawbridgeState != COMBAT_CASTLE_GATE_CLOSED
                && (giWalkingTo / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW
                    || giWalkingFrom / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW)) {
                if (giWalkingTo / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW
                    && giWalkingFrom / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW - 1)
                    goto endRow;
                if (giWalkingTo / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW - 1
                    && giWalkingFrom / COMBAT_GRID_ROW_LENGTH == COMBAT_CASTLE_GATE_ROW)
                    goto endRow;

                if (giWalkingTo < giWalkingFrom) {
                    if (moatCell[H2EnumIndex(row)] == giWalkingFrom
                        || moatCell[H2EnumIndex(row)] == giWalkingFrom2)
                        goto drawMoat;
                    goto endRow;
                } else {
                    if (moatCell[H2EnumIndex(row)] == giWalkingTo || moatCell[H2EnumIndex(row)] == giWalkingTo2)
                        goto drawMoat;
                    goto endRow;
                }
            } else {
                i32 drawbridgeTop;
                i32 drawbridgeBottom;

                drawbridgeTop = m_hexCells[giWalkingFrom].m_y - DRAWBRIDGE_TOP_CLIP_OFFSET
                              + giWalkingYMod;
                drawbridgeBottom =
                    m_hexCells[giWalkingFrom > giWalkingTo ? giWalkingFrom : giWalkingTo].m_y
                    + DRAWBRIDGE_BOTTOM_CLIP_OFFSET;
                IconToBitmap(
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_MOAT_WHOLE)],
                    gpWindowManager->m_screen,
                    0,
                    0,
                    0,
                    ICON_DRAW_CLIP,
                    0,
                    drawbridgeTop,
                    LOGICAL_SCREEN_WIDTH,
                    drawbridgeBottom - drawbridgeTop + 1,
                    0
                );
                goto endRow;
            }
        } else {
            if (m_hexCells[moatCell[H2EnumIndex(row)]].m_occupantSide == COMBAT_SIDE_NONE)
                goto endRow;
        drawMoat:
            m_combatIcons[H2EnumIndex(COMBAT_ICON_MOAT_PART)]
                ->CombatClipDrawToBuffer(0, 0, H2EnumIndex(row), &m_moatLimits[H2EnumIndex(row)], ICON_DRAW_NORMAL);
            m_hexCells[moatCell[H2EnumIndex(row)] - 1].DrawOccupant(ARMY_DRAW_ALL, true);
            m_hexCells[moatCell[H2EnumIndex(row)]].DrawOccupant(ARMY_DRAW_ALL, true);
            m_hexCells[moatCell[H2EnumIndex(row)] + 1].DrawOccupant(ARMY_DRAW_ALL, true);
        }
    endRow:
        continue;
    }

    if (gConfig.combatArmyInfoLevel > 0 && m_smallViewSide[0] != COMBAT_SIDE_NONE) {
        DrawSmallView(0, false);
        DrawSmallView(1, false);
    }

    gpMouseManager->m_cursorReady = true;
    PollSound();
    if (computeExtent != false || redrawExtent != false) {
        redrawExtent = false;
        gbLimitToExtent = false;
        gbComputeExtent = false;
        if (waitForTimer != false)
            DelayTil(glTimers);
        glTimers[0] =
            static_cast<i32>(platform::Ticks() + gfCombatSpeedMod[gConfig.combatSpeed] * delay);
        gbFullCombatScreenDrawn = false;
        if (updateScreen == true) {
            if (giMaxExtentY > COMBAT_MAX_EXTENT_Y)
                giMaxExtentY = COMBAT_MAX_EXTENT_Y;
            gbEnlargeScreenBlit = false;
            UPDATE_INCLUSIVE_REGION(giMinExtentX, giMinExtentY, giMaxExtentX, giMaxExtentY);
            gbEnlargeScreenBlit = true;
        }
    } else if (updateScreen == true) {
        if (waitForTimer != false)
            DelayTil(glTimers);
        gbFullCombatScreenDrawn = true;
        glTimers[0] =
            static_cast<i32>(platform::Ticks() + gfCombatSpeedMod[gConfig.combatSpeed] * delay);
        UpdateCombatArea();
    }

finish:
    gpMouseManager->m_cursorReady = true;
    PollSound();
}

void combatManager::DrawSmallView(i32 viewIndex, b32 updateScreen) {
    u8 spellPositions[COMBAT_SMALL_VIEW_MAX_SPELLS][COMBAT_SMALL_VIEW_MAX_SPELLS]
                     [SPELL_POSITION_AXIS_COUNT] = {
        {{COMBAT_SMALL_VIEW_SPELL_X_THIRD, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION}},
        {{COMBAT_SMALL_VIEW_SPELL_X_SECOND, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_SPELL_X_FOURTH, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION}},
        {{COMBAT_SMALL_VIEW_SPELL_X_FIRST, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_SPELL_X_THIRD, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_SPELL_X_FIFTH, COMBAT_SMALL_VIEW_SPELL_Y_SECOND},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION}},
        {{COMBAT_SMALL_VIEW_SPELL_X_SECOND, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_FOURTH, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_SECOND, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_SPELL_X_FOURTH, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION}},
        {{COMBAT_SMALL_VIEW_SPELL_X_FIRST, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_THIRD, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_FIFTH, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_SECOND, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_SPELL_X_FOURTH, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_UNUSED_POSITION, COMBAT_SMALL_VIEW_UNUSED_POSITION}},
        {{COMBAT_SMALL_VIEW_SPELL_X_FIRST, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_THIRD, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_FIFTH, COMBAT_SMALL_VIEW_SPELL_Y_FIRST},
         {COMBAT_SMALL_VIEW_SPELL_X_FIRST, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_SPELL_X_THIRD, COMBAT_SMALL_VIEW_SPELL_Y_THIRD},
         {COMBAT_SMALL_VIEW_SPELL_X_FIFTH, COMBAT_SMALL_VIEW_SPELL_Y_THIRD}}
    };
    b32 oldLimit;

    army* smallArmy;
    IconDrawResult drawResult;

    i32 viewX;
    i32 iconX;
    i32 spellSlot;
    i32 spellIcon;
    i32 viewY;
    i32 iconY;
    i32 visibleSpellCount;

    if (gbNoShowCombat != false)
        return;
    if (m_combatWindowOpen == false)
        return;
    if (gConfig.combatArmyInfoLevel == 0)
        return;
    if (gbInDrawSmallView != false)
        return;

    gbInDrawSmallView = true;
    if (m_smallViewSide[viewIndex] == COMBAT_SIDE_NONE
        || (m_smallViewLastX[viewIndex] == COMBAT_SMALL_VIEW_LEFT_X
            && m_smallViewSide[viewIndex] == COMBAT_DEFENDER_SIDE)
        || (m_smallViewLastX[viewIndex] == COMBAT_SMALL_VIEW_RIGHT_X
            && m_smallViewSide[viewIndex] == COMBAT_ATTACKER_SIDE)) {
        if (m_smallViewLastX[viewIndex] >= 0) {
            gbLimitToExtent = true;
            giMinExtentX = m_smallViewLastX[viewIndex];
            giMinExtentY = m_smallViewLastY[viewIndex];
            giMaxExtentX = m_smallViewLastX[viewIndex] + m_smallViewWidth[viewIndex] - 1;
            giMaxExtentY = m_smallViewLastY[viewIndex] + m_smallViewHeight[viewIndex] - 1;
            DrawFrame(false, false, false, false, 0, true, true);
            UPDATE_INCLUSIVE_REGION(giMinExtentX, giMinExtentY, giMaxExtentX, giMaxExtentY);
            gbLimitToExtent = false;
            m_smallViewLastX[viewIndex] = -1;
        }
        if (m_smallViewSide[viewIndex] == COMBAT_SIDE_NONE) {
            gbInDrawSmallView = false;
            return;
        }
    }

    if (gConfig.combatArmyInfoLevel == COMBAT_SMALL_VIEW_FULL_INFO) {
        if (viewIndex == 0) {
            if (m_smallViewSide[viewIndex] == COMBAT_ATTACKER_SIDE)
                viewX = COMBAT_SMALL_VIEW_LEFT_X;
            else
                viewX = COMBAT_SMALL_VIEW_RIGHT_X;
            viewY = COMBAT_SMALL_VIEW_FULL_Y;
        } else {
            if (m_smallViewSide[viewIndex] == COMBAT_ATTACKER_SIDE)
                viewX = COMBAT_SMALL_VIEW_LEFT_X;
            else
                viewX = COMBAT_SMALL_VIEW_RIGHT_X;
            if (m_smallViewSide[1] == m_smallViewSide[0])
                viewY = COMBAT_SMALL_VIEW_FULL_STACKED_Y;
            else
                viewY = COMBAT_SMALL_VIEW_FULL_Y;
        }
        m_smallViewWidth[viewIndex] = COMBAT_SMALL_VIEW_WIDTH;
        m_smallViewHeight[viewIndex] = COMBAT_SMALL_VIEW_FULL_HEIGHT;
    } else {
        if (viewIndex == 0) {
            if (m_smallViewSide[viewIndex] == COMBAT_ATTACKER_SIDE)
                viewX = COMBAT_SMALL_VIEW_LEFT_X;
            else
                viewX = COMBAT_SMALL_VIEW_RIGHT_X;
            viewY = COMBAT_SMALL_VIEW_COMPACT_Y;
        } else {
            if (m_smallViewSide[viewIndex] == COMBAT_ATTACKER_SIDE)
                viewX = COMBAT_SMALL_VIEW_LEFT_X;
            else
                viewX = COMBAT_SMALL_VIEW_RIGHT_X;
            if (m_smallViewSide[1] == m_smallViewSide[0])
                viewY = COMBAT_SMALL_VIEW_COMPACT_STACKED_Y;
            else
                viewY = COMBAT_SMALL_VIEW_COMPACT_Y;
        }
        m_smallViewWidth[viewIndex] = COMBAT_SMALL_VIEW_WIDTH;
        m_smallViewHeight[viewIndex] = COMBAT_SMALL_VIEW_COMPACT_HEIGHT;
    }

    m_smallViewLastX[viewIndex] = viewX;
    m_smallViewLastY[viewIndex] = viewY;
    oldLimit = gbLimitToExtent;
    if (updateScreen != false)
        gbLimitToExtent = false;

    smallArmy = &m_armies[H2EnumIndex(m_smallViewSide[viewIndex])][m_smallViewArmyIndex[viewIndex]];
    drawResult = m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_BACKGROUND)]->CombatClipDrawToBuffer(
        viewX,
        viewY,
        gConfig.combatArmyInfoLevel != COMBAT_SMALL_VIEW_FULL_INFO,
        &m_smallViewLimits,
        ICON_DRAW_NORMAL
    );
    viewX += COMBAT_SMALL_VIEW_INSET_X;
    if (drawResult != ICON_DRAW_SKIPPED) {
        if (smallArmy->m_quantity > 1)
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_QUANTITY_PLURAL)],
                smallArmy->m_quantity
            );
        else
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_QUANTITY_SINGULAR)],
                smallArmy->m_quantity
            );
        smallFont->DrawBoundedString(
            gText,
            viewX + COMBAT_SMALL_VIEW_TEXT_X,
            viewY + COMBAT_SMALL_VIEW_QUANTITY_Y,
            COMBAT_SMALL_VIEW_TEXT_WIDTH,
            COMBAT_SMALL_VIEW_TEXT_HEIGHT,
            FONT_DRAW_DEFAULT,
            FONT_ALIGN_CENTER
        );

        if (gConfig.combatArmyInfoLevel == COMBAT_SMALL_VIEW_FULL_INFO) {
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_ATTACK)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_ATTACK),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_DEFENSE)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_DEFENSE),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_HIT_POINTS)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_HIT_POINTS),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_DAMAGE)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_DAMAGE),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_MORALE)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_MORALE),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            smallFont->DrawBoundedString(
                cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_LUCK)],
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_LUCK),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_LEFT
            );
            if ((H2EnumIndex((smallArmy->m_monster.attributes) & (MONSTER_FLAGS_SHOOTER))))
                smallFont->DrawBoundedString(
                    cMiniViewText[H2EnumIndex(SMALL_VIEW_TEXT_SHOTS)],
                    viewX + COMBAT_SMALL_VIEW_TEXT_X,
                    viewY + COMBAT_SMALL_VIEW_SHOTS_Y,
                    COMBAT_SMALL_VIEW_TEXT_WIDTH,
                    COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                    FONT_DRAW_DEFAULT,
                    FONT_ALIGN_LEFT
                );

            utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "%d", smallArmy->m_monster.attack);
            smallFont->DrawBoundedString(
                gText,
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_ATTACK),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_RIGHT
            );
            utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "%d", smallArmy->m_monster.defense);
            smallFont->DrawBoundedString(
                gText,
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_DEFENSE),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_RIGHT
            );
            utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "%d", smallArmy->m_monster.hitPoints);
            smallFont->DrawBoundedString(
                gText,
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_HIT_POINTS),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_RIGHT
            );
            utf8::Format(
                gText, GLOBAL_TEXT_BUFFER_SIZE,
                "%d-%d",
                smallArmy->m_monster.damageMin,
                smallArmy->m_monster.damageMax
            );
            smallFont->DrawBoundedString(
                gText,
                viewX + COMBAT_SMALL_VIEW_TEXT_X,
                viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                    + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_DAMAGE),
                COMBAT_SMALL_VIEW_TEXT_WIDTH,
                COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                FONT_DRAW_DEFAULT,
                FONT_ALIGN_RIGHT
            );

            spellSlot = 0;
            if (smallArmy->m_morale > 0) {
                for (spellSlot = 0; spellSlot < smallArmy->m_morale; spellSlot++)
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                        viewX + COMBAT_SMALL_VIEW_MODIFIER_RIGHT_X
                            - spellSlot * COMBAT_SMALL_VIEW_MODIFIER_STEP,
                        viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                            + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_MORALE),
                        H2EnumIndex(SMALL_VIEW_GOOD_MORALE_FRAME),
                        ICON_DRAW_NORMAL
                    );
            } else if (smallArmy->m_morale < 0) {
                for (spellSlot = 0; spellSlot < -smallArmy->m_morale; spellSlot++)
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                        viewX + COMBAT_SMALL_VIEW_MODIFIER_RIGHT_X
                            - spellSlot * COMBAT_SMALL_VIEW_MODIFIER_STEP,
                        viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                            + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_MORALE),
                        H2EnumIndex(SMALL_VIEW_BAD_MORALE_FRAME),
                        ICON_DRAW_NORMAL
                    );
            } else {
                m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                    viewX + COMBAT_SMALL_VIEW_NEUTRAL_MORALE_X,
                    viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                        + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_MORALE),
                    H2EnumIndex(SMALL_VIEW_NEUTRAL_MORALE_FRAME),
                    ICON_DRAW_NORMAL
                );
            }

            spellSlot = 0;
            if (smallArmy->m_luck > 0) {
                for (spellSlot = 0; spellSlot < smallArmy->m_luck; spellSlot++)
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                        viewX + COMBAT_SMALL_VIEW_MODIFIER_RIGHT_X
                            - spellSlot * COMBAT_SMALL_VIEW_MODIFIER_STEP,
                        viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                            + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_LUCK),
                        H2EnumIndex(SMALL_VIEW_GOOD_LUCK_FRAME),
                        ICON_DRAW_NORMAL
                    );
            } else if (smallArmy->m_luck < 0) {
                for (spellSlot = 0; spellSlot < -smallArmy->m_luck; spellSlot++)
                    m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                        viewX + COMBAT_SMALL_VIEW_MODIFIER_RIGHT_X
                            - spellSlot * COMBAT_SMALL_VIEW_MODIFIER_STEP,
                        viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                            + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_LUCK),
                        H2EnumIndex(SMALL_VIEW_BAD_LUCK_FRAME),
                        ICON_DRAW_NORMAL
                    );
            } else {
                m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_MODIFIER)]->DrawToBuffer(
                    viewX + COMBAT_SMALL_VIEW_NEUTRAL_LUCK_X,
                    viewY + COMBAT_SMALL_VIEW_FIRST_STAT_Y
                        + COMBAT_SMALL_VIEW_STAT_ROW_HEIGHT * H2EnumIndex(STAT_ROW_LUCK),
                    H2EnumIndex(SMALL_VIEW_NEUTRAL_LUCK_FRAME),
                    ICON_DRAW_NORMAL
                );
            }

            if ((H2EnumIndex((smallArmy->m_monster.attributes) & (MONSTER_FLAGS_SHOOTER)))) {
                utf8::Format(gText, GLOBAL_TEXT_BUFFER_SIZE, "%d", smallArmy->m_monster.shots);
                smallFont->DrawBoundedString(
                    gText,
                    viewX + COMBAT_SMALL_VIEW_TEXT_X,
                    viewY + COMBAT_SMALL_VIEW_SHOTS_Y,
                    COMBAT_SMALL_VIEW_TEXT_WIDTH,
                    COMBAT_SMALL_VIEW_TEXT_HEIGHT,
                    FONT_DRAW_DEFAULT,
                    FONT_ALIGN_RIGHT
                );
            }
        }

        visibleSpellCount = smallArmy->m_spellCount < COMBAT_SMALL_VIEW_MAX_SPELLS
                                 ? smallArmy->m_spellCount
                                 : COMBAT_SMALL_VIEW_MAX_SPELLS;
        spellIcon = -1;
        for (spellSlot = 0; spellSlot < visibleSpellCount; spellSlot++) {
            spellIcon++;
            while (smallArmy->m_spellInfluence[spellIcon] == 0)
                spellIcon++;

            iconX = viewX + COMBAT_SMALL_VIEW_INSET_X;
            if (gConfig.combatArmyInfoLevel == COMBAT_SMALL_VIEW_FULL_INFO)
                iconY = viewY + COMBAT_SMALL_VIEW_FULL_SPELL_Y;
            else
                iconY = viewY + COMBAT_SMALL_VIEW_COMPACT_SPELL_Y;
            iconX += spellPositions[visibleSpellCount - 1][spellSlot][0];
            iconY += spellPositions[visibleSpellCount - 1][spellSlot][1];
            iconX +=
                (COMBAT_SMALL_VIEW_ICON_SIZE
                 - GetIconEntry(m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_SPELL)], spellIcon)->w)
                >> 1;
            iconY +=
                (COMBAT_SMALL_VIEW_ICON_SIZE
                 - GetIconEntry(m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_SPELL)], spellIcon)->h)
                >> 1;
            m_combatIcons[H2EnumIndex(COMBAT_ICON_SMALL_VIEW_SPELL)]
                ->DrawToBuffer(iconX, iconY, spellIcon, ICON_DRAW_NORMAL);
        }
    }

    gbLimitToExtent = oldLimit;
    viewX -= COMBAT_SMALL_VIEW_INSET_X;
    if (updateScreen != false)
        gpWindowManager->UpdateScreenRegion(
            viewX,
            viewY,
            m_smallViewWidth[viewIndex],
            m_smallViewHeight[viewIndex]
        );
    gbInDrawSmallView = false;
}

b32 bGridWasShowing = false;
b32 gbInDrawSmallView = false;
