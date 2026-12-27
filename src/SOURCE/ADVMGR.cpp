#include <H2/Ints.h>
#include <SOURCE/hero.h>
#include <SOURCE/kbTypes.h>
#include <BASE/message.h>
#include <BASE/icon.h>
#include <BASE/font.h>
#include <BASE/bitmap.h>
#include <BASE/executive.h>
#include <BASE/BITS.h>
#include <BASE/iconWidget.h>
#include <BASE/textWidget.h>
#include <BASE/Icon2b.h>
#include <BASE/icon2bc.h>
#include <BASE/Iconf2b.h>
#include <BASE/Misc.h>
#include <BASE/DebugCheck.h>
#include <BASE/widgetKind.h>
#include <BASE/heroWindow.h>
#include <BASE/heroWindowManager.h>
#include <BASE/inputManager.h>
#include <BASE/mouseManager.h>
#include <BASE/MusicFlags.h>
#include <BASE/resourceManager.h>
#include <BASE/sample.h>
#include <BASE/soundManager.h>
#include <BASE/tileset.h>
#include <BASE/TILE.h>
#include <EDITOR/fullMap.h>
#include <EDITOR/mapcell.h>
#include <SOURCE/KB.h>
#include <SOURCE/CURSOR.h>
#include <SOURCE/EVENTS.h>
#include <SOURCE/ExpCampaign.h>
#include <SOURCE/fileRequester.h>
#include <SOURCE/FINDPATH.h>
#include <SOURCE/REMOTE.h>
#include <SOURCE/NOOPT.h>
#include <SOURCE/philAI.h>
#include <SOURCE/X_GLOBAL.h>
#include <SOURCE/advManager.h>
#include <SOURCE/advManagerTypes.h>
#include <SOURCE/game.h>
#include <SOURCE/kbwin.h>
#include <SOURCE/playerData.h>
#include <SOURCE/searchArray.h>
#include <SOURCE/town.h>
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SOURCE/armyGroup.h>
#include <BASE/dialog.h>
#include <BASE/display.h>

enum class AdventureSystemOptionsWidgetId : i32 {
    SYSTEM_OPTIONS_DIALOG_ACCEPT = DIALOG_BUTTON_0,
    SYSTEM_OPTION_MUSIC_VOLUME   = 10,
    SYSTEM_OPTION_SOUND_VOLUME   = 11,
    SYSTEM_OPTION_HERO_SPEED     = 12,
    SYSTEM_OPTION_MUSIC_SOURCE   = 13,
    SYSTEM_OPTION_SHOW_ROUTE     = 14,
    SYSTEM_OPTION_COMPUTER_SPEED = 15,
    SYSTEM_OPTION_INTERFACE      = 16,
    SYSTEM_OPTION_VIDEO          = 17,
    SYSTEM_OPTION_COLOR_CURSOR   = 18,
    SYSTEM_OPTION_FIRST          = SYSTEM_OPTION_MUSIC_VOLUME,
    SYSTEM_OPTION_LAST           = SYSTEM_OPTION_COLOR_CURSOR,
    SYSTEM_OPTION_COUNT          = SYSTEM_OPTION_LAST - SYSTEM_OPTION_FIRST + 1,
};
using enum AdventureSystemOptionsWidgetId;

typedef enum AdventureScreenConstant {
    VIEW_CELL_COUNT = 15,
    SCROLL_BORDER = 16,
    VIEW_EDGE_MARGIN = 8,
    VIEW_CENTER_CELL = VIEW_EDGE_MARGIN - 1,
    VIEW_LAST_CELL = VIEW_CELL_COUNT - 1,
    PUZZLE_TILE_SIZE = 32,
    PUZZLE_X_TRIM = 12
} AdventureScreenConstant;

typedef enum AdventureDrawConstant {
    CELL_PIXELS = 32,
    CELL_CENTER_PIXEL = CELL_PIXELS / 2,
    CELL_LAST_PIXEL = CELL_PIXELS - 1,
    OBJECT_BASELINE_Y = CELL_PIXELS - 2,
    STONE_TILE_NONE = -1,
    STONE_TILE_TOP_LEFT = 16,
    STONE_TILE_TOP_RIGHT = 17,
    STONE_TILE_BOTTOM_RIGHT = 18,
    STONE_TILE_BOTTOM_LEFT = 19,
    STONE_TILE_TOP_BASE = 20,
    STONE_TILE_RIGHT_BASE = 24,
    STONE_TILE_BOTTOM_BASE = 28,
    STONE_TILE_LEFT_BASE = 32,
    STONE_PATTERN_COORDINATE_SHIFT = 16,
    CLOUD_VARIANTS = 4,
    CLOUD_VARIANT_MASK = CLOUD_VARIANTS - 1,
    CLOUD_FLIPPED_FRAME_BASE = 100,
    CLOUD_X_ALTERNATE_FRAME_1 = 1,
    CLOUD_Y_ALTERNATE_FRAME = 3,
    CLOUD_X_ALTERNATE_FRAME_2 = 5,
    ROUTE_DRAW_X_OFFSET = 12,
    ROUTE_DRAW_Y_OFFSET = 2,
    ROUTE_FRAME_MASK = 0xff,
    TERRAIN_FLAGS_SHIFT = 14,
    MINE_GHOST_FRAME_COUNT = 15,
    MONSTER_FRAME_STRIDE = 9,
    MONSTER_FACING_FRAME_BASE = MONSTER_FRAME_STRIDE - 2,
    MONSTER_ANIMATION_FRAME_OFFSET = 1,
    MONSTER_SPECIAL_FRAME_FIRST = 59,
    MONSTER_SPECIAL_FRAME_LAST = 60,
    HERO_BOAT_Y_OFFSET = -10,
    HERO_SHADOW_FRAME_FIRST = 9,
    HERO_SHADOW_FRAME_END = 36,
    HERO_SHADOW_FRAME_OFFSET = 50,
    PLAYER_FLAG_FRAME_COUNT = 8,
    PLAYER_FLAG_FRAME_BASE = 56,
} AdventureDrawConstant;

typedef enum AdventureUpdateScreenConstant {
    UPDATE_NONE = -1,
    UPDATE_ANIMATION_PHASES = 6,
    UPDATE_FRAME_CYCLE = 18
} AdventureUpdateScreenConstant;

typedef enum AdventureAnimationPhaseIndex {
    ANIMATION_PHASE_COLUMN_0 = 0,
    ANIMATION_PHASE_COLUMN_1 = 1,
    ANIMATION_PHASE_COLUMN_2 = 2,
    ANIMATION_PHASE_COLUMN_3 = 3,
    ANIMATION_PHASE_COLUMN_MASK = ADVMGR_ANIMATION_PHASE_COUNT - 1,
    ANIMATION_PHASE_COLUMN_0_INITIAL = 0,
    ANIMATION_PHASE_COLUMN_1_INITIAL = 4,
    ANIMATION_PHASE_COLUMN_2_INITIAL = 11,
    ANIMATION_PHASE_COLUMN_3_INITIAL = 13
} AdventureAnimationPhaseIndex;

typedef enum AdventureBorderConstant {
    BORDER_BUFFER_SIZE = 0x7400,
    BORDER_EDGE_SIZE = 16,
    BORDER_MIDDLE_END = ADVENTURE_VIEWPORT_EXTENT - BORDER_EDGE_SIZE,
    BORDER_SIDE_BYTES = BORDER_EDGE_SIZE,
    BORDER_SAVED_SIDE_BYTES = BORDER_SIDE_BYTES * 2
} AdventureBorderConstant;

typedef enum AdventureScrollConstant {
    SCROLL_MIN_ORIGIN = 1 - VIEW_EDGE_MARGIN,
    SCROLL_TICK_INTERVAL = 70
} AdventureScrollConstant;

typedef enum AdventureHoverConstant {
    HOVER_ROUTE_DAY_LIMIT = 3,
    HOVER_ROUTE_FRAMES_PER_DAY = 6,
} AdventureHoverConstant;

typedef enum AdventureFrameConstant {
    MOBILITY_SCALE = 22,
    MOBILITY_DIVISOR = 1500,
    MANA_DIVISOR = 5,
    MANA_MIN_VISIBLE = 3,
    MOBILITY_TOP_THRESHOLD = 30,
    MOBILITY_HIGH_THRESHOLD = 26,
    MOBILITY_MID_THRESHOLD = 23,
    MANA_TOP_THRESHOLD = 33,
    MANA_HIGH_THRESHOLD = 28,
    MANA_MID_THRESHOLD = 23,
    FRAME_TOP = 25,
    FRAME_HIGH = 24,
    FRAME_MID = 23
} AdventureFrameConstant;

enum class CursorSampleSet : i32 {
    CURSOR_SAMPLE_SLOW_SET = 0,
    CURSOR_SAMPLE_FAST_SET = 2
};
using enum CursorSampleSet;

typedef enum AdventureStateConstant {
    INVALID_HERO = -1,
    HIGH_MEMORY_BUFFER_DIVISOR = 100,
    CURSOR_SAMPLE_VOLUME = 64,
    CURSOR_SAMPLE_CHANNEL = 2,
    HERO_ICON_FROTH = H2EnumIndex(HERO_TYPE_BOAT) + 1,
    FORCED_MUSIC_DELAY = 6000,
    COMBAT_MONSTER_NONE = -99
} AdventureStateConstant;

typedef enum AdventureEnvironmentSoundConstant {
    ENVIRONMENT_ORIGIN_NONE = -1,
    ENVIRONMENT_SOUND_FAR_DISTANCE = 127,
    ENVIRONMENT_SOUND_MAX_DISTANCE = 5,
    ENVIRONMENT_VOLUME_COUNT = 8,
    ENVIRONMENT_SOUND_FIRST_LAYER = 1,
    ENVIRONMENT_SOUND_LAYER_COUNT = 2,
    ENVIRONMENT_SOUND_CHANNEL_TYPE = 3,
    ENVIRONMENT_SOUND_EDGE_SPAN = 2
} AdventureEnvironmentSoundConstant;

typedef enum AdventureTeleportConstant {
    TELEPORT_RESTORE_MODE = 99,
    TELEPORT_DELAY = 90,
    TELEPORT_FIZZLE_TIME = 128,
    TELEPORT_REMOTE_FIZZLE_ADJUSTMENT = 64
} AdventureTeleportConstant;

typedef enum AdventureTravelSpellConstant {
    DIMENSION_DOOR_CLOSE_BUTTON = DIALOG_BUTTON_0,
    TRAVEL_DIALOG_ACCEPT        = 1,
    TRAVEL_MUSIC                = 1,
    DIMENSION_DOOR_FIRST_BUTTON = 10,
    DIMENSION_DOOR_LAST_BUTTON  = 11,
    TOWN_PORTAL_WINDOW_X        = 159,
    TOWN_PORTAL_WINDOW_Y        = 65,
    TOWN_PORTAL_DISTANCE_LIMIT  = 1000
} AdventureTravelSpellConstant;

typedef enum AdventureTownPortalMessage {
    TOWN_PORTAL_CONFIRM   = DIALOG_BUTTON_2,
    TOWN_PORTAL_CANCEL  = DIALOG_BUTTON_1,
    TOWN_PORTAL_TITLE_WIDGET  = 1,
    TOWN_PORTAL_CHOICE_WIDGET = 100,
    TOWN_PORTAL_CLOSE_WIDGET  = 10,
} AdventureTownPortalMessage;

typedef enum AdventureSoundTilesetConstant {
    SOUND_GROUND_SHAPE_MASK = 0x0f,
    SOUND_SEAGULL_FRAME_FIRST = 0xb6,
    SOUND_SEAGULL_FRAME_LAST = 0xb7,
    SOUND_ALCHEMIST_FRAME_FIRST = 0x27,
    SOUND_ALCHEMIST_FRAME_LAST = 0x2c
} AdventureSoundTilesetConstant;

typedef enum AdventureOpenConstant {
    LOCATOR_KNOB_Y = 195,
    HERO_KNOB_X = 540,
    TOWN_KNOB_X = 612,
    LOCATOR_KNOB_WIDTH = 8,
    LOCATOR_KNOB_HEIGHT = 17,
    LOCATOR_KNOB_FRAME = 4,
    TIMER_DELAY = 120,
    MANAGER_MESSAGE = 0x400
} AdventureOpenConstant;

typedef enum AdventureInterfaceConstant {
    INTERFACE_AUTO = 0,
    INTERFACE_GOOD = 1,
    INTERFACE_EVIL = 2,
} AdventureInterfaceConstant;

typedef enum AdventureSystemOptionConstant {
    OPTION_INTERFACE_COUNT = 3,
    OPTION_DIALOG_MESSAGE = 1,
    OPTION_DIALOG_HELP = 4,
    OPTION_DIALOG_NONE = -1
} AdventureSystemOptionConstant;

typedef enum AdventureSummonBoatConstant {
    SUMMON_MIN_DISTANCE = 2,
    SUMMON_RESTORE_MODE = 5,
    SUMMON_FIZZLE_OFFSET = 48,
    SUMMON_FIZZLE_WIDTH = 112,
    SUMMON_FIZZLE_HEIGHT = 80,
    SUMMON_TARGET_X = 154,
    SUMMON_TARGET_Y = 152,
    SUMMON_TARGET_WIDTH = 150,
    SUMMON_TARGET_HEIGHT = 136,
    SUMMON_BOAT_TRIGGER = 0xab
} AdventureSummonBoatConstant;

typedef enum AdventureRouteConstant {
    ROUTE_PATH_COST_LIMIT = 59999,
    ROUTE_TERRAIN_COST_INFINITY = 999999999,
    ROUTE_ARROW_FRAME_STRIDE = 24,
    ROUTE_ARROW_FRAME_OFFSET = 2,
    ROUTE_STRAIGHT_COST_0 = 75,
    ROUTE_STRAIGHT_COST_1 = 100,
    ROUTE_STRAIGHT_COST_2 = 125,
    ROUTE_STRAIGHT_COST_3 = 150,
    ROUTE_STRAIGHT_COST_4 = 175,
    ROUTE_STRAIGHT_COST_5 = 200,
    ROUTE_DIAGONAL_COST_0 = 112,
    ROUTE_DIAGONAL_COST_1 = 150,
    ROUTE_DIAGONAL_COST_2 = 187,
    ROUTE_DIAGONAL_COST_3 = 225,
    ROUTE_DIAGONAL_COST_4 = 262,
    ROUTE_DIAGONAL_COST_5 = 300
} AdventureRouteConstant;

typedef enum AdventureRouteFrame {
    ROUTE_FRAME_COST_0 = 0,
    ROUTE_FRAME_COST_1 = 1,
    ROUTE_FRAME_COST_2 = 2,
    ROUTE_FRAME_COST_3 = 3,
    ROUTE_FRAME_COST_4 = 4,
    ROUTE_FRAME_COST_5 = 5
} AdventureRouteFrame;

typedef enum AdventureSearchConstant {
    DIG_HOLE_FRAME = 140,
    ULTIMATE_ARTIFACT_MUSIC = 41
} AdventureSearchConstant;

typedef enum AdventureComboDrawConstant {
    COMBO_GRID_CELLS = 18,
    COMBO_CLEAR_BYTES = 256,
    COMBO_CLOUD_MARK = 10,
    COMBO_FRAME_LIMIT = 12,
    COMBO_HERO_AREA_LEFT = 5,
    COMBO_HERO_AREA_RIGHT = 10,
    COMBO_HERO_AREA_TOP = 6,
    COMBO_HERO_AREA_BOTTOM = 9,
    COMBO_UPDATE_MIN = 16,
    COMBO_UPDATE_MAX = 463,
    COMBO_FAR_NEIGHBOR_OFFSET = 2,
} AdventureComboDrawConstant;

typedef enum AdventureRadarConstant {
    RADAR_UNSEEN_COLOR = 0x24,
    RADAR_VIEWPORT_COLOR = 181,
    RADAR_NEUTRAL_OWNER = GAME_PLAYER_COUNT,
    RADAR_TERRAIN_SHADE = 3,
    RADAR_PARTIAL_MARGIN = 2,
    RADAR_PARTIAL_SPAN = 16,
    RADAR_TOWN_RADIUS = 2,
    RADAR_FRAME_NONE = -1,
    RADAR_FRAME_NORMAL_XLARGE = 1,
    RADAR_FRAME_NORMAL_LARGE = 2,
    RADAR_FRAME_NORMAL_MEDIUM = 3,
    RADAR_FRAME_VIEW_NEAR_XLARGE = 4,
    RADAR_FRAME_NORMAL_SMALL = 5,
    RADAR_FRAME_VIEW_MIDDLE = 6,
    RADAR_FRAME_VIEW_FAR_XLARGE = 7,
    RADAR_FRAME_VIEW_NEAR_LARGE = 8,
    RADAR_FRAME_VIEW_MIDDLE_LARGE = 9,
} AdventureRadarConstant;

typedef enum AdventureArmySizeThreshold {
    ARMY_FEW_LIMIT = 5,
    ARMY_SEVERAL_LIMIT = 10,
    ARMY_PACK_LIMIT = 20,
    ARMY_LOTS_LIMIT = 50,
    ARMY_HORDE_LIMIT = 100,
    ARMY_THRONG_LIMIT = 250,
    ARMY_SWARM_LIMIT = 500,
    ARMY_ZOUNDS_LIMIT = 1000
} AdventureArmySizeThreshold;

typedef enum AdventureArmySizeBand {
    ARMY_SIZE_FEW = 0,
    ARMY_SIZE_SEVERAL = 1,
    ARMY_SIZE_PACK = 2,
    ARMY_SIZE_LOTS = 3,
    ARMY_SIZE_HORDE = 4,
    ARMY_SIZE_THRONG = 5,
    ARMY_SIZE_SWARM = 6,
    ARMY_SIZE_ZOUNDS = 7,
    ARMY_SIZE_LEGION = 8
} AdventureArmySizeBand;

typedef enum AdventureArmyQuickViewConstant {
    ARMY_QUICK_ICON_SIZE = 32,
    ARMY_QUICK_ICON_BASELINE = 30,
    ARMY_QUICK_AREA_LEFT = 22,
    ARMY_QUICK_CENTER_DIVISOR = 2,
    ARMY_QUICK_LABEL_HEIGHT = 12,
    ARMY_QUICK_FIRST_ROW_SHIFT = 22,
    ARMY_QUICK_SECOND_ROW_SHIFT = 44,
    ARMY_QUICK_SECOND_ROW_ICON_SHIFT = 6,
    ARMY_QUICK_FIRST_ROW_COUNT = 2,
    ARMY_QUICK_TOP_ROW_MAX = 3,
    ARMY_QUICK_FOUR_STACK_COUNT = 4,
    ARMY_QUICK_FIVE_STACK_X_SHIFT = 12,
    ARMY_QUICK_EMPTY_SLOT = -1,
    ARMY_QUICK_TEXT_WIDTH = 60,
    ARMY_QUICK_TEXT_X_ADJUSTMENT = 14
} AdventureArmyQuickViewConstant;

typedef enum AdventureHeroQuickViewConstant {
    HERO_QUICK_ARMY_AREA_WIDTH = 160,
    HERO_QUICK_DETAILED_CREATURE_Y = 124,
    HERO_QUICK_VAGUE_FIRST_ROW_Y = 73,
    HERO_QUICK_DEFAULT_WINDOW_X = 288,
    HERO_QUICK_LOCATOR_ROW_HEIGHT = 30,
    HERO_QUICK_LOCATOR_BASE_Y = 97,
    HERO_QUICK_WINDOW_TEXT = 18,
    HERO_QUICK_NAME_WIDGET = 1,
    HERO_QUICK_PORTRAIT_WIDGET = 2,
    HERO_QUICK_PRIMARY_STAT_WIDGET = 3,
    HERO_QUICK_MANA_WIDGET = 7,
    HERO_QUICK_PLAYER_COLOR_WIDGET = 8,
    HERO_QUICK_PLAYER_COLOR_STRIDE = 2,
    HERO_QUICK_ARMY_LABEL_CAPACITY = 5,
    HERO_QUICK_SECOND_ROW_FIRST_SLOT = 2,
    HERO_QUICK_SECOND_ROW_TEXT_SHIFT = 38
} AdventureHeroQuickViewConstant;

typedef enum AdventureTownQuickViewConstant {
    TOWN_QUICK_ARMY_AREA_WIDTH = 192,
    TOWN_QUICK_FIRST_ROW_Y = 76,
    TOWN_QUICK_DEFAULT_WINDOW_X = 328,
    TOWN_QUICK_DEFAULT_WINDOW_Y = 176,
    TOWN_QUICK_WINDOW_TEXT = 19,
    TOWN_QUICK_NAME_WIDGET = 1,
    TOWN_QUICK_PORTRAIT_WIDGET = 2,
    TOWN_QUICK_PLAYER_COLOR_WIDGET = 8,
    TOWN_QUICK_TYPE_FRAME_BASE = 9,
    TOWN_QUICK_VILLAGE_FRAME_OFFSET = 6,
    TOWN_QUICK_BUILT_TODAY_WIDGET = 300,
    TOWN_QUICK_EMPTY_LABEL_CAPACITY = 20,
    TOWN_QUICK_EMPTY_LABEL_X = 13,
    TOWN_QUICK_EMPTY_LABEL_Y = 117,
    TOWN_QUICK_EMPTY_LABEL_WIDTH = 211,
    TOWN_QUICK_ARMY_LABEL_CAPACITY = 15,
    TOWN_QUICK_INFORMATION_UNKNOWN = 0,
    TOWN_QUICK_INFORMATION_NAMES = 1,
    TOWN_QUICK_INFORMATION_ESTIMATES = 2,
    TOWN_QUICK_INFORMATION_EXACT = 3,
    TOWN_QUICK_DEBUG_INFORMATION = 2
} AdventureTownQuickViewConstant;

typedef enum AdventureBottomHeroViewConstant {
    BOTTOM_HERO_EMPTY_SLOT = -1,
    BOTTOM_HERO_LABEL_BYTES = 6,
    BOTTOM_HERO_MAX_FULL_COUNT = 1999,
    BOTTOM_HERO_COUNT_DIVISOR = 1000,
    BOTTOM_HERO_ICON_WIDTH = 32,
    BOTTOM_HERO_ICON_HEIGHT = 28,
    BOTTOM_HERO_LABEL_HEIGHT = 12,
    BOTTOM_HERO_LABEL_Y_OFFSET = 25,
    BOTTOM_HERO_TOP_LABEL_SHIFT = 2,
    BOTTOM_HERO_TOP_MIN_HEIGHT = 35,
    BOTTOM_HERO_LOWER_MIN_HEIGHT = 37,
    BOTTOM_HERO_GROUP_WIDTH = 45,
    BOTTOM_HERO_CHARACTER_WIDTH = 5,
    BOTTOM_HERO_ABBREVIATED_LABEL_PADDING = 4,
    BOTTOM_HERO_POSITION_COMPONENT_COUNT = 2,
    BOTTOM_HERO_LAYOUT_SLOT_COUNT = 8,
    BOTTOM_HERO_ICON_POSITION_BYTES =
        BOTTOM_HERO_LAYOUT_SLOT_COUNT * BOTTOM_HERO_POSITION_COMPONENT_COUNT,
    BOTTOM_HERO_CREATURE_BOUND_COUNT = 2,
    BOTTOM_HERO_FIRST_ICON_ID = 2002,
    BOTTOM_HERO_FIRST_TEXT_ID = 2101,
} AdventureBottomHeroViewConstant;

typedef enum AdventureLocatorConstant {
    LOCATOR_VISIBLE_COUNT             = 4,
    LOCATOR_PAGE_THRESHOLD            = 5,
    LOCATOR_PAGE_DENOMINATOR_OFFSET   = 4,
    LOCATOR_HERO_WIDGET_BASE          = 100,
    LOCATOR_HERO_WIDGET_STRIDE        = 7,
    LOCATOR_HERO_MOBILITY_OFFSET      = 1,
    LOCATOR_HERO_PORTRAIT_OFFSET      = 2,
    LOCATOR_HERO_MANA_OFFSET          = 3,
    LOCATOR_HERO_IMAGE_OFFSET         = 5,
    LOCATOR_HERO_BORDER_OFFSET        = 6,
    LOCATOR_HERO_SELECT_BASE          = LOCATOR_HERO_WIDGET_BASE + LOCATOR_HERO_IMAGE_OFFSET,
    LOCATOR_HERO_SELECT_1             = LOCATOR_HERO_SELECT_BASE + LOCATOR_HERO_WIDGET_STRIDE,
    LOCATOR_HERO_SELECT_2             = LOCATOR_HERO_SELECT_1 + LOCATOR_HERO_WIDGET_STRIDE,
    LOCATOR_HERO_SELECT_3             = LOCATOR_HERO_SELECT_2 + LOCATOR_HERO_WIDGET_STRIDE,
    LOCATOR_HERO_SCROLL_CONTROL       = 22,
    LOCATOR_TOWN_SCROLL_CONTROL       = 25,
    LOCATOR_HERO_KNOB_CONTROL         = 26,
    LOCATOR_TOWN_KNOB_CONTROL         = 27,
    LOCATOR_TOWN_IMAGE_BASE           = 16,
    LOCATOR_TOWN_IMAGE_1              = LOCATOR_TOWN_IMAGE_BASE + 1,
    LOCATOR_TOWN_IMAGE_2              = LOCATOR_TOWN_IMAGE_1 + 1,
    LOCATOR_TOWN_IMAGE_3              = LOCATOR_TOWN_IMAGE_2 + 1,
    LOCATOR_TOWN_BORDER_BASE          = 32,
    LOCATOR_TOWN_FLAG_BASE            = 300,
    LOCATOR_SELECTED_COLOR            = 0x99,
    LOCATOR_NORMAL_COLOR              = 0x24,
    LOCATOR_HERO_EMPTY_FRAME_BASE     = 1,
    LOCATOR_HERO_DEFAULT_FRAME        = 21,
    LOCATOR_TOWN_EMPTY_FRAME_BASE     = 5,
    LOCATOR_TOWN_TYPE_FRAME_BASE      = 9,
    LOCATOR_TOWN_VILLAGE_FRAME_OFFSET = 6,
    LOCATOR_SCROLL_NO_PAGES_Y         = 232,
    LOCATOR_SCROLL_BASE_Y             = 195,
    LOCATOR_SCROLL_MOUSE_BASE_Y       = LOCATOR_SCROLL_BASE_Y - 1,
    LOCATOR_SCROLL_MOUSE_SPAN         = 92,
    LOCATOR_HERO_SCROLL_SPAN          = 73,
    LOCATOR_TOWN_SCROLL_SPAN          = 74,
    LOCATOR_KNOB_MAX_Y                = LOCATOR_SCROLL_BASE_Y + LOCATOR_HERO_SCROLL_SPAN,
    LOCATOR_HERO_DRAW_LEFT            = 0,
    LOCATOR_SCREEN_LEFT               = 481,
    LOCATOR_SCREEN_TOP                = 177,
    LOCATOR_SCREEN_ROW_HEIGHT         = 32,
    LOCATOR_SCREEN_WIDTH              = 54,
    LOCATOR_SCREEN_HEIGHT             = 30
} AdventureLocatorConstant;

typedef enum AdventureQuickViewPlacementConstant {
    QUICK_VIEW_MIN_X = 30,
    QUICK_VIEW_MIN_Y = ADVENTURE_VIEW_BORDER,
    QUICK_VIEW_RIGHT = 448,
    QUICK_VIEW_BOTTOM = ADVENTURE_VIEW_END,
    HERO_QUICK_VIEW_X_OFFSET = 73,
    HERO_QUICK_VIEW_Y_OFFSET = 72,
    HERO_QUICK_VIEW_WIDTH = 192,
    HERO_QUICK_VIEW_HEIGHT = 190,
    HERO_QUICK_VIEW_RIGHT_X = 256,
    HERO_QUICK_VIEW_BOTTOM_Y = 274,
    TOWN_QUICK_VIEW_X_OFFSET = 89,
    TOWN_QUICK_VIEW_Y_OFFSET = 70,
    TOWN_QUICK_VIEW_WIDTH = 224,
    TOWN_QUICK_VIEW_HEIGHT = 186,
    TOWN_QUICK_VIEW_RIGHT_X = 224,
    TOWN_QUICK_VIEW_BOTTOM_Y = 278
} AdventureQuickViewPlacementConstant;

typedef enum AdventureSpellConstant {
    TRAVEL_SPELL_MOBILITY_COST = 225,
    MINE_GUARDIANS_PER_POWER = 4,
} AdventureSpellConstant;

typedef enum AdventureSaveConstant {
    SAVE_EXTENSION_SIZE = 8,
    SAVE_PATTERN_SIZE = 16,
    SAVE_REQUESTER_X = 131,
    SAVE_REQUESTER_Y = 58,
} AdventureSaveConstant;

typedef enum AdventureBottomViewConstant {
    BOTTOM_VIEW_PANEL_X           = 480,
    BOTTOM_VIEW_PANEL_Y           = 392,
    BOTTOM_VIEW_PANEL_WIDTH       = 143,
    BOTTOM_VIEW_BACKGROUND_WIDTH  = 159,
    BOTTOM_VIEW_PANEL_HEIGHT      = 71,
    BOTTOM_VIEW_BACKGROUND_ID     = 2000,
    BOTTOM_VIEW_FOREGROUND_ID     = 2001,
    BOTTOM_VIEW_TEXT_ID           = 2100,
    BOTTOM_VIEW_TEXT_ID_2         = 2101,
    BOTTOM_VIEW_DRAW_FIRST_WIDGET = 2000,
    BOTTOM_VIEW_DRAW_LAST_WIDGET  = 2200,
    BOTTOM_VIEW_TEXT_BUFFER_SIZE  = 30,
    BOTTOM_VIEW_COUNT_BUFFER_SIZE = 8,
    BOTTOM_VIEW_CENTER_DIVISOR    = 2,
    BOTTOM_VIEW_NO_ENEMY          = -1,
    BOTTOM_VIEW_NO_ANIMATION      = -1
} AdventureBottomViewConstant;

typedef enum AdventureNewTurnViewConstant {
    NEW_TURN_DATE_TEXT_X = 479,
    NEW_TURN_WEEK_TEXT_Y = 424,
    NEW_TURN_DAY_TEXT_Y = 438,
    NEW_TURN_DATE_TEXT_WIDTH = 145,
    NEW_TURN_WEEK_TEXT_HEIGHT = 12,
    NEW_TURN_DAY_TEXT_HEIGHT = 25,
    NEW_TURN_FIRST_DAY = 1,
} AdventureNewTurnViewConstant;

typedef enum AdventureResourceViewConstant {
    RESOURCE_VIEW_TEXT_BASE_Y = 398,
    RESOURCE_VIEW_MULTILINE_HEIGHT = 32,
    RESOURCE_VIEW_LINE_HEIGHT = 6,
    RESOURCE_VIEW_TEXT_HEIGHT = 36,
    RESOURCE_VIEW_GOLD_WIDTH = 76,
    RESOURCE_VIEW_GOLD_HEIGHT = 26,
    RESOURCE_VIEW_ICON_WIDTH = 38,
    RESOURCE_VIEW_ICON_HEIGHT = 32,
    RESOURCE_VIEW_ICON_BOTTOM = 463,
    RESOURCE_VIEW_ICON_BOTTOM_PADDING = 14,
    RESOURCE_VIEW_COUNT_X = 511,
    RESOURCE_VIEW_COUNT_Y = 453,
    RESOURCE_VIEW_COUNT_WIDTH = 80,
    RESOURCE_VIEW_COUNT_HEIGHT = 12,
} AdventureResourceViewConstant;

typedef enum AdventureKingdomViewConstant {
    KINGDOM_VIEW_ENTRY_COUNT = 9,
    KINGDOM_VIEW_CASTLE_ENTRY = 7,
    KINGDOM_VIEW_VILLAGE_ENTRY = 8,
    KINGDOM_VIEW_ICON_X = 481,
    KINGDOM_VIEW_ICON_Y = 393,
    KINGDOM_VIEW_TEXT_X_BASE = 464,
    KINGDOM_VIEW_TEXT_Y_BASE = 395,
    KINGDOM_VIEW_TEXT_WIDTH = 32,
    KINGDOM_VIEW_TEXT_HEIGHT = 12,
    KINGDOM_VIEW_RESOURCE_TEXT_Y = 59,
    KINGDOM_VIEW_TOP_ROW_Y = 28,
    KINGDOM_VIEW_WOOD_TEXT_X = 15,
    KINGDOM_VIEW_MERCURY_TEXT_X = 38,
    KINGDOM_VIEW_ORE_TEXT_X = 61,
    KINGDOM_VIEW_SULFUR_TEXT_X = 85,
    KINGDOM_VIEW_CRYSTAL_TEXT_X = 109,
    KINGDOM_VIEW_GEMS_TEXT_X = 132,
    KINGDOM_VIEW_GOLD_TEXT_X = 123,
    KINGDOM_VIEW_CASTLE_TEXT_X = 27,
    KINGDOM_VIEW_VILLAGE_TEXT_X = 80,
} AdventureKingdomViewConstant;

typedef enum AdventureVisionsConstant {
    VISIONS_RADIUS = 3,
    VISIONS_NO_MONSTER_DISTANCE = 100,
    VISIONS_MESSAGE_BUFFER_SIZE = 200,
    VISIONS_JOIN_COST_MULTIPLIER = 2
} AdventureVisionsConstant;

typedef enum AdventureEnemyTurnViewConstant {
    ENEMY_TURN_HOURGLASS_X = 493,
    ENEMY_TURN_HOURGLASS_Y = 403,
    ENEMY_TURN_HOURGLASS_WIDTH = 118,
    ENEMY_TURN_HOURGLASS_HEIGHT = 51,
    ENEMY_TURN_CREST_X = 495,
    ENEMY_TURN_ANIMATION_X = 559,
    ENEMY_TURN_ANIMATION_Y = 405,
    ENEMY_TURN_ANIMATION_WIDTH = 50,
    ENEMY_TURN_ANIMATION_HEIGHT = 47,
    ENEMY_TURN_CREST_ID = 2002,
    ENEMY_TURN_SAND_ID = 2003,
    ENEMY_TURN_PHASE_ID = 2004,
    ENEMY_TURN_BACKGROUND_Z = 1000,
    ENEMY_TURN_HOURGLASS_Z = 1010,
    ENEMY_TURN_SAND_Z = 1020,
    ENEMY_TURN_CREST_Z = 1030,
    ENEMY_TURN_PHASE_Z = 1040,
    ENEMY_TURN_SAND_FRAME_OFFSET = 11,
    ENEMY_TURN_SAND_FRAME_LIMIT = 20,
    ENEMY_TURN_SAND_RESTART_FRAME = 16,
    ENEMY_TURN_PHASE_FRAME_OFFSET = 1,
    ENEMY_TURN_CREST_SLOT = 0,
    ENEMY_TURN_SAND_SLOT = 1,
    ENEMY_TURN_PHASE_SLOT = 2,
    ENEMY_TURN_ANIMATION_DELAY = 300,
    ENEMY_TURN_PHASE_DELAY = 700
} AdventureEnemyTurnViewConstant;

typedef enum AdventureCloudNeighbor {
    CLOUD_NORTH = 0x01,
    CLOUD_EAST = 0x02,
    CLOUD_SOUTH = 0x04,
    CLOUD_WEST = 0x08,
    CLOUD_NORTH_EAST = 0x10,
    CLOUD_SOUTH_EAST = 0x20,
    CLOUD_SOUTH_WEST = 0x40,
    CLOUD_NORTH_WEST = 0x80,
    CLOUD_LEFT_EDGE = 0xc8,
    CLOUD_RIGHT_EDGE = 0x32,
    CLOUD_TOP_EDGE = 0x91,
    CLOUD_BOTTOM_EDGE = 0x64
} AdventureCloudNeighbor;

typedef enum AdventureQuickInfoObject {
    OBELISK_INDEX_BASE             = 1,
    CRYSTAL_BALL_RADIUS            = 8,
    ROUTE_BEYOND_MOBILITY_FLAG     = 0x100,
    HERO_FRAME_MIRROR_FLAG         = 0x80,
    HERO_FRAME_INDEX_MASK          = 0x7f,
    QUICK_INFO_TEXT_CAPACITY       = 200,
    QUICK_INFO_SAVED_TEXT_CAPACITY = 800,
    QUICK_INFO_X_OFFSET            = 57,
    QUICK_INFO_MIN_X               = QUICK_VIEW_MIN_X,
    QUICK_INFO_WIDTH               = 160,
    QUICK_INFO_RIGHT               = ADVENTURE_VIEW_END,
    QUICK_INFO_RIGHT_X             = QUICK_INFO_RIGHT - QUICK_INFO_WIDTH,
    QUICK_INFO_Y_OFFSET            = 25,
    QUICK_INFO_MIN_Y               = QUICK_VIEW_MIN_Y,
    QUICK_INFO_HEIGHT              = 96,
    QUICK_INFO_BOTTOM              = 448,
    QUICK_INFO_BOTTOM_Y            = QUICK_INFO_BOTTOM - QUICK_INFO_HEIGHT
} AdventureQuickInfoObject;

typedef enum AdventureCheatConstant {
    CHEAT_SEQUENCE_RADIX = 10,
    CHEAT_SEQUENCE_MODULUS = 10000000,
    CHEAT_CREATURES_MODULUS = 100000,
    CHEAT_LOSE_MODULUS = 10000,
    CHEAT_SHORT_MODULUS = 1000,
    CHEAT_CREATURES = 32167,
    CHEAT_WIN = 911,
    CHEAT_LOSE = 1313,
    CHEAT_REVEAL_MAP = 8675309,
    CHEAT_INFO = 411,
    CHEAT_RESOURCE_AMOUNT = 10,
    CHEAT_GOLD_AMOUNT = 1000,
    CHEAT_EXPERIENCE_AMOUNT = 3000,
    CHEAT_PUZZLE_PIECE_AMOUNT = 12,
    CHEAT_BLACK_DRAGON_COUNT = 5,
    CHEAT_REVEAL_CENTER = 30,
    CHEAT_REVEAL_RADIUS = 180
} AdventureCheatConstant;

typedef enum AdventureSiteConstant {
    X_LOC1_ALCHEMIST_TOWER_FRAME_END = 4,
    X_LOC1_ARENA_FRAME_END = 0x48,
    X_LOC2_STABLES_FRAME_END = 5,
    X_LOC2_UNKNOWN_FRAME_END = 10,
    X_LOC2_MERMAID_FRAME_END = 0x2f,
    X_LOC2_SIRENS_FRAME_END = 0x6f,
    X_LOC3_HUT_OF_MAGI_FRAME_END = 0x20,
    X_LOC3_EYE_OF_MAGI_FRAME_END = 0x3b,
    RECRUITMENT_START = 0x48,
    X_LOC1_BARROW_MOUNDS_FRAME_END = 0x4e,
    X_LOC1_EARTH_ALTAR_FRAME_END = 0x70,
    X_LOC1_AIR_ALTAR_FRAME_END = 0x78,
    X_LOC1_FIRE_ALTAR_FRAME_END = 0x81,
    X_LOC1_WATER_ALTAR_FRAME_END = 0x89
} AdventureSiteConstant;

typedef enum AdventurePanelCommand {
    ADVENTURE_CONFIRM_NO          = DIALOG_BUTTON_6,
    PANEL_NEXT_HERO           = 1,
    PANEL_CONTINUE_ROUTE      = 2,
    PANEL_OVERVIEW            = 3,
    PANEL_END_TURN            = 4,
    PANEL_ADVENTURE_OPTIONS   = 5,
    PANEL_CONTROL_OPTIONS     = 6,
    PANEL_SYSTEM_OPTIONS      = 7,
    PANEL_CAST_SPELL          = 8,
    PANEL_RADAR               = 9,
    PANEL_MAP_VIEW            = 10,
    PANEL_HERO_PAGE_PREVIOUS  = 20,
    PANEL_HERO_PAGE_NEXT      = 21,
    PANEL_TOWN_PAGE_PREVIOUS  = 23,
    PANEL_TOWN_PAGE_NEXT      = 24,
    BOTTOM_VIEW_FIRST_MESSAGE = 2000,
    BOTTOM_VIEW_LAST_MESSAGE  = 2200,
    BOTTOM_VIEW_DURATION      = 3000,
    LOCATORS_PER_PAGE         = 5,
    LOCATOR_PAGE_STEP         = 4
} AdventurePanelCommand;

typedef enum AdventureMenuHelp {
    MENU_HELP_NEXT_HERO         = 0,
    MENU_HELP_CONTINUE_ROUTE    = 1,
    MENU_HELP_OVERVIEW          = 2,
    MENU_HELP_END_TURN          = 3,
    MENU_HELP_ADVENTURE_OPTIONS = 4,
    MENU_HELP_CONTROL_OPTIONS   = 5,
    MENU_HELP_SYSTEM_OPTIONS    = 6,
    MENU_HELP_CAST_SPELL        = 7
} AdventureMenuHelp;

typedef enum AdventureAdjacentMonsterConstant {
    ADJACENT_MONSTER_RADIUS = 1,
    ADJACENT_MONSTER_END_OFFSET = 2,
} AdventureAdjacentMonsterConstant;

typedef enum AdventurePuzzleViewConstant {
    PUZZLE_MUSIC = 23,
    PUZZLE_WINDOW_X = ADVENTURE_RADAR_LEFT,
    PUZZLE_WINDOW_Y = ADVENTURE_RADAR_TOP,
    PUZZLE_COORDINATE_OFFSET = 7,
    PUZZLE_ALIGNMENT_DIVISOR = 3,
    PUZZLE_Y_ADJUST_X_FACTOR = 2,
    PUZZLE_Y_ADJUST_Y_FACTOR = 5,
    PUZZLE_PARITY_DIVISOR = 2,
    PUZZLE_FIZZLE_TIME = 220
} AdventurePuzzleViewConstant;

typedef enum AdventurePanelDialogConstant {
    PANEL_CLOSE_WIDGET        = DIALOG_BUTTON_0,
    PANEL_NO_HELP             = -1,
    PANEL_WINDOW_X            = 144,
    PANEL_WINDOW_Y            = 40,
    PANEL_FIRST_WIDGET        = 1,
    PANEL_LAST_WIDGET         = 4,
    PANEL_VIEW_WORLD_HELP     = 0,
    PANEL_VIEW_PUZZLE_HELP    = 1,
    PANEL_SCENARIO_INFO_HELP  = 2,
    PANEL_SEARCH_HELP         = 3,
    PANEL_CLOSE_HELP          = 4,
    PANEL_VIEW_WORLD          = 1,
    PANEL_VIEW_PUZZLE         = 2,
    PANEL_SCENARIO_INFO       = 3,
    PANEL_SEARCH              = 4,
    CONTROL_RESTART           = 101,
    CONTROL_NEW_GAME          = 102,
    CONTROL_MAIN_MENU         = 105,
    CONTROL_SAVE_GAME         = 106,
    CONTROL_RESTART_HELP      = 0,
    CONTROL_NEW_GAME_HELP     = 1,
    CONTROL_SAVE_GAME_HELP    = 2,
    CONTROL_MAIN_MENU_HELP    = 3,
    CONTROL_CLOSE_HELP        = 4,
    CONTROL_CONFIRMATION_SIZE = 200
} AdventurePanelDialogConstant;

typedef enum AdventureSystemOptionsPrivateConstant {
    SYSTEM_OPTIONS_HELP_ACCEPT = 0,
    SYSTEM_OPTIONS_HELP_MUSIC_VOLUME = 1,
    SYSTEM_OPTIONS_HELP_SOUND_VOLUME = 2,
    SYSTEM_OPTIONS_HELP_HERO_SPEED = 3,
    SYSTEM_OPTIONS_HELP_MUSIC_SOURCE = 4,
    SYSTEM_OPTIONS_HELP_SHOW_ROUTE = 5,
    SYSTEM_OPTIONS_HELP_COMPUTER_SPEED = 6,
    SYSTEM_OPTIONS_HELP_INTERFACE = 7,
    SYSTEM_OPTIONS_HELP_VIDEO = 8,
    SYSTEM_OPTIONS_HELP_COLOR_CURSOR = 9,
    SYSTEM_OPTIONS_HELP_FIRST_OPTION = SYSTEM_OPTIONS_HELP_MUSIC_VOLUME,
    SYSTEM_OPTIONS_TEXT_CAPACITY = 120
} AdventureSystemOptionsPrivateConstant;

enum class AdventureMusicQuality : i32 {
    MUSIC_QUALITY_MIDI = 0,
    MUSIC_QUALITY_CD_STEREO = 1,
    MUSIC_QUALITY_CD_OPERA = 2
};
using enum AdventureMusicQuality;

#define ADVMGR_ENVIRONMENT_VOLUME(distance) environmentVolumes[distance]
#define ADVMGR_RADAR_LEFT_FLOAT \
    static_cast<float>(ADVENTURE_RADAR_LEFT)
#define ADVMGR_RADAR_TOP_FLOAT \
    static_cast<float>(ADVENTURE_RADAR_TOP)
#define ADVMGR_LOCATOR_SCROLL_BASE_Y_DOUBLE \
    static_cast<double>(LOCATOR_SCROLL_BASE_Y)
#define ADVMGR_LOCATOR_HERO_SCROLL_SPAN_DOUBLE \
    static_cast<double>(LOCATOR_HERO_SCROLL_SPAN)
#define ADVMGR_LOCATOR_TOWN_SCROLL_SPAN_DOUBLE \
    static_cast<double>(LOCATOR_TOWN_SCROLL_SPAN)
#define ADVMGR_REMOTE_PAYLOAD(packet) (reinterpret_cast<AdventureRemotePayload*>((packet)->payload))


#define ADVMGR_ROUTE_AT(column, row) (*(m_routeMap + column + (row) * MAP_WIDTH))

static const i32 environmentVolumes[ENVIRONMENT_VOLUME_COUNT] = {64, 57, 40, 21, 7, 5, 3, 0};

i32 iThisMaxY = 0;
static i32 s_drawMonsterFrame = 0;
i32 iLastAnimFrame = 0;
i32 giFrameStep = 0;
struct tag_message CDMsg = {};
static i32 s_drawHeroYOffset = 0;
i32 iThisMinY = 0;
static mapCellExtra* s_drawExtra = NULL;
static i32 s_adjacentMonsterEndY = 0;
static b32 s_drawFlipCloud = false;
static i32 s_drawHeroFrame = 0;
static i32 s_drawStoneTile = 0;
static mapCell* s_drawCell = NULL;
static i32 s_adjacentMonsterX = 0;
static i32 s_adjacentMonsterEndX = 0;
static mapCell* s_drawAdjacentCell = NULL;
static i32 s_adjacentMonsterY = 0;
static u16 s_drawGroundTile = 0;
i32 giLimitUpdMaxX = 0;
i32 giLimitUpdMaxY = 0;
b32 bPrefsChanged = false;
i32 giTownPortalChoice = 0;
i8 bComboDraw[COMBO_GRID_CELLS][COMBO_GRID_CELLS] = {};
static b32 s_drawCovered = false;
i32 giLimitUpdMinY = 0;
static mineRecord* s_drawMine = NULL;
static i32 s_adjacentMonsterMinX = 0;
static i32 s_drawCloudFrame = 0;
static i32 s_drawPlayerColor = 0;
struct tag_message USMsg = {};
class heroWindow* cPanel = NULL;
static i32 s_drawPixelY = 0;
static H2EnumStorage<HeroCursorType, i32> s_drawHeroType = 0;
static hero* s_drawHero = NULL;
class heroWindow* townPortalWin = NULL;
static b32 s_drawHasHero = false;
static i32 s_drawAnimationLength = 0;
static i32 s_drawPixelX = 0;
char cArmySizeName[ADVMGR_ARMY_SIZE_NAME_SIZE] = {};
static i32 s_adjacentMonsterMinY = 0;
typedef enum AdvVisitMetadata {
    VISIT_BIT_INDEX_MASK = 0x1f
} AdvVisitMetadata;

advManager::advManager(void) {
    m_groundTiles = NULL;
    m_radarIcon = NULL;
    m_mapOriginX = 0;
    m_mapOriginY = 0;
    m_scrollOffsetX = 0;
    m_scrollOffsetY = 0;
    m_animationTick = 0;
    m_animationFrame = 0;
    m_flagFrameCounter = 0;
    m_pendingCommand = ADVMGR_COMMAND_NONE;
    m_cursorActive = false;
    m_identifyHeroActive = false;
    m_drawHeroShadows = 1;
    m_adventureBorder = NULL;

    i32 index;
    for (index = 0; index < ADVMGR_OBJECT_ICON_COUNT; ++index) {
        m_objectIcons[index] = NULL;
    }
    for (index = 0; index < ADVMGR_HERO_ICON_COUNT; ++index) {
        m_heroIcons[index] = NULL;
    }
    for (index = 0; index < PLAYER_COLOR_COUNT; ++index) {
        m_flagIcons[index] = NULL;
        m_boatFlagIcons[index] = NULL;
    }
    for (index = 0; index < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++index) {
        m_loopingSamples[index] = NULL;
    }
    for (index = 0; index < ADVMGR_CURSOR_SAMPLE_COUNT; ++index) {
        m_cursorSamples[index] = NULL;
    }

    m_radarIcon = NULL;
    m_cloudOverlayIcon = NULL;
    m_boatShadowIcon = NULL;
    m_shadowIcon = NULL;
    m_groundTiles = NULL;
    m_cloudTiles = NULL;
    m_stoneTiles = NULL;
    m_adventureWindow = NULL;
    m_routeMap = NULL;
    m_heroMobilized = false;
    m_unusedTownContextLocked = 0;
    bShowIt = true;
    m_combatMonsterX = COMBAT_MONSTER_NONE;
    m_combatMonsterY = COMBAT_MONSTER_NONE;
    m_animationPhases[ANIMATION_PHASE_COLUMN_0] = ANIMATION_PHASE_COLUMN_0_INITIAL;
    m_animationPhases[ANIMATION_PHASE_COLUMN_1] = ANIMATION_PHASE_COLUMN_1_INITIAL;
    m_animationPhases[ANIMATION_PHASE_COLUMN_2] = ANIMATION_PHASE_COLUMN_2_INITIAL;
    m_animationPhases[ANIMATION_PHASE_COLUMN_3] = ANIMATION_PHASE_COLUMN_3_INITIAL;
    m_mapData = gpGame->GetWorldMapData();
    gMapX = 0;
    gMapY = 0;
    m_cursorFrameCount = 0;
    m_cursorCycle = 0;
    m_cursorTurning = 0;
}

i32 advManager::Open(i32 id) {
    iCurBottomView = BOTTOM_VIEW_NONE;
    m_heroesLogoShown = false;
    bShowIt = false;
    m_adventureBorder = NULL;

    i32 i;
    for (i = 0; i < ADVMGR_BOTTOM_VIEW_WIDGET_COUNT; ++i) {
        m_bottomViewIconWidgets[i] = NULL;
        m_bottomViewTextWidgets[i] = NULL;
    }

    if (m_adventureWindow == NULL) {
        m_adventureWindow = new heroWindow(
            0,
            0,
            "adv_wind.bin"
        );
        if (m_adventureWindow == NULL) {
            MemError();
        }
        m_heroScrollKnob = new iconWidget(
            HERO_KNOB_X,
            LOCATOR_KNOB_Y,
            LOCATOR_KNOB_WIDTH,
            LOCATOR_KNOB_HEIGHT,
            "scroll.icn",
            LOCATOR_KNOB_FRAME,
            ICON_DRAW_NORMAL,
            LOCATOR_HERO_KNOB_CONTROL,
            WIDGET_KIND_ICON_DIRECT,
            1
        );
        if (m_heroScrollKnob == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_heroScrollKnob, -1);
        m_townScrollKnob = new iconWidget(
            TOWN_KNOB_X,
            LOCATOR_KNOB_Y,
            LOCATOR_KNOB_WIDTH,
            LOCATOR_KNOB_HEIGHT,
            "scroll.icn",
            LOCATOR_KNOB_FRAME,
            ICON_DRAW_NORMAL,
            LOCATOR_TOWN_KNOB_CONTROL,
            WIDGET_KIND_ICON_DIRECT,
            1
        );
        if (m_townScrollKnob == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_townScrollKnob, -1);
    }

    if (gbThisNetHumanPlayer[giCurPlayer]) {
        gpMouseManager->SetPointer(
            "advmice.mse",
            0,
            MOUSE_AUTO_CURSOR_TYPE
        );
    } else {
        gpMouseManager->SetPointer(
            "advmice.mse",
            1,
            MOUSE_AUTO_CURSOR_TYPE
        );
    }

    if (m_routeMap == NULL) {
        m_routeMap = new u16[MAP_WIDTH * MAP_HEIGHT];
        if (m_routeMap == NULL) {
            MemError();
        }
    }
    m_routeShown = false;
    gpWindowManager->AddWindow(m_adventureWindow, 0, 1);

    if (m_groundTiles == NULL) {
        m_groundTiles = gpResourceManager->GetTileset(
            "ground32.til"
        );
    }
    if (m_cloudTiles == NULL) {
        m_cloudTiles = gpResourceManager->GetTileset(
            "clof32.til"
        );
    }
    if (m_stoneTiles == NULL) {
        m_stoneTiles = gpResourceManager->GetTileset(
            "ston.til"
        );
    }
    if (m_cloudOverlayIcon == NULL) {
        m_cloudOverlayIcon = gpResourceManager->GetIcon(
            "clop32.icn"
        );
    }

    for (i = 0; i < ADVMGR_OBJECT_ICON_COUNT; ++i) {
        if (strlen(gTilesetFiles[i]) > 1 && m_objectIcons[i] == NULL
            && i != H2EnumIndex(TILESET_MINIHERO) && i != H2EnumIndex(TILESET_OBJNTWRD)) {
            m_objectIcons[i] = gpResourceManager->GetIcon(gTilesetFiles[i]);
        }
    }

    if (m_heroIcons[H2EnumIndex(FACTION_KNIGHT)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_KNIGHT)] = gpResourceManager->GetIcon(
            "kngt32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(FACTION_BARBARIAN)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_BARBARIAN)] = gpResourceManager->GetIcon(
            "barb32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(FACTION_SORCERESS)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_SORCERESS)] = gpResourceManager->GetIcon(
            "sorc32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(FACTION_WARLOCK)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_WARLOCK)] = gpResourceManager->GetIcon(
            "wrlk32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(FACTION_WIZARD)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_WIZARD)] = gpResourceManager->GetIcon(
            "wzrd32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(FACTION_NECROMANCER)] == NULL) {
        m_heroIcons[H2EnumIndex(FACTION_NECROMANCER)] = gpResourceManager->GetIcon(
            "necr32.icn"
        );
    }
    if (m_heroIcons[H2EnumIndex(HERO_TYPE_BOAT)] == NULL) {
        m_heroIcons[H2EnumIndex(HERO_TYPE_BOAT)] = gpResourceManager->GetIcon(
            "boat32.icn"
        );
    }
    if (m_heroIcons[HERO_ICON_FROTH] == NULL) {
        m_heroIcons[HERO_ICON_FROTH] = gpResourceManager->GetIcon(
            "froth.icn"
        );
    }

    gbLoadingMonoIcon = true;
    if (m_shadowIcon == NULL) {
        m_shadowIcon = gpResourceManager->GetIcon(
            "shadow32.icn"
        );
    }
    if (m_boatShadowIcon == NULL) {
        m_boatShadowIcon = gpResourceManager->GetIcon(
            "boatshad.icn"
        );
    }
    gbLoadingMonoIcon = false;

    if (m_flagIcons[PLAYER_COLOR_BLUE] == NULL) {
        m_flagIcons[PLAYER_COLOR_BLUE] = gpResourceManager->GetIcon(
            "b-flag32.icn"
        );
    }
    if (m_flagIcons[PLAYER_COLOR_GREEN] == NULL) {
        m_flagIcons[PLAYER_COLOR_GREEN] = gpResourceManager->GetIcon(
            "g-flag32.icn"
        );
    }
    if (m_flagIcons[PLAYER_COLOR_RED] == NULL) {
        m_flagIcons[PLAYER_COLOR_RED] = gpResourceManager->GetIcon(
            "r-flag32.icn"
        );
    }
    if (m_flagIcons[PLAYER_COLOR_YELLOW] == NULL) {
        m_flagIcons[PLAYER_COLOR_YELLOW] = gpResourceManager->GetIcon(
            "y-flag32.icn"
        );
    }
    if (m_flagIcons[PLAYER_COLOR_ORANGE] == NULL) {
        m_flagIcons[PLAYER_COLOR_ORANGE] = gpResourceManager->GetIcon(
            "o-flag32.icn"
        );
    }
    if (m_flagIcons[PLAYER_COLOR_PURPLE] == NULL) {
        m_flagIcons[PLAYER_COLOR_PURPLE] = gpResourceManager->GetIcon(
            "p-flag32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_BLUE] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_BLUE] = gpResourceManager->GetIcon(
            "b-bflg32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_GREEN] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_GREEN] = gpResourceManager->GetIcon(
            "g-bflg32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_RED] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_RED] = gpResourceManager->GetIcon(
            "r-bflg32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_YELLOW] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_YELLOW] = gpResourceManager->GetIcon(
            "y-bflg32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_ORANGE] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_ORANGE] = gpResourceManager->GetIcon(
            "o-bflg32.icn"
        );
    }
    if (m_boatFlagIcons[PLAYER_COLOR_PURPLE] == NULL) {
        m_boatFlagIcons[PLAYER_COLOR_PURPLE] = gpResourceManager->GetIcon(
            "p-bflg32.icn"
        );
    }

    gbLoadingMonoIcon = true;
    if (m_radarIcon == NULL) {
        m_radarIcon = gpResourceManager->GetIcon(
            "radar.icn"
        );
    }
    gbLoadingMonoIcon = false;

    for (i = 0; i < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++i) {
        m_loopingSamples[i] = NULL;
    }
    for (i = 0; i < ADVMGR_ACTIVE_SOUND_COUNT; ++i) {
        m_activeSounds[i].soundId = ADVMGR_ENVIRONMENT_SOUND_NONE;
        m_activeSounds[i].distance = ENVIRONMENT_SOUND_FAR_DISTANCE;
        m_activeSoundMask = 0;
    }

    GetCursorSampleSet(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)]);
    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        gpGame->TurnOnAIMusic();
        SetNoDialogMenus(false);
    } else {
        SetNoDialogMenus(true);
    }

    glTimers[0] = KBTickCount() + TIMER_DELAY;
    ConfigVolumeLevel savedVolume = gConfig.soundVolume;
    if (gConfig.soundVolume != CONFIG_VOLUME_MUTED) {
        gConfig.soundVolume = CONFIG_VOLUME_MAX;
    }
    SetInitialMapOrigin();

    bShowIt = gbThisNetHumanPlayer[giCurPlayer];
    i32 savedPlayer = giCurPlayer;
    b32 savedShowIt = bShowIt;
    giCurPlayer = giCurWatchPlayer;
    gpCurPlayer = &gpGame->m_players[giCurPlayer];
    bShowIt = true;
    RedrawAdvScreen(1, false);
    giCurPlayer = savedPlayer;
    bShowIt = savedShowIt;
    gpCurPlayer = &gpGame->m_players[giCurPlayer];
    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        gpGame->ShowComputerScreen();
    }
    KBChangeMenu(hmnuAdv);
    ForceNewHover();
    gpWindowManager->FadeScreen(FADE_IN, FADE_SPEED_STANDARD, gPalette);
    giBottomViewOverride = BOTTOM_VIEW_NONE;
    gConfig.soundVolume = savedVolume;
    gpSoundManager->AdjustSoundVolumes();
    m_messageMask = BASE_MANAGER_ACCEPT_ADVENTURE;
    m_priority = id;
    m_active = true;
    strcpy(m_name, "advManager");
    return 0;
}

void advManager::Close(void) {

    ClearBottomView();
    gpMouseManager->SetPointer(-1);
    if (!bEnteringTown || gConfig.useOpera != CONFIG_OPERA_DISABLED
        || gConfig.musicSource == CONFIG_MUSIC_SOURCE_MIDI) {
        gpSoundManager->SwitchAmbientMusic(-1);
        gpSoundManager->StopAllSamples(true);
    } else {
        gpSoundManager->StopAllSamples(false);
    }
    if (m_adventureBorder != NULL) {
        H2_FREE(m_adventureBorder);
        m_adventureBorder = NULL;
    }

    i32 index;
    if (gAdvDisposeLevel <= ADV_DISPOSE_PARTIAL) {
        for (index = 0; index < ADVMGR_OBJECT_ICON_COUNT; ++index) {
            if (m_objectIcons[index] != NULL) {
                gpResourceManager->Dispose(m_objectIcons[index]);
            }
            m_objectIcons[index] = NULL;
        }
    }
    if (gAdvDisposeLevel <= ADV_DISPOSE_NONE) {
        gpResourceManager->Dispose(m_radarIcon);
        m_radarIcon = NULL;
        gpResourceManager->Dispose(m_cloudOverlayIcon);
        m_cloudOverlayIcon = NULL;
        for (index = 0; index < ADVMGR_HERO_ICON_COUNT; ++index) {
            gpResourceManager->Dispose(m_heroIcons[index]);
            m_heroIcons[index] = NULL;
        }
        gpResourceManager->Dispose(m_shadowIcon);
        m_shadowIcon = NULL;
        gpResourceManager->Dispose(m_boatShadowIcon);
        m_boatShadowIcon = NULL;
        for (index = 0; index < PLAYER_COLOR_COUNT; ++index) {
            gpResourceManager->Dispose(m_flagIcons[index]);
            m_flagIcons[index] = NULL;
            gpResourceManager->Dispose(m_boatFlagIcons[index]);
            m_boatFlagIcons[index] = NULL;
        }
        gpResourceManager->Dispose(m_groundTiles);
        m_groundTiles = NULL;
        gpResourceManager->Dispose(m_cloudTiles);
        m_cloudTiles = NULL;
        gpResourceManager->Dispose(m_stoneTiles);
        m_stoneTiles = NULL;
    }
    for (index = 0; index < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++index) {
        if (m_loopingSamples[index] != NULL) {
            gpResourceManager->Dispose(m_loopingSamples[index]);
        }
        m_loopingSamples[index] = NULL;
    }
    for (index = 0; index < ADVMGR_CURSOR_SAMPLE_COUNT; ++index) {
        gpResourceManager->Dispose(m_cursorSamples[index]);
        m_cursorSamples[index] = NULL;
    }
    gpWindowManager->RemoveWindow(m_adventureWindow);
    delete m_adventureWindow;
    m_adventureWindow = NULL;
    if (m_routeMap != NULL) {
        delete[] m_routeMap;
    }
    m_routeMap = NULL;
    iCurBottomView = BOTTOM_VIEW_NONE;
    m_active = false;
}

void advManager::GetCursorSampleSet(ConfigWalkSpeed walkSpeed) {
    CursorSampleSet cursorSampleSet =
        walkSpeed >= CONFIG_WALK_SPEED_SLOW ? CURSOR_SAMPLE_FAST_SET : CURSOR_SAMPLE_SLOW_SET;
    i32 suffixSample[ADVMGR_CURSOR_SAMPLE_COUNT] = {0, 3, 5, 3, 4, 5, 6, 3, 3};
    for (i32 index = 0; index < ADVMGR_CURSOR_SAMPLE_COUNT; ++index) {
        sprintf(
            gText,
            "wsnd%1d%1d.82M",
            H2EnumIndex(cursorSampleSet),
            suffixSample[index]
        );
        m_cursorSamples[index] = gpResourceManager->GetSample(gText);
        m_cursorSamples[index]->m_playbackData.volume = CURSOR_SAMPLE_VOLUME;
        m_cursorSamples[index]->m_playbackData.channelType = CURSOR_SAMPLE_CHANNEL;
    }
}

class mapCell* advManager::DoAdvCommand(void) {
    mapCell* eventCellState = NULL;
    bchar bMoveStopped = false;
    b32 routeWasShown;
    hero* selectedHero;
    town* viewTown;
    tag_message messageValue;
    i32 outOfMobility;
    bchar newHover = false;
    i32 pathIndex;
    i32 adjacentMonster;
    if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        selectedHero = NULL;
    } else {
        selectedHero = &gpGame->m_heroRecs[gpCurPlayer->m_currentHero];
    }

    switch (m_pendingCommand) {
        case ADVMGR_COMMAND_MOVE_TO:
            if (selectedHero == NULL) {
                break;
            }
            selectedHero->m_destinationX = m_commandTargetX,
            selectedHero->m_destinationY = m_commandTargetY;
            goto continue_route;
        case ADVMGR_COMMAND_CONTINUE_ROUTE:
        continue_route:
            if (selectedHero == NULL) {
                break;
            }
            if (selectedHero->m_destinationX == HERO_DESTINATION_NONE
                || selectedHero->m_destinationY == HERO_DESTINATION_NONE) {
                break;
            }
            gpSearchArray->BuildPath(
                selectedHero->m_x,
                selectedHero->m_y,
                selectedHero->m_destinationX,
                selectedHero->m_destinationY,
                ROUTE_PATH_COST_LIMIT
            );
            if (gpSearchArray->m_pathLength > 0) {
                routeWasShown = m_routeShown;
                MobilizeCurrHero(true);
                if (gConfig.showRoute || routeWasShown) {
                    ShowRoute(false, false, false);
                } else {
                    if (m_routeShown && m_pendingCommand != ADVMGR_COMMAND_CONTINUE_ROUTE) {
                        HideRoute(true, false, true);
                    }
                }
                gpMouseManager->HideColorPointer();
                gpInputManager->Flush();

                pathIndex = gpSearchArray->m_pathLength - 1;
                for (; pathIndex >= 0; --pathIndex) {
                    eventCellState = MoveHero(
                        static_cast<MapDirection>(
                            gpSearchArray->m_storage.directions[pathIndex]
                        ),
                        pathIndex == 0,
                        &TrigX,
                        &TrigY,
                        &outOfMobility,
                        false,
                        &adjacentMonster,
                        false
                    );
                    UpdateHeroLocator(-1, true, true);
                    if (eventCellState != NULL) {
                        break;
                    }
                    if (outOfMobility || adjacentMonster || gbHitEvent) {
                        goto movement_done;
                    }
                    messageValue = gpInputManager->GetEvent();
                    while (messageValue.type != MESSAGE_NONE) {
                        if (messageValue.type == MESSAGE_KEY_DOWN
                            || messageValue.type == MESSAGE_LEFT_BUTTON_DOWN
                            || messageValue.type == MESSAGE_RIGHT_BUTTON_DOWN
                            || messageValue.type == MESSAGE_WIDGET) {
                            bMoveStopped = true;
                            StopCursor(1);
                            goto movement_done;
                        }
                        Process1WindowsMessage();
                        messageValue = gpInputManager->GetEvent();
                    }
                }

            movement_done:
                if ((pathIndex <= 0
                     && selectedHero->m_x == selectedHero->m_destinationX
                     && selectedHero->m_y == selectedHero->m_destinationY)
                    || (bMoveStopped && !gConfig.showRoute) || eventCellState != NULL) {
                    HideRoute(true, true, true);
                } else if (m_pendingCommand == ADVMGR_COMMAND_CONTINUE_ROUTE || gConfig.showRoute) {
                    ShowRoute(false, true, true);
                }
                while (gpMouseManager->m_hideCount != 0) {
                    gpMouseManager->ShowColorPointer();
                }
                gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
                UpdBottomView(true, true, true);
                if (eventCellState != NULL) {
                    StopCursor(1);
                    DoEvent(eventCellState, TrigX, TrigY);
                    eventCellState = NULL;
                }
                Reseed(0, 0);
                newHover = true;
                CheckDimHero();
            }
            break;

        case ADVMGR_COMMAND_OCCUPIED_TOWN_VIEW:
            DemobilizeCurrHero();
            gpMouseManager->SetPointer(0);
            viewTown = gpGame->GetTown(selectedHero->m_locationMetadata);
            viewTown->View(false);
            eventCellState = NULL;
            break;

        case ADVMGR_COMMAND_TOWN_VIEW:
            DemobilizeCurrHero();
            gpMouseManager->SetPointer(0);
            eventCellState = GetCell(
                gpGame->m_castleRecs[gpCurPlayer->m_currentTown].m_x,
                gpGame->m_castleRecs[gpCurPlayer->m_currentTown].m_y
            );
            gpGame->m_castleRecs[gpCurPlayer->m_currentTown].View(false);
            eventCellState = NULL;
            break;

        case ADVMGR_COMMAND_HERO_VIEW:
            if (selectedHero == NULL) {
                break;
            }
            gpMouseManager->SetPointer(0);
            TrimLoopingSounds(0);
            HeroView(gpCurPlayer->m_currentHero, false, false);
            RedrawAdvScreen(1, false);
            gpWindowManager->FadeScreen(FADE_IN, FADE_SPEED_STANDARD, NULL);
            break;

        case ADVMGR_COMMAND_SELECT_HERO:
            SetHeroContext(
                GetCell(m_mapOriginX + m_hoverCellX, m_mapOriginY + m_hoverCellY)
                    ->m_objectMetadata,
                false
            );
            break;

        case ADVMGR_COMMAND_SELECT_TOWN:
            SetTownContext(GetCell(m_mapOriginX + m_hoverCellX, m_mapOriginY + m_hoverCellY)
                               ->m_objectMetadata);
            break;

        case ADVMGR_COMMAND_NONE:
            break;
    }

    m_pendingCommand = ADVMGR_COMMAND_NONE;
    m_hoverCellY = CURSOR_INVALID_POSITION;
    m_hoverCellX = CURSOR_INVALID_POSITION;
    if (newHover) {
        ForceNewHover();
    }
    return eventCellState;
}

void advManager::CheckSetEvilInterface(b32 redraw, i32 player) {
    b32 shouldChange;
    i32 translationIndex;
    b32 savedShowIt;
    tag_message message;

    if (player == -1) {
        player = giCurWatchPlayer;
    }

    shouldChange = false;
    if (gConfig.evilInterfaceUsage == INTERFACE_EVIL && !gbUseEvilInterface) {
        shouldChange = true;
    } else if (gConfig.evilInterfaceUsage == INTERFACE_GOOD && gbUseEvilInterface) {
        shouldChange = true;
    } else if (gConfig.evilInterfaceUsage == INTERFACE_AUTO
               && gbUseEvilInterface != gpGame->m_players[player].m_evilInterface) {
        shouldChange = true;
    }

    if (shouldChange) {
    gbUseEvilInterface = 1 - gbUseEvilInterface;
        if (redraw) {
            message.type = MESSAGE_WIDGET;
            message.payload.widget.command = WIDGET_COMMAND_REPLACE_ICON;
            for (translationIndex = 0; translationIndex < KB_INTERFACE_TYPE_COUNT;
                 ++translationIndex) {
                message.payload.widget.id = gpResourceManager->MakeId(
                    cEvilTranslate[translationIndex][1 - gbUseEvilInterface],
                    0
                );
                message.payload.widget.data.value = gpResourceManager->MakeId(
                    cEvilTranslate[translationIndex][gbUseEvilInterface],
                    0
                );
                m_adventureWindow->BroadcastMessage(message);
            }
            savedShowIt = bShowIt;
            bShowIt = true;
            RedrawAdvScreen(1, true);
            bShowIt = savedShowIt;
        }
    }
}

MessageDispatchResult advManager::Main(struct tag_message& message) {
    MessageDispatchResult result;
    i32 quit;
    i32 commandValue;
    i32 unusedMouseX [[maybe_unused]];
    i32 unusedMouseY [[maybe_unused]];
    i32 town;
    mapCell* evtCell;
    MapDirection direction;
    hero* currentHero;
    i32 helpId;
    hero* curHero;
    i32 outOfMobility;
    i32 adjacentMonster;
    i32 curMusic;

    if (glTimers[0] < KBTickCount() && ComboDraw(true)) {
        UpdateScreen(true, false);
    }
    if (gbGameOver) {
        message.type = MESSAGE_EXECUTIVE;
        message.payload.executive.command = EXECUTIVE_COMMAND_TERMINATE_LOOP;
        return MESSAGE_DISPATCH_FORWARD;
    }

    CheckHandleNet();
    if (!gbThisNetGotAdventureControl) {
        return CheckHandleNetPlayerWait(message, false);
    }
    if (!gbHumanPlayer[giCurPlayer]) {
        gpPhilAI->DoAI(giCurPlayer);
        gpGame->NextPlayer();
        return MESSAGE_DISPATCH_CONSUME;
    }
    if (giScreenScroll && gbForegroundApp) {
        CheckScreenScroll();
    }
    if (gConfig.musicVolume != CONFIG_VOLUME_MUTED && giForceSwitchMusic > 0
        && KBTickCount() - giForceSwitchMusic > FORCED_MUSIC_DELAY) {
        giForceSwitchMusic = -1;
        curMusic = gpSoundManager->m_musicTrack;
        if (curMusic == WAIT_AMBIENT_MUSIC) {
            gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
        }
        SetEnvironmentOrigin(
            m_mapOriginX + VIEW_CENTER_CELL,
            m_mapOriginY + VIEW_CENTER_CELL,
            true
        );
    }

    result = MESSAGE_DISPATCH_CONSUME;
    quit = 0;
    evtCell = NULL;
    if (message.type != MESSAGE_NONE) {
        switch (message.type) {
            case MESSAGE_WIDGET:
                switch (message.payload.widget.command) {
                    case WIDGET_NOTIFY_DESELECT:
                        if (!(
                                (H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))
                            )) {
                            result =
                                ProcessDeSelect(&message, &quit, &evtCell);
                        }
                        break;
                    case WIDGET_NOTIFY_SELECT:
                    case WIDGET_NOTIFY_RIGHT_CLICK:
                        if ((H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                            helpId = PANEL_NO_HELP;
                            switch (message.payload.widget.id) {
                                case PANEL_NEXT_HERO:
                                    helpId = MENU_HELP_NEXT_HERO;
                                    break;
                                case PANEL_CONTINUE_ROUTE:
                                    helpId = MENU_HELP_CONTINUE_ROUTE;
                                    break;
                                case PANEL_OVERVIEW:
                                    helpId = MENU_HELP_OVERVIEW;
                                    break;
                                case PANEL_END_TURN:
                                    helpId = MENU_HELP_END_TURN;
                                    break;
                                case PANEL_ADVENTURE_OPTIONS:
                                    helpId = MENU_HELP_ADVENTURE_OPTIONS;
                                    break;
                                case PANEL_CONTROL_OPTIONS:
                                    helpId = MENU_HELP_CONTROL_OPTIONS;
                                    break;
                                case PANEL_SYSTEM_OPTIONS:
                                    helpId = MENU_HELP_SYSTEM_OPTIONS;
                                    break;
                                case PANEL_CAST_SPELL:
                                    helpId = MENU_HELP_CAST_SPELL;
                                    break;
                            }
                            if (helpId >= 0) {
                                NormalDialog(gAdvMenuHelp[helpId], NORMAL_DIALOG_QUICK_VIEW);
                                break;
                            }
                        }
                        result = ProcessSelect(&message, &evtCell);
                        break;
                }
                break;
            case MESSAGE_MOUSE_MOVE:
                result =
                    ProcessHover(message.payload.mouse.screenX, message.payload.mouse.screenY);
                break;
            case MESSAGE_KEY_DOWN:
                direction = MAP_DIRECTION_NONE;
                if (gpCurPlayer->CurrentHero() != INVALID_HERO) {
                    curHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
                } else {
                    curHero = NULL;
                }
                if (giDebugLevel < 1
                    && (message.payload.keyboard.keyCode == INPUT_SCAN_F3
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F4
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F5
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F6
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F7
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F8
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F9
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F10
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F11
                        || message.payload.keyboard.keyCode == INPUT_SCAN_F12)) {
                    break;
                }

                switch (message.payload.keyboard.keyCode) {
                    case INPUT_SCAN_F2:
                        CreateColorTables();
                        PopNetBox(NULL, -1);
                        break;
                    case INPUT_SCAN_F6:
                        gpGame->CheckHeroConsistency();
                        break;
                    case INPUT_SCAN_F7:
                        gpCurPlayer->m_bonusPuzzlePieces += CHEAT_PUZZLE_PIECE_AMOUNT;
                        if (curHero != NULL) {
                            GiveExperience(curHero, CHEAT_EXPERIENCE_AMOUNT, true);
                        }
                        break;
                    case INPUT_SCAN_F8:
                        break;
                    case INPUT_SCAN_F9:
                        for (commandValue = 0; commandValue < H2EnumIndex(RES_COUNT); ++commandValue) {
                            gpCurPlayer->m_resources[commandValue] +=
                                (commandValue == H2EnumIndex(RES_GOLD) ? CHEAT_GOLD_AMOUNT : CHEAT_RESOURCE_AMOUNT);
                        }
                        break;
                    case INPUT_SCAN_0:
                        commandValue = 0;
                        goto process_cheat_digit;
                    case INPUT_SCAN_1:
                        commandValue = 1;
                        goto process_cheat_digit;
                    case INPUT_SCAN_2:
                        commandValue = 2;
                        goto process_cheat_digit;
                    case INPUT_SCAN_3:
                        commandValue = 3;
                        goto process_cheat_digit;
                    case INPUT_SCAN_4:
                        commandValue = 4;
                        goto process_cheat_digit;
                    case INPUT_SCAN_5:
                        commandValue = 5;
                        goto process_cheat_digit;
                    case INPUT_SCAN_6:
                        commandValue = 6;
                        goto process_cheat_digit;
                    case INPUT_SCAN_7:
                        commandValue = 7;
                        goto process_cheat_digit;
                    case INPUT_SCAN_8:
                        commandValue = 8;
                        goto process_cheat_digit;
                    case INPUT_SCAN_9:
                        commandValue = 9;
                        goto process_cheat_digit;
                    process_cheat_digit:
                        currentHero = NULL;
                        if (gpCurPlayer->CurrentHero() != INVALID_HERO) {
                            currentHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
                        }
                        giCheatSeq =
                            giCheatSeq * CHEAT_SEQUENCE_RADIX % CHEAT_SEQUENCE_MODULUS + commandValue;
                        if (!gbRemoteOn) {
                            if (giCheatSeq % CHEAT_CREATURES_MODULUS == CHEAT_CREATURES
                                && currentHero != NULL) {
                                gpGame->m_cheated = true;
                                if (gbInCampaign) {
                                    gpGame->m_campaignCheated = 1;
                                }
                                gpGame->GiveArmy(
                                    &currentHero->m_army,
                                    CREATURE_BLACK_DRAGON,
                                    CHEAT_BLACK_DRAGON_COUNT,
                                    -1
                                );
                                UpdBottomView(true, true, true);
                            }
                            if (giCheatSeq % CHEAT_SHORT_MODULUS == CHEAT_WIN) {
                                gpGame->m_cheated = true;
                                if (gbInCampaign) {
                                    gpGame->m_campaignCheated = 1;
                                }
                                CheckEndGame(END_GAME_FORCE_VICTORY, false);
                            }
                            if (giCheatSeq % CHEAT_LOSE_MODULUS == CHEAT_LOSE) {
                                gpGame->m_cheated = true;
                                CheckEndGame(END_GAME_FORCE_DEFEAT, false);
                            }
                        }
                        if (giCheatSeq % CHEAT_SEQUENCE_MODULUS == CHEAT_REVEAL_MAP) {
                            gpGame->m_cheated = true;
                            if (gbInCampaign) {
                                gpGame->m_campaignCheated = 1;
                            }
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_BLUE,
                                CHEAT_REVEAL_RADIUS
                            );
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_GREEN,
                                CHEAT_REVEAL_RADIUS
                            );
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_RED,
                                CHEAT_REVEAL_RADIUS
                            );
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_YELLOW,
                                CHEAT_REVEAL_RADIUS
                            );
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_ORANGE,
                                CHEAT_REVEAL_RADIUS
                            );
                            gpGame->SetVisibility(
                                CHEAT_REVEAL_CENTER,
                                CHEAT_REVEAL_CENTER,
                                PLAYER_COLOR_PURPLE,
                                CHEAT_REVEAL_RADIUS
                            );
                            Reseed(0, 0);
                            UpdateRadar(1, false);
                            CompleteDraw(false);
                            UpdateScreen(false, false);
                        }
                        if (giCheatSeq % CHEAT_SHORT_MODULUS == CHEAT_INFO) {
                            sprintf(
                                gText,
                                "Coordinates at top left corner of view:\n\n  X: %d\n  Y: %d",
                                m_mapOriginX,
                                m_mapOriginY
                            );
                            NormalDialog(gText, NORMAL_DIALOG_INFO);
                        }
                        break;
                    case INPUT_SCAN_ESCAPE:
                        break;
                    case INPUT_SCAN_NUMPAD_8:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_NORTH, false);
                        } else {
                            direction = MAP_DIRECTION_NORTH;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_9:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_NORTH_EAST, false);
                        } else {
                            direction = MAP_DIRECTION_NORTH_EAST;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_6:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_EAST, false);
                        } else {
                            direction = MAP_DIRECTION_EAST;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_3:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_SOUTH_EAST, false);
                        } else {
                            direction = MAP_DIRECTION_SOUTH_EAST;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_2:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_SOUTH, false);
                        } else {
                            direction = MAP_DIRECTION_SOUTH;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_1:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_SOUTH_WEST, false);
                        } else {
                            direction = MAP_DIRECTION_SOUTH_WEST;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_4:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_WEST, false);
                        } else {
                            direction = MAP_DIRECTION_WEST;
                        }
                        break;
                    case INPUT_SCAN_NUMPAD_7:
                        if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                            ScreenScroll(MAP_DIRECTION_NORTH_WEST, false);
                        } else {
                            direction = MAP_DIRECTION_NORTH_WEST;
                        }
                        break;
                    case INPUT_SCAN_C:
                        CheckCastSpell();
                        break;
                    case INPUT_SCAN_D:
                        ProcessSearch(-1, -1);
                        break;
                    case INPUT_SCAN_P:
                        ViewPuzzle();
                        break;
                    case INPUT_SCAN_V:
                        ViewWorld(SPELL_VIEW_ALL, false, false);
                        break;
                    case INPUT_SCAN_N:
                        commandValue = 'e';
                        strcpy(
                            gText,
                            localization::Tr("adventure.confirm.restart")
                        );
                        goto confirm_game_command;
                    case INPUT_SCAN_L:
                        commandValue = 'f';
                        strcpy(
                            gText,
                            localization::Tr("adventure.confirm.load_new_game")
                        );
                        goto confirm_game_command;
                    case INPUT_SCAN_Q:
                        commandValue = 'i';
                        strcpy(
                            gText,
                            localization::Tr("adventure.confirm.quit")
                        );
                        goto confirm_game_command;
                    confirm_game_command:
                        quit = 1;
                        NormalDialog(gText, NORMAL_DIALOG_CONFIRM);
                        if (gpWindowManager->m_dialogResult == ADVENTURE_CONFIRM_NO) {
                            quit = 0;
                        } else {
                            gGameCommand = commandValue;
                        }
                        break;
                    case INPUT_SCAN_S:
                        SaveGame();
                        break;
                    case INPUT_SCAN_I:
                        if (gbInCampaign) {
                            SetEnvironmentOrigin(
                                ENVIRONMENT_ORIGIN_NONE,
                                ENVIRONMENT_ORIGIN_NONE,
                                true
                            );
                            gpGame->ShowCampaignInfo(true, 0);
                            SetEnvironmentOrigin(
                                m_mapOriginX + VIEW_CENTER_CELL,
                                m_mapOriginY + VIEW_CENTER_CELL,
                                true
                            );
                            RedrawAdvScreen(1, false);
                            gpSoundManager->SwitchAmbientMusic(
                                giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]
                            );
                        } else if (xIsPlayingExpansionCampaign) {
                            SetEnvironmentOrigin(
                                ENVIRONMENT_ORIGIN_NONE,
                                ENVIRONMENT_ORIGIN_NONE,
                                true
                            );
                            xCampaign.ShowInfo(true, 0);
                            SetEnvironmentOrigin(
                                m_mapOriginX + VIEW_CENTER_CELL,
                                m_mapOriginY + VIEW_CENTER_CELL,
                                true
                            );
                            RedrawAdvScreen(1, false);
                            gpSoundManager->SwitchAmbientMusic(
                                giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]
                            );
                        } else {
                            gpGame->ShowScenInfo();
                        }
                        break;
                    case INPUT_SCAN_T:
                        if (gpCurPlayer->m_townCount >= 0) {
                            if (gpCurPlayer->CurrentTown() == TOWN_ID_NONE) {
                                town = gpCurPlayer->m_townIds[0];
                            } else {
                                town = 0;
                                for (commandValue = 0;
                                     commandValue < gpCurPlayer->m_townCount;
                                     ++commandValue) {
                                    if (gpCurPlayer->CurrentTown()
                                        == gpCurPlayer->m_townIds[commandValue]) {
                                        if (commandValue == gpCurPlayer->m_townCount - 1) {
                                            town = gpCurPlayer->m_townIds[0];
                                        } else {
                                            town =
                                                gpCurPlayer->m_townIds[commandValue + 1];
                                        }
                                    }
                                }
                            }
                            SetTownContext(town);
                        }
                        break;
                    case INPUT_SCAN_H:
                        SetHeroContext(gpCurPlayer->NextHero(false), false);
                        break;
                    case INPUT_SCAN_ENTER:
                        if (gpCurPlayer->CurrentTown() != TOWN_ID_NONE) {
                            m_pendingCommand = ADVMGR_COMMAND_TOWN_VIEW;
                            DoAdvCommand();
                        } else {
                            if (gpCurPlayer->CurrentHero() != INVALID_HERO) {
                                m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                                DoAdvCommand();
                            }
                        }
                        break;
                }

                if (gpCurPlayer->m_currentHero != INVALID_HERO
                    && direction >= MAP_DIRECTION_NORTH) {
                    HideRoute(true, true, true);
                    gpMouseManager->HideColorPointer();
                    evtCell = MoveHero(
                        direction,
                        1,
                        &TrigX,
                        &TrigY,
                        &outOfMobility,
                        false,
                        &adjacentMonster,
                        false
                    );
                    UpdateHeroLocator(-1, true, true);
                    while (gpMouseManager->m_hideCount != 0) {
                        gpMouseManager->ShowColorPointer();
                    }
                    gpSoundManager->SwitchAmbientMusic(
                        giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]
                    );
                    if (evtCell != NULL) {
                        StopCursor(1);
                        DoEvent(evtCell, TrigX, TrigY);
                        evtCell = NULL;
                    }
                    Reseed(0, 0);
                    ForceNewHover();
                    UpdBottomView(true, true, true);
                    CheckDimHero();
                }
                break;
        }
    }

    if (evtCell != NULL) {
        DoEvent(evtCell, TrigX, TrigY);
    }
    if (gbGameOver || quit == 1 || giMenuCommand != -1) {
        message.type = MESSAGE_EXECUTIVE;
        message.payload.executive.command = EXECUTIVE_COMMAND_TERMINATE_LOOP;
        return MESSAGE_DISPATCH_FORWARD;
    }
    return result;
}

void advManager::Reseed(i32, i32) {
    giSeedingValid = false;
}

MessageDispatchResult
advManager::ProcessSelect(struct tag_message* message, class mapCell** eventCell) {
    i32 iPage;
    i32 mouseX;
    i32 selectedId;
    i32 mouseY;
    i32 objectIdIndex;
    b32 visible;
    mapCell* theCell;
    tag_message radarMessage;
    float fScale;
    tag_message inputMessage;
    b32 mobileResult;
    hero* currentHero;

    visible = true;
    mouseX = message->payload.mouse.screenX;
    mouseY = message->payload.mouse.screenY;

    switch (message->payload.widget.id) {
        case LOCATOR_HERO_SELECT_BASE:
        case LOCATOR_HERO_SELECT_1:
        case LOCATOR_HERO_SELECT_2:
        case LOCATOR_HERO_SELECT_3: {
            iPage = (message->payload.widget.id - LOCATOR_HERO_SELECT_BASE)
                        / LOCATOR_HERO_WIDGET_STRIDE;
            if (iPage >= gpCurPlayer->m_heroCount) {
                break;
            }
            selectedId = gpCurPlayer->m_heroIds[gpCurPlayer->m_heroLocatorPage + iPage];
            if ((H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                HeroQuickView(selectedId, iPage, -1, -1);
            } else {
                if (selectedId == gpCurPlayer->CurrentHero()) {
                    m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                    DoAdvCommand();
                } else {
                    HideRoute(true, false, true);
                    SetHeroContext(selectedId, false);
                }
            }
            break;
        }
        case LOCATOR_TOWN_IMAGE_BASE:
        case LOCATOR_TOWN_IMAGE_1:
        case LOCATOR_TOWN_IMAGE_2:
        case LOCATOR_TOWN_IMAGE_3: {
            selectedId = gpCurPlayer->m_townIds
                                  [gpCurPlayer->m_townLocatorPage + message->payload.widget.id
                                   - LOCATOR_TOWN_IMAGE_BASE];
            if ((H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                TownQuickView(
                    selectedId,
                    message->payload.widget.id - LOCATOR_TOWN_IMAGE_BASE,
                    -1,
                    -1
                );
            } else {
                HideRoute(true, false, true);
                if (selectedId == gpCurPlayer->CurrentTown()) {
                    m_pendingCommand = ADVMGR_COMMAND_TOWN_VIEW;
                    *eventCell = DoAdvCommand();
                } else {
                    SetTownContext(selectedId);
                }
            }
            break;
        }
        case LOCATOR_HERO_KNOB_CONTROL:
            DoHeroKnob();
            break;
        case LOCATOR_HERO_SCROLL_CONTROL: {
            mouseY -= LOCATOR_SCROLL_MOUSE_BASE_Y;
            if (gpCurPlayer->m_heroCount > LOCATOR_PAGE_STEP) {
                iPage = mouseY
                            / (LOCATOR_SCROLL_MOUSE_SPAN
                               / (gpCurPlayer->m_heroCount - (LOCATOR_VISIBLE_COUNT - 1)));
                if (iPage > gpCurPlayer->m_heroCount - LOCATOR_VISIBLE_COUNT) {
                    iPage = gpCurPlayer->m_heroCount - LOCATOR_VISIBLE_COUNT;
                }
            } else {
                iPage = 0;
            }
            gpCurPlayer->m_heroLocatorPage = iPage;
            UpdateHeroLocators(true, true);
            break;
        }
        case LOCATOR_TOWN_KNOB_CONTROL:
            DoTownKnob();
            break;
        case LOCATOR_TOWN_SCROLL_CONTROL: {
            mouseY -= LOCATOR_SCROLL_MOUSE_BASE_Y;
            if (gpCurPlayer->m_townCount > LOCATOR_PAGE_STEP) {
                iPage = mouseY
                            / (LOCATOR_SCROLL_MOUSE_SPAN
                               / (gpCurPlayer->m_townCount - (LOCATOR_VISIBLE_COUNT - 1)));
                if (iPage > gpCurPlayer->m_townCount - LOCATOR_VISIBLE_COUNT) {
                    iPage = gpCurPlayer->m_townCount - LOCATOR_VISIBLE_COUNT;
                }
            } else {
                iPage = 0;
            }
            gpCurPlayer->m_townLocatorPage = iPage;
            UpdateTownLocators(true, true);
            break;
        }
        case PANEL_MAP_VIEW: {
            if (!(*(mapExtra + (m_mapOriginX + m_hoverCellX)
                    + MAP_WIDTH * (m_mapOriginY + m_hoverCellY))
                  & giCurPlayerBit)) {
                visible = false;
            }
            theCell = GetCell(m_mapOriginX + m_hoverCellX, m_mapOriginY + m_hoverCellY);
            if ((H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                if (!visible) {
                    QuickInfo(m_hoverCellX, m_hoverCellY);
                } else {
                    if (m_hoverCellX == VIEW_CENTER_CELL && m_hoverCellY == VIEW_CENTER_CELL
                        && gpCurPlayer->CurrentHero() != INVALID_HERO && m_heroMobilized) {
                        selectedId = H2EnumIndex(MAP_OBJECT_HERO_INTERACTION);
                        objectIdIndex = gpCurPlayer->CurrentHero();
                    } else {
                        selectedId = H2EnumIndex(theCell->m_triggerType & MAP_TRIGGER_TYPE_MASK);
                        objectIdIndex = theCell->m_objectMetadata;
                    }
                    switch (static_cast<MapObjectType>(selectedId)) {
                        case MAP_OBJECT_HERO_INTERACTION:
                            mouseX = m_hoverCellX * CELL_PIXELS - HERO_QUICK_VIEW_X_OFFSET;
                            if (mouseX < QUICK_VIEW_MIN_X) {
                                mouseX = QUICK_VIEW_MIN_X;
                            }
                            if (mouseX + HERO_QUICK_VIEW_WIDTH > QUICK_VIEW_RIGHT) {
                                mouseX = HERO_QUICK_VIEW_RIGHT_X;
                            }
                            mouseY = m_hoverCellY * CELL_PIXELS - HERO_QUICK_VIEW_Y_OFFSET;
                            if (mouseY < QUICK_VIEW_MIN_Y) {
                                mouseY = QUICK_VIEW_MIN_Y;
                            }
                            if (mouseY + HERO_QUICK_VIEW_HEIGHT > QUICK_VIEW_BOTTOM) {
                                mouseY = HERO_QUICK_VIEW_BOTTOM_Y;
                            }
                            HeroQuickView(objectIdIndex, -1, mouseX, mouseY);
                            break;
                        case MAP_OBJECT_CASTLE:
                            mouseX = m_hoverCellX * CELL_PIXELS - TOWN_QUICK_VIEW_X_OFFSET;
                            if (mouseX < QUICK_VIEW_MIN_X) {
                                mouseX = QUICK_VIEW_MIN_X;
                            }
                            if (mouseX + TOWN_QUICK_VIEW_WIDTH > QUICK_VIEW_RIGHT) {
                                mouseX = TOWN_QUICK_VIEW_RIGHT_X;
                            }
                            mouseY = m_hoverCellY * CELL_PIXELS - TOWN_QUICK_VIEW_Y_OFFSET;
                            if (mouseY < QUICK_VIEW_MIN_Y) {
                                mouseY = QUICK_VIEW_MIN_Y;
                            }
                            if (mouseY + TOWN_QUICK_VIEW_HEIGHT > QUICK_VIEW_BOTTOM) {
                                mouseY = TOWN_QUICK_VIEW_BOTTOM_Y;
                            }
                            TownQuickView(objectIdIndex, -1, mouseX, mouseY);
                            break;
                        default:
                            if (*(mapExtra + (m_mapOriginX + m_hoverCellX)
                                  + MAP_WIDTH * (m_mapOriginY + m_hoverCellY))
                                & giCurPlayerBit) {
                                QuickInfo(m_hoverCellX, m_hoverCellY);
                            }
                            break;
                    }
                }
            } else if (visible) {
                currentHero = NULL;
                mobileResult = false;
                if (gpCurPlayer->m_currentHero != INVALID_HERO) {
                    currentHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
                    mobileResult = gpGame->IsMobile(currentHero->m_id);
                }
                if (currentHero != NULL) {
                    if (m_hoverCellX == VIEW_CENTER_CELL && m_hoverCellY == VIEW_CENTER_CELL
                        && gpCurPlayer->CurrentHero() != INVALID_HERO && m_heroMobilized) {
                        m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                        DoAdvCommand();
                    } else if ((!mobileResult
                                || (H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))
                                || (gConfig.showRoute
                                    && (currentHero->m_destinationX != m_commandTargetX
                                        || currentHero->m_destinationY != m_commandTargetY)))
                               && gpSearchArray->GetCell(m_commandTargetX, m_commandTargetY)
                                      .flags) {
                        currentHero->m_destinationX = m_commandTargetX;
                        currentHero->m_destinationY = m_commandTargetY;
                        ShowRoute(true, true, true);
                    } else {
                        *eventCell = DoAdvCommand();
                    }
                } else {
                    selectedId = H2EnumIndex(theCell->m_triggerType & MAP_TRIGGER_TYPE_MASK);
                    objectIdIndex = theCell->m_objectMetadata;
                    if (selectedId == H2EnumIndex(MAP_OBJECT_HERO_INTERACTION)) {
                        if (objectIdIndex == gpCurPlayer->CurrentHero()) {
                            m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                            DoAdvCommand();
                        } else if (gpGame->GetHero(objectIdIndex)->m_owner == giCurPlayer) {
                            SetHeroContext(objectIdIndex, false);
                        }
                    }
                    if (selectedId == H2EnumIndex(MAP_OBJECT_CASTLE)) {
                        if (objectIdIndex == gpCurPlayer->CurrentTown()) {
                            m_pendingCommand = ADVMGR_COMMAND_TOWN_VIEW;
                            *eventCell = DoAdvCommand();
                        } else if (gpGame->GetTown(objectIdIndex)->m_owner == giCurPlayer) {
                            SetTownContext(objectIdIndex);
                        }
                    }
                }
            }
            break;
        }
        case PANEL_RADAR:
            if ((H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                NormalDialog(
                    localization::Tr("adventure.help.world_map"),
                    NORMAL_DIALOG_QUICK_VIEW
                );
                break;
            }
            DemobilizeCurrHero();
            switch (MAP_HEIGHT) {
                case MAP_DIMENSION_SMALL:
                    fScale = ADVENTURE_RADAR_SMALL_CELL_PIXELS;
                    break;
                case MAP_DIMENSION_MEDIUM:
                    fScale = ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                    break;
                case MAP_DIMENSION_LARGE:
                    fScale = 1.3333f;
                    break;
                default:
                    fScale = 1.0f;
                    break;
            }
            mouseX = static_cast<i32>((mouseX - ADVENTURE_RADAR_LEFT) / fScale);
            mouseY = static_cast<i32>((mouseY - ADVENTURE_RADAR_TOP) / fScale);
            m_mapOriginX = mouseX - VIEW_CENTER_CELL;
            m_mapOriginY = mouseY - VIEW_CENTER_CELL;
            if (m_mapOriginX < SCROLL_MIN_ORIGIN) {
                m_mapOriginX = SCROLL_MIN_ORIGIN;
            }
            if (m_mapOriginY < SCROLL_MIN_ORIGIN) {
                m_mapOriginY = SCROLL_MIN_ORIGIN;
            }
            if (m_mapOriginX > MAP_WIDTH - VIEW_EDGE_MARGIN) {
                m_mapOriginX = MAP_WIDTH - VIEW_EDGE_MARGIN;
            }
            if (m_mapOriginY > MAP_HEIGHT - VIEW_EDGE_MARGIN) {
                m_mapOriginY = MAP_HEIGHT - VIEW_EDGE_MARGIN;
            }
            UpdateRadar(1, false);
            CompleteDraw(false);
            UpdateScreen(false, false);

            inputMessage.type = MESSAGE_NONE;
            while (inputMessage.type != MESSAGE_LEFT_BUTTON_UP) {
                Process1WindowsMessage();
                inputMessage = gpInputManager->GetEvent();
                radarMessage = inputMessage;
                while (inputMessage.type != MESSAGE_LEFT_BUTTON_UP
                       && inputMessage.type != MESSAGE_NONE) {
                    if (inputMessage.type == MESSAGE_MOUSE_MOVE) {
                        radarMessage = inputMessage;
                    }
                    Process1WindowsMessage();
                    inputMessage = gpInputManager->GetEvent();
                }
                if (radarMessage.type == MESSAGE_MOUSE_MOVE) {
                    if (radarMessage.payload.mouse.x < ADVENTURE_RADAR_LEFT) {
                        radarMessage.payload.mouse.x = ADVENTURE_RADAR_LEFT;
                    }
                    if (radarMessage.payload.mouse.x >= ADVENTURE_RADAR_RIGHT) {
                        radarMessage.payload.mouse.x = ADVENTURE_RADAR_RIGHT - 1;
                    }
                    if (radarMessage.payload.mouse.y < ADVENTURE_RADAR_TOP) {
                        radarMessage.payload.mouse.y = ADVENTURE_RADAR_TOP;
                    }
                    if (radarMessage.payload.mouse.y >= ADVENTURE_RADAR_BOTTOM) {
                        radarMessage.payload.mouse.y = ADVENTURE_RADAR_BOTTOM - 1;
                    }
                    gpMouseManager->Main(radarMessage);
                    mouseX = static_cast<i32>(
                        (radarMessage.payload.mouse.x - ADVENTURE_RADAR_LEFT) / fScale
                    );
                    mouseY = static_cast<i32>(
                        (radarMessage.payload.mouse.y - ADVENTURE_RADAR_TOP) / fScale
                    );
                    m_mapOriginX = mouseX - VIEW_CENTER_CELL;
                    m_mapOriginY = mouseY - VIEW_CENTER_CELL;
                    if (m_mapOriginX < SCROLL_MIN_ORIGIN) {
                        m_mapOriginX = SCROLL_MIN_ORIGIN;
                    }
                    if (m_mapOriginY < SCROLL_MIN_ORIGIN) {
                        m_mapOriginY = SCROLL_MIN_ORIGIN;
                    }
                    if (m_mapOriginX > MAP_WIDTH - VIEW_EDGE_MARGIN) {
                        m_mapOriginX = MAP_WIDTH - VIEW_EDGE_MARGIN;
                    }
                    if (m_mapOriginY > MAP_HEIGHT - VIEW_EDGE_MARGIN) {
                        m_mapOriginY = MAP_HEIGHT - VIEW_EDGE_MARGIN;
                    }
                    UpdateRadar(1, false);
                    CompleteDraw(false);
                    UpdateScreen(false, false);
                    radarMessage.type = MESSAGE_NONE;
                }
            }
            break;
    }

    if (((H2EnumIndex((message->payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON))))
        && message->payload.widget.id >= BOTTOM_VIEW_FIRST_MESSAGE
        && message->payload.widget.id <= BOTTOM_VIEW_LAST_MESSAGE) {
        NormalDialog(
            localization::Tr("adventure.help.status_window"),
            NORMAL_DIALOG_QUICK_VIEW
        );
    }
    return MESSAGE_DISPATCH_CONSUME;
}

MessageDispatchResult
advManager::ProcessDeSelect(struct tag_message* message, i32* result, class mapCell** eventCell) {
    switch (message->payload.widget.id) {
        case PANEL_TOWN_PAGE_PREVIOUS:
            if (gpCurPlayer->m_townLocatorPage > 0) {
                --gpCurPlayer->m_townLocatorPage;
                UpdateTownLocators(true, true);
            }
            break;
        case PANEL_TOWN_PAGE_NEXT:
            if (gpCurPlayer->m_townLocatorPage + LOCATOR_PAGE_STEP < gpCurPlayer->m_townCount) {
                ++gpCurPlayer->m_townLocatorPage;
                UpdateTownLocators(true, true);
            }
            break;
        case PANEL_HERO_PAGE_PREVIOUS:
            if (gpCurPlayer->m_heroLocatorPage > 0) {
                --gpCurPlayer->m_heroLocatorPage;
                UpdateHeroLocators(true, true);
            }
            break;
        case PANEL_HERO_PAGE_NEXT:
            if (gpCurPlayer->m_heroLocatorPage + LOCATOR_PAGE_STEP < gpCurPlayer->m_heroCount) {
                ++gpCurPlayer->m_heroLocatorPage;
                UpdateHeroLocators(true, true);
            }
            break;
        case PANEL_CONTINUE_ROUTE:
            m_pendingCommand = ADVMGR_COMMAND_CONTINUE_ROUTE;
            *eventCell = DoAdvCommand();
            break;
        case PANEL_ADVENTURE_OPTIONS:
            AdvPanel();
            break;
        case PANEL_CONTROL_OPTIONS:
            *result = ControlPanel();
            break;
        case PANEL_END_TURN:
            if (gpCurPlayer->HasMobileHero()) {
                NormalDialog(
                    localization::Tr("adventure.confirm.end_turn_with_mobile_heroes"),
                    NORMAL_DIALOG_CONFIRM
                );
                if (gpWindowManager->m_dialogResult == ADVENTURE_CONFIRM_NO) {
                    break;
                }
            }
            gpGame->NextPlayer();
            break;
        case PANEL_NEXT_HERO:
            HideRoute(true, false, true);
            SetHeroContext(gpCurPlayer->NextHero(true), false);
            break;
        case PANEL_OVERVIEW: {
            TrimLoopingSounds(0);
            gpGame->Overview();
            b32 fadeAfter = true;
            if (giOverviewReturnAction == OVERVIEW_RETURN_HERO) {
                gpMouseManager->SetPointer(0);
                TrimLoopingSounds(0);


                HeroView(
                    giOverviewReturnActionExtra,
                    reinterpret_cast<i32>(
                        gpGame->GetHero(H2EnumIndex(giOverviewReturnAction))->GetOccupiedTown()
                    ),
                    true
                );
            } else if (giOverviewReturnAction == OVERVIEW_RETURN_TOWN) {
                DemobilizeCurrHero();
                gpMouseManager->SetPointer(0);
                gpGame->GetTown(giOverviewReturnActionExtra)->View(true);
                fadeAfter = false;
            }
            RedrawAdvScreen(1, false);
            if (fadeAfter) {
                gpWindowManager->FadeScreen(FADE_IN, FADE_SPEED_STANDARD, NULL);
            }
            break;
        }
        case PANEL_CAST_SPELL:
            CheckCastSpell();
            break;
        case PANEL_SYSTEM_OPTIONS:
            SystemOptions();
            break;
    }

    if (message->payload.widget.id >= BOTTOM_VIEW_FIRST_MESSAGE
        && message->payload.widget.id <= BOTTOM_VIEW_LAST_MESSAGE) {
        if (giBottomViewOverride == BOTTOM_VIEW_KINGDOM) {
            giBottomViewOverride = BOTTOM_VIEW_NEW_TURN;
        } else if (giBottomViewOverride != BOTTOM_VIEW_NONE) {
            giBottomViewOverride = BOTTOM_VIEW_NONE;
        } else if (iCurBottomView == BOTTOM_VIEW_KINGDOM) {
            giBottomViewOverride = BOTTOM_VIEW_NEW_TURN;
        } else {
            giBottomViewOverride = BOTTOM_VIEW_KINGDOM;
        }
        giBottomViewOverrideEndTime = KBTickCount() + BOTTOM_VIEW_DURATION;
        UpdBottomView(true, true, true);
    }
    return MESSAGE_DISPATCH_CONSUME;
}

inline hero* GetHeroSlot(i32 i) {
    return &gpGame->m_heroRecs[i];
}

i32 advManager::ProcessSearch(i32 x, i32 y) {
    SAMPLE2 sample;
    hero* hero;
    i32 player;
    mapCell* cellPointer;
    tag_message message [[maybe_unused]];
    bchar special;
    i32 gaveArtifact [[maybe_unused]];

    sample = NULL;
#if HOMM2_FIX_BUGS
    if (gpCurPlayer->m_currentHero < 0)
        return 0;
#endif
    hero = GetHeroSlot(gpCurPlayer->m_currentHero);

    if (hero->m_remainingMobility != hero->m_mobility) {
        if (!gbHumanPlayer[giCurPlayer]) {
            goto search_end;
        }
        NormalDialog(
            localization::Tr("adventure.search.requires_full_day")
             ,
            1
        );
        return 1;
    }
    if (hero->NumArtifacts() == HERO_ARTIFACT_SLOT_COUNT) {
        if (!gbHumanPlayer[giCurPlayer]) {
            goto search_end;
        }
        NormalDialog(
            localization::Tr("adventure.search.inventory_full"),
            1
        );
        return 1;
    }

    MobilizeCurrHero(false);
    CompleteDraw(false);
    UpdateScreen(false, false);
    if (x == -1) {
        x = m_mapOriginX + VIEW_CENTER_CELL;
        y = m_mapOriginY + VIEW_CENTER_CELL;
    }
    cellPointer = GetCell(x, y);
    if (!((cellPointer->m_objectIndex == MAPCELL_SPRITE_NONE
           || cellPointer->m_objectTileset == TILESET_DUMMY)
          && cellPointer->m_overlayIndex == MAPCELL_SPRITE_NONE)) {
        if (!gbHumanPlayer[giCurPlayer]) {
            goto search_end;
        }
        NormalDialog(
            localization::Tr("adventure.search.clear_ground_only"),
            1
        );
        return 1;
    }
    if (CELL_TERRAIN(cellPointer) == TERRAIN_WATER) {
        if (!gbHumanPlayer[giCurPlayer]) {
            goto search_end;
        }
        NormalDialog(
            localization::Tr("adventure.search.land_only"),
            1
        );
        return 1;
    }

    if (gbHumanPlayer[giCurPlayer]) {
        sample = LoadPlaySample(
            "DIGSOUND.82M"
        );
    }
    if (cellPointer->m_objectIndex == MAPCELL_SPRITE_NONE
        || cellPointer->m_objectTileset == TILESET_DUMMY) {
        cellPointer->m_objectTileset = TILESET_OBJNDIRT;
        cellPointer->m_objectIndex = DIG_HOLE_FRAME;
        cellPointer->m_objectGroundLayer = 1;
        cellPointer->m_objectShadow = 1;
        cellPointer->m_flags |= H2EnumIndex(MAP_CELL_OBJECT_SHADOW_ONLY);
    }
    CompleteDraw(false);
    UpdateScreen(false, false);

    if (gpGame->m_ultimateArtifactX == x && gpGame->m_ultimateArtifactY == y
        && gpGame->m_ultimateArtifactId != ARTIFACT_NONE) {
        if (hero->NumArtifacts() >= HERO_ARTIFACT_SLOT_COUNT) {
            if (gbHumanPlayer[giCurPlayer]) {
                NormalDialog(
                    localization::Tr("adventure.search.no_artifact_space"),
                    1
                );
            }
        } else {
            special = false;
            if (xIsPlayingExpansionCampaign) {
                special = xCampaign.IsSpecialUA();
            }
            if (gbHumanPlayer[giCurPlayer]) {
                gpSoundManager->SwitchAmbientMusic(ULTIMATE_ARTIFACT_MUSIC);
                if (special) {
                    sprintf(
                        gText,
                        "%s%s",
                        localization::Tr("adventure.search.found_artifact.prefix"),
                        gArtifactNames[H2EnumIndex(ARTIFACT_SPHERE_NEGATION)]
                    );
                } else {
                    sprintf(
                        gText,
                        "%s%s",
                        localization::Tr("adventure.search.found_artifact.prefix"),
                        gArtifactNames[H2EnumIndex(gpGame->m_ultimateArtifactId)]
                    );
                }
                NormalDialog(gText, NORMAL_DIALOG_INFO);
                if (special) {
                    hero->ViewArtifact(ARTIFACT_SPHERE_NEGATION, false, -1);
                } else {
                    hero->ViewArtifact(gpGame->m_ultimateArtifactId, false, -1);
                }
                gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
            }
            if (special) {
                GiveArtifact(hero, ARTIFACT_SPHERE_NEGATION, true);
            } else {
                gaveArtifact = GiveArtifact(hero, gpGame->m_ultimateArtifactId, true);
            }
            gpGame->m_ultimateArtifactId = ARTIFACT_NONE;
        }
    } else if (gbHumanPlayer[giCurPlayer]) {
        NormalDialog(
            localization::Tr("adventure.search.nothing_found"),
            1
        );
    }
    if (gbHumanPlayer[giCurPlayer]) {
        WaitEndSample(&sample);
    }
    for (player = 0; player < gpGame->m_playerCount; ++player) {
        ComputeUALoc(player);
    }
    hero->m_remainingMobility = 0;
    UpdBottomView(true, true, true);
    CheckDimHero();
    Reseed(0, 0);
    CheckEndGame(END_GAME_FORCE_NONE, false);
    return 1;
search_end:
    gpCurPlayer->m_ultimateArtifactHintChance = 0;
    return 1;
}

MessageDispatchResult advManager::ProcessHover(i32 mouseX, i32 mouseY) {
    i32 heroPosX;
    i32 heroPosY;
    i32 mouseCellX;
    mapCell* hoverCell;
    town* pTown;
    i32 mouseCellY;
    hero* pHero;
    i32 daysLeft;
    i32 cursorBase;

    if (InMapArea(mouseX, mouseY)) {
        if (mouseX > ADVENTURE_VIEWPORT_EXTENT) {
            gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
            return MESSAGE_DISPATCH_CONSUME;
        }

        mouseCellX = mouseX / CELL_PIXELS;
        mouseCellY = mouseY / CELL_PIXELS;
        if (mouseCellX < 0) {
            mouseCellX = 0;
        }
        if (mouseCellY < 0) {
            mouseCellY = 0;
        }
        if (mouseCellX > VIEW_LAST_CELL) {
            mouseCellX = VIEW_LAST_CELL;
        }
        if (mouseCellY > VIEW_LAST_CELL) {
            mouseCellY = VIEW_LAST_CELL;
        }

        if (m_hoverCellX != mouseCellX || m_hoverCellY != mouseCellY) {

            m_pendingCommand = ADVMGR_COMMAND_NONE;
            m_hoverCellX = mouseCellX;
            m_hoverCellY = mouseCellY;
            m_commandTargetX = m_mapOriginX + mouseCellX;
            m_commandTargetY = m_mapOriginY + mouseCellY;

            if (m_commandTargetX < 0 || m_commandTargetY < 0 || m_commandTargetX > MAP_WIDTH - 1
                || m_commandTargetY > MAP_HEIGHT - 1
                || !(MAP_EXTRA_AT_WFIRST(m_commandTargetX, m_commandTargetY)
                     & giCurPlayerBit)) {
                gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                return MESSAGE_DISPATCH_CONSUME;
            }

            hoverCell = GetCell(m_commandTargetX, m_commandTargetY);
            if (gpCurPlayer->m_currentHero == INVALID_HERO) {
                if ((hoverCell->m_triggerType & MAP_TRIGGER_TYPE_MASK) == MAP_OBJECT_CASTLE
                    && gpGame->GetTown(hoverCell->m_objectMetadata)->m_owner == giCurPlayer) {
                    gpMouseManager->SetPointer(ADVENTURE_POINTER_TOWN);
                    m_pendingCommand = ADVMGR_COMMAND_TOWN_VIEW;
                    return MESSAGE_DISPATCH_CONSUME;
                } else {
                    if ((hoverCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)
                            == MAP_OBJECT_HERO_INTERACTION
                        && gpGame->GetHero(hoverCell->m_objectMetadata)->m_owner
                               == giCurPlayer) {
                        gpMouseManager->SetPointer(ADVENTURE_POINTER_HERO);
                        m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                        return MESSAGE_DISPATCH_CONSUME;
                    } else {
                        gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                        return MESSAGE_DISPATCH_CONSUME;
                    }
                }
            } else {
                pHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
                heroPosX = pHero->m_x - m_mapOriginX;
                heroPosY = pHero->m_y - m_mapOriginY;
                if (mouseCellX == heroPosX && mouseCellY == heroPosY) {
                    gpMouseManager->SetPointer(ADVENTURE_POINTER_HERO);
                    m_pendingCommand = ADVMGR_COMMAND_HERO_VIEW;
                    return MESSAGE_DISPATCH_CONSUME;
                }

                if (hoverCell->m_flags & H2EnumIndex(MAP_CELL_OCCUPIED)) {
                    if ((hoverCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)
                        == MAP_OBJECT_CASTLE) {
                        pTown = gpGame->GetTown(hoverCell->m_objectMetadata);
                        if (pTown->m_owner == giCurPlayer) {
                            gpMouseManager->SetPointer(ADVENTURE_POINTER_TOWN);
                            m_pendingCommand = ADVMGR_COMMAND_SELECT_TOWN;
                            return MESSAGE_DISPATCH_CONSUME;
                        }
                    }
                    gpSearchArray->m_pathLength = 0;
                    gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                    return MESSAGE_DISPATCH_CONSUME;
                }

                if (!((m_cursorType == HERO_TYPE_BOAT || CELL_TERRAIN(hoverCell) != TERRAIN_WATER
                       || hoverCell->m_triggerType
                              == (MAP_ACTION_TRIGGER(MAP_OBJECT_HERO_INTERACTION))
                       || hoverCell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_BOAT))
                       || hoverCell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_SHIPWRECK)))
                      && (m_cursorType != HERO_TYPE_BOAT || CELL_TERRAIN(hoverCell) == TERRAIN_WATER
                          || hoverCell->m_triggerType == MAP_OBJECT_COAST))) {
                    gpSearchArray->m_pathLength = 0;
                    gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                    return MESSAGE_DISPATCH_CONSUME;
                }
                SeedTo(m_commandTargetX, m_commandTargetY);
                if (gpSearchArray->GetCell(m_commandTargetX, m_commandTargetY).flags) {
                    if (gpSearchArray->GetCell(m_commandTargetX, m_commandTargetY).previous
                        <= pHero->m_remainingMobility) {
                        daysLeft = 0;
                    } else {
                        daysLeft =
                            (gpSearchArray->GetCell(m_commandTargetX, m_commandTargetY).previous
                             - pHero->m_remainingMobility)
                                / pHero->m_mobility
                            + 1;
                        if (daysLeft > HOVER_ROUTE_DAY_LIMIT) {
                            daysLeft = HOVER_ROUTE_DAY_LIMIT;
                        }
                    }
                    cursorBase = daysLeft * HOVER_ROUTE_FRAMES_PER_DAY;

                    switch (hoverCell->m_triggerType & MAP_TRIGGER_TYPE_MASK) {
                        case MAP_OBJECT_BOAT:
                            if (m_cursorType != HERO_TYPE_BOAT) {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_SAIL);
                                m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            } else {
                                gpMouseManager->SetPointer(cursorBase);
                            }
                            break;
                        case MAP_OBJECT_COAST:
                            if (m_cursorType == HERO_TYPE_BOAT) {
                                gpMouseManager->SetPointer(
                                    cursorBase + ADVENTURE_POINTER_DISEMBARK
                                );
                            } else if (*(mapExtra + m_commandTargetX
                                         + m_commandTargetY * MAP_WIDTH)
                                       & H2EnumIndex(MAP_EXTRA_ADJACENT_MONSTER)) {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_ATTACK);
                            } else {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_MOVE);
                            }
                            m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            break;
                        case MAP_OBJECT_MONSTER:
                            gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_ATTACK);
                            m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            break;
                        case MAP_OBJECT_HERO_INTERACTION:
                            if (gpGame->GetHero(hoverCell->m_objectMetadata)->m_owner
                                != giCurPlayer) {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_ATTACK);
                                m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            } else {
                                gpMouseManager->SetPointer(
                                    cursorBase + ADVENTURE_POINTER_SELECT_HERO
                                );
                                m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            }
                            break;
                        case MAP_OBJECT_CASTLE:
                            pTown = gpGame->GetTown(hoverCell->m_objectMetadata);
                            if ((H2EnumIndex((hoverCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))
                                && pTown->m_owner != giCurPlayer
                                && pTown->HasGarrison()) {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_ATTACK);
                                m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                                break;
                            }
                            goto process_default_hover;
                        default:
                        process_default_hover:
                            if ((*(mapExtra + m_commandTargetX
                                   + m_commandTargetY * MAP_WIDTH)
                                 & H2EnumIndex(MAP_EXTRA_ADJACENT_MONSTER))
                                && m_cursorType != HERO_TYPE_BOAT
                                && (!(hoverCell->m_triggerType & MAP_TRIGGER_ACTION_FLAG)
                                    || !StopOnTrigger(hoverCell))) {
                                gpMouseManager->SetPointer(cursorBase + ADVENTURE_POINTER_ATTACK);
                            } else {
                                if ((H2EnumIndex((hoverCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                                    if (m_cursorType != HERO_TYPE_BOAT) {
                                        if (CELL_TERRAIN(hoverCell) != TERRAIN_WATER) {
                                            gpMouseManager->SetPointer(
                                                cursorBase + ADVENTURE_POINTER_ACTION
                                            );
                                        } else if (hoverCell->m_triggerType
                                                   == (MAP_TRIGGER_ACTION_FLAG
                                                       | MAP_OBJECT_SHIPWRECK)) {
                                            gpMouseManager->SetPointer(
                                                cursorBase + ADVENTURE_POINTER_ACTION
                                            );
                                        } else {
                                            gpMouseManager->SetPointer(
                                                cursorBase + ADVENTURE_POINTER_MOVE
                                            );
                                            break;
                                        }
                                    } else {
                                        if (CELL_TERRAIN(hoverCell) == TERRAIN_WATER) {
                                            gpMouseManager->SetPointer(
                                                daysLeft + ADVENTURE_POINTER_WATER_ACTION
                                            );
                                        } else {
                                            gpMouseManager->SetPointer(
                                                cursorBase + ADVENTURE_POINTER_SAIL
                                            );
                                        }
                                    }
                                } else {
                                    if (m_cursorType == HERO_TYPE_BOAT) {
                                        gpMouseManager->SetPointer(
                                            cursorBase + ADVENTURE_POINTER_SAIL
                                        );
                                    } else {
                                        gpMouseManager->SetPointer(
                                            cursorBase + ADVENTURE_POINTER_MOVE
                                        );
                                    }
                                }
                            }
                            m_pendingCommand = ADVMGR_COMMAND_MOVE_TO;
                            break;
                    }
                    return MESSAGE_DISPATCH_CONSUME;
                } else {
                    gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                    return MESSAGE_DISPATCH_CONSUME;
                }
            }
        }
    } else {
        if (!(gpMouseManager->m_cursorFrame >= ADVENTURE_POINTER_SCROLL_FIRST
              && gpMouseManager->m_cursorFrame < ADVENTURE_POINTER_SCROLL_END
              && MouseInScrollZone())) {
            gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
        }
    }
    return MESSAGE_DISPATCH_CONSUME;
}

void advManager::UpdateScreen(b32, b32 forceUpdate) {
    if (forceUpdate == false && bShowIt == false) {
        if (glTimers[0] < KBTickCount()) {
            glTimers[0] = KBTickCount() + TIMER_DELAY;
        }
        return;
    }
    PollSound();
    giScrollX = m_scrollOffsetX;
    giScrollY = m_scrollOffsetY;
    if (giLimitUpdMinX == UPDATE_NONE) {
        BlitBitmapToScreen(
            gpWindowManager->m_screen,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_SIZE,
            ADVENTURE_VIEW_SIZE,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_BORDER
        );
    } else {
        BlitBitmapToScreen(
            gpWindowManager->m_screen,
            giLimitUpdMinX,
            giLimitUpdMinY,
            giLimitUpdMaxX - giLimitUpdMinX,
            giLimitUpdMaxY - giLimitUpdMinY,
            giLimitUpdMinX,
            giLimitUpdMinY
        );
    }
    giScrollY = 0;
    giScrollX = giScrollY;
    PollSound();

    if (glTimers[0] < KBTickCount()) {
        ++m_animationFrame;
        ++m_animationTick;
        if (m_animationTick >= UPDATE_ANIMATION_PHASES) {
            m_animationTick = 0;
        }
        glTimers[0] = KBTickCount() + TIMER_DELAY;

        if (m_animationTick == 1 || m_animationTick == 3 || m_animationTick == 5) {
            ++m_animationPhases[ANIMATION_PHASE_COLUMN_1];
            m_animationPhases[ANIMATION_PHASE_COLUMN_1] %= UPDATE_FRAME_CYCLE;
            ++m_animationPhases[ANIMATION_PHASE_COLUMN_3];
            m_animationPhases[ANIMATION_PHASE_COLUMN_3] %= UPDATE_FRAME_CYCLE;
        } else {
            ++m_animationPhases[ANIMATION_PHASE_COLUMN_0];
            m_animationPhases[ANIMATION_PHASE_COLUMN_0] %= UPDATE_FRAME_CYCLE;
            ++m_animationPhases[ANIMATION_PHASE_COLUMN_2];
            m_animationPhases[ANIMATION_PHASE_COLUMN_2] %= UPDATE_FRAME_CYCLE;
        }
    }
    giLimitUpdMinX = UPDATE_NONE;
    Process1WindowsMessage();
}

void advManager::CompleteDraw(i32 originX, i32 originY, b32 forceDraw, b32 updateBottomView) {
    i32 drawY;
    i32 drawX;

    PollSound();
    if (forceDraw == false && bShowIt == false) {
        return;
    }

    giLimitUpdMinX = UPDATE_NONE;
    m_previousOriginX = m_mapOriginX;
    m_previousOriginY = m_mapOriginY;
    if (gbAllBlack != false) {
        m_mapOriginY = 0;
        m_mapOriginX = 0;
    }

    gpMouseManager->m_cursorReady = false;
    m_comboHeroDrawn = false;
    m_forceCompleteDraw = false;

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_GROUND, forceDraw);
        }
    }

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            DrawCell(
                originX + drawX,
                originY + drawY,
                drawX,
                drawY,
                ADVMGR_DRAW_HERO_SHADOW,
                forceDraw
            );
        }
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        DrawCell(originX + drawX, originY, drawX, 0, ADVMGR_DRAW_OBJECT, forceDraw);
    }

    for (drawY = 1; drawY < VIEW_CELL_COUNT; ++drawY) {
        PollSound();
        if (m_cursorDirection > MAP_DIRECTION_SOUTH) {
            for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_HERO,
                    forceDraw
                );
            }
            for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_OVERLAY,
                    forceDraw
                );
            }
        } else {
            for (drawX = VIEW_LAST_CELL; drawX >= 0; --drawX) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_HERO,
                    forceDraw
                );
            }
            for (drawX = VIEW_LAST_CELL; drawX >= 0; --drawX) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_OVERLAY,
                    forceDraw
                );
            }
        }

        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_OBJECT, forceDraw);
        }
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        DrawCell(
            originX + drawX,
            originY + VIEW_LAST_CELL,
            drawX,
            VIEW_LAST_CELL,
            ADVMGR_DRAW_HERO,
            forceDraw
        );
    }
    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        DrawCell(
            originX + drawX,
            originY + VIEW_LAST_CELL,
            drawX,
            VIEW_LAST_CELL,
            ADVMGR_DRAW_OVERLAY,
            forceDraw
        );
    }

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            DrawCell(
                originX + drawX,
                originY + drawY,
                drawX,
                drawY,
                ADVMGR_DRAW_OVERLAY_TOP,
                forceDraw
            );
        }
    }
    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_CLOUD, forceDraw);
        }
    }

    DrawAdventureBorder();
    gpMouseManager->m_cursorReady = true;
    PollSound();
    if (updateBottomView != false) {
        UpdBottomView(false, true, true);
    }

    if (gbAllBlack != false) {
        m_mapOriginX = m_previousOriginX;
        m_mapOriginY = m_previousOriginY;
    }
}

void advManager::CompleteDraw(b32 forceDraw) {
    CompleteDraw(m_mapOriginX, m_mapOriginY, forceDraw, true);
}

i32 advManager::GetCloudLookup(i32 x, i32 y) {
    u32 cloudMask = 0;

    if (x < 1) {
        cloudMask |= CLOUD_LEFT_EDGE;
    } else if (x >= MAP_WIDTH - 1) {
        cloudMask |= CLOUD_RIGHT_EDGE;
    }

    if (y < 1) {
        cloudMask |= CLOUD_TOP_EDGE;
    } else if (y >= MAP_HEIGHT - 1) {
        cloudMask |= CLOUD_BOTTOM_EDGE;
    }

    if (cloudMask == 0) {
        if ((MAP_EXTRA_AT(x, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH;
        }
        if ((MAP_EXTRA_AT(x + 1, y) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_EAST;
        }
        if ((MAP_EXTRA_AT(x, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH;
        }
        if ((MAP_EXTRA_AT(x - 1, y) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_WEST;
        }
        if ((MAP_EXTRA_AT(x + 1, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH_EAST;
        }
        if ((MAP_EXTRA_AT(x + 1, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH_EAST;
        }
        if ((MAP_EXTRA_AT(x - 1, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH_WEST;
        }
        if ((MAP_EXTRA_AT(x - 1, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH_WEST;
        }
    } else {
        if ((cloudMask & CLOUD_NORTH) == 0
            && (MAP_EXTRA_AT(x, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH;
        }
        if ((cloudMask & CLOUD_EAST) == 0
            && (MAP_EXTRA_AT(x + 1, y) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_EAST;
        }
        if ((cloudMask & CLOUD_SOUTH) == 0
            && (MAP_EXTRA_AT(x, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH;
        }
        if ((cloudMask & CLOUD_WEST) == 0
            && (MAP_EXTRA_AT(x - 1, y) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_WEST;
        }
        if ((cloudMask & CLOUD_NORTH_EAST) == 0
            && (MAP_EXTRA_AT(x + 1, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH_EAST;
        }
        if ((cloudMask & CLOUD_SOUTH_EAST) == 0
            && (MAP_EXTRA_AT(x + 1, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH_EAST;
        }
        if ((cloudMask & CLOUD_SOUTH_WEST) == 0
            && (MAP_EXTRA_AT(x - 1, y + 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_SOUTH_WEST;
        }
        if ((cloudMask & CLOUD_NORTH_WEST) == 0
            && (MAP_EXTRA_AT(x - 1, y - 1) & giCurWatchPlayerBit) == 0) {
            cloudMask |= CLOUD_NORTH_WEST;
        }
    }
    return giCloudType[cloudMask];
}

void advManager::DrawCell(
    i32 mapX,
    i32 mapY,
    i32 screenX,
    i32 screenY,
    AdventureDrawMask drawMask,
    b32 forceDraw
) {
    i32 animFrame;
    i32 cursorFrame;
    i32 boatFrameIndex;
    i32 cursorSuppressed [[maybe_unused]];

    if (forceDraw == false && bShowIt == false) {
        return;
    }

    s_drawPixelX = screenX * CELL_PIXELS;
    s_drawPixelY = screenY * CELL_PIXELS;
    s_drawCell = GetCell(mapX, mapY);

    if (gbAllBlack == false && (mapX < 0 || mapY < 0 || mapX >= MAP_WIDTH || mapY >= MAP_HEIGHT)) {
        s_drawStoneTile = STONE_TILE_NONE;
        if (mapX == -1) {
            if (mapY == -1) {
                s_drawStoneTile = STONE_TILE_TOP_LEFT;
            } else if (mapY == MAP_HEIGHT) {
                s_drawStoneTile = STONE_TILE_BOTTOM_LEFT;
            } else if (mapY >= 0 && mapY < MAP_HEIGHT) {
                s_drawStoneTile = ((mapY + STONE_PATTERN_COORDINATE_SHIFT) & CLOUD_VARIANT_MASK)
                        + STONE_TILE_LEFT_BASE;
            }
        } else if (mapX == MAP_WIDTH) {
            if (mapY == -1) {
                s_drawStoneTile = STONE_TILE_TOP_RIGHT;
            } else if (mapY == MAP_HEIGHT) {
                s_drawStoneTile = STONE_TILE_BOTTOM_RIGHT;
            } else if (mapY >= 0 && mapY < MAP_HEIGHT) {
                s_drawStoneTile = ((mapY + STONE_PATTERN_COORDINATE_SHIFT) & CLOUD_VARIANT_MASK)
                        + STONE_TILE_RIGHT_BASE;
            }
        } else if (mapY == -1) {
            if (mapX >= 0 && mapX < MAP_WIDTH) {
                s_drawStoneTile = ((mapX + STONE_PATTERN_COORDINATE_SHIFT) & CLOUD_VARIANT_MASK)
                        + STONE_TILE_TOP_BASE;
            }
        } else if (mapY == MAP_HEIGHT && mapX >= 0 && mapX < MAP_WIDTH) {
            s_drawStoneTile = ((mapX + STONE_PATTERN_COORDINATE_SHIFT) & CLOUD_VARIANT_MASK)
                    + STONE_TILE_BOTTOM_BASE;
        }
        if (s_drawStoneTile == STONE_TILE_NONE) {
            s_drawStoneTile = (mapX + STONE_PATTERN_COORDINATE_SHIFT) % CLOUD_VARIANTS
                + ((mapY + STONE_PATTERN_COORDINATE_SHIFT) % CLOUD_VARIANTS) * CLOUD_VARIANTS;
        }
        TileToBitmap(
            m_stoneTiles,
            s_drawStoneTile,
            gpWindowManager->m_screen,
            s_drawPixelX,
            s_drawPixelY
        );
        return;
    } else {

        if (!(((gbAllBlack == false
                && (MAP_EXTRA_AT_WFIRST(mapX, mapY) & giCurWatchPlayerBit) != 0)
               || gbDrawingPuzzle != false))) {
            s_drawCovered = true;
            if (gbAllBlack != false) {
                s_drawCloudFrame = 0;
            } else {
                s_drawCloudFrame = GetCloudLookup(mapX, mapY);
            }
            if (s_drawCloudFrame == 0) {
                if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_CLOUD)))) {
                    TileToBitmap(
                        m_cloudTiles,
                        (mapX + mapY) & CLOUD_VARIANT_MASK,
                        gpWindowManager->m_screen,
                        s_drawPixelX,
                        s_drawPixelY
                    );
                }
                return;
            }
            if (s_drawCloudFrame >= CLOUD_FLIPPED_FRAME_BASE) {
                s_drawFlipCloud = true;
                s_drawCloudFrame -= CLOUD_FLIPPED_FRAME_BASE;
            } else {
                s_drawFlipCloud = false;
            }
            if ((s_drawCloudFrame == CLOUD_X_ALTERNATE_FRAME_1
                 || s_drawCloudFrame == CLOUD_X_ALTERNATE_FRAME_2)
                && (mapX & 1)) {
                ++s_drawCloudFrame;
            }
            if (s_drawCloudFrame == CLOUD_Y_ALTERNATE_FRAME && (mapY & 1)) {
                ++s_drawCloudFrame;
            }
        } else {
            s_drawCovered = false;
        }

        if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_CLOUD))) && !gbDrawingPuzzle) {
            if (s_drawCovered != false) {
                if (s_drawFlipCloud != false) {
                    FlipIconToBitmap(
                        m_cloudOverlayIcon,
                        gpWindowManager->m_screen,
                        s_drawPixelX + CELL_LAST_PIXEL,
                        s_drawPixelY,
                        s_drawCloudFrame - 1,
                        ICON_DRAW_NO_CLIP,
                        0,
                        0,
                        0,
                        0,
                        0
                    );
                } else {
                    IconToBitmap(
                        m_cloudOverlayIcon,
                        gpWindowManager->m_screen,
                        s_drawPixelX,
                        s_drawPixelY,
                        s_drawCloudFrame - 1,
                        ICON_DRAW_NO_CLIP,
                        0,
                        0,
                        0,
                        0,
                        0
                    );
                }
            } else if (m_routeShown && ADVMGR_ROUTE_AT(mapX, mapY) != 0) {
                if ((ADVMGR_ROUTE_AT(mapX, mapY)
                     & ROUTE_BEYOND_MOBILITY_FLAG)
                    != 0) {
                    IconToBitmapColorTable(
                        m_objectIcons[H2EnumIndex(TILESET_ROUTE)],
                        gpWindowManager->m_screen,
                        s_drawPixelX - ROUTE_DRAW_X_OFFSET,
                        s_drawPixelY + ROUTE_DRAW_Y_OFFSET,
                        (ADVMGR_ROUTE_AT(mapX, mapY) - 1) & ROUTE_FRAME_MASK,
                        ICON_DRAW_CLIP,
                        0,
                        0,
                        ADVENTURE_VIEWPORT_EXTENT,
                        ADVENTURE_VIEWPORT_EXTENT,
                        0,
                        gColorTableRed,
                        1
                    );
                } else {
                    DRAW_ADVENTURE_ICON(
                        m_objectIcons[H2EnumIndex(TILESET_ROUTE)],
                        s_drawPixelX - ROUTE_DRAW_X_OFFSET,
                        s_drawPixelY + ROUTE_DRAW_Y_OFFSET,
                        (ADVMGR_ROUTE_AT(mapX, mapY) - 1) & ROUTE_FRAME_MASK,
                        ICON_DRAW_CLIP
                    );
                }
            }
        } else {
            if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_GROUND)))) {
                s_drawGroundTile = s_drawCell->m_flags;
                s_drawGroundTile <<= TERRAIN_FLAGS_SHIFT;
                s_drawGroundTile |= s_drawCell->m_terrainImageIndex;
                TileToBitmap(
                    m_groundTiles,
                    s_drawGroundTile,
                    gpWindowManager->m_screen,
                    s_drawPixelX,
                    s_drawPixelY
                );

                if (s_drawCell->m_objectGroundLayer
                    && (gbDrawingPuzzle == false || s_drawCell->m_objectTileset != TILESET_OBJNDIRT
                        || s_drawCell->m_objectIndex != DIG_HOLE_FRAME)
                    && (gbDrawingPuzzle == false
                        || bPuzzleDraw[H2EnumIndex(s_drawCell->m_objectTileset)])) {
                    DRAW_ADVENTURE_ICON(
                        m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                        s_drawPixelX,
                        s_drawPixelY,
                        s_drawCell->m_objectIndex,
                        ICON_DRAW_NO_CLIP
                    );
                    if (s_drawCell->m_animatedObject) {
                        s_drawAnimationLength = GetIconEntry(
                                                    m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                                                    s_drawCell->m_objectIndex
                        )
                                                    ->flags;
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawCell->m_objectIndex + m_animationFrame % s_drawAnimationLength + 1,
                            ICON_DRAW_NO_CLIP
                        );
                    }
                }

                if (s_drawCell->m_extraIndex != 0
                    && m_mapData->Extra(s_drawCell->m_extraIndex)->objectIndex
                           != MAPCELL_SPRITE_NONE) {
                    s_drawExtra = m_mapData->Extra(s_drawCell->m_extraIndex);
                } else {
                    s_drawExtra = NULL;
                }
                while (s_drawExtra != NULL) {
                    if (s_drawExtra->objectGroundLayer
                        && (gbDrawingPuzzle == false
                            || bPuzzleDraw[H2EnumIndex(s_drawExtra->objectTileset)])) {
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawExtra->objectIndex,
                            ICON_DRAW_NO_CLIP
                        );
                        if (s_drawExtra->animatedObject) {
                            s_drawAnimationLength =
                                GetIconEntry(
                                    m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                    s_drawExtra->objectIndex
                                )
                                    ->flags;
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawExtra->objectIndex + m_animationFrame % s_drawAnimationLength + 1,
                                ICON_DRAW_NO_CLIP
                            );
                        }
                    }
                    if (s_drawExtra->nextIndex != 0
                        && m_mapData->Extra(s_drawExtra->nextIndex)->objectIndex
                               != MAPCELL_SPRITE_NONE) {
                        s_drawExtra = m_mapData->Extra(s_drawExtra->nextIndex);
                    } else {
                        s_drawExtra = NULL;
                    }
                }

                if (s_drawCell->m_objectShadow && !s_drawCell->m_objectGroundLayer
                    && (gbDrawingPuzzle == false
                        || bPuzzleDraw[H2EnumIndex(s_drawCell->m_objectTileset)])) {
                    DRAW_ADVENTURE_ICON(
                        m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                        s_drawPixelX,
                        s_drawPixelY,
                        s_drawCell->m_objectIndex,
                        ICON_DRAW_NO_CLIP
                    );
                    if (s_drawCell->m_animatedObject) {
                        s_drawAnimationLength = GetIconEntry(
                                                    m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                                                    s_drawCell->m_objectIndex
                        )
                                                    ->flags;
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawCell->m_objectIndex + m_animationFrame % s_drawAnimationLength + 1,
                            ICON_DRAW_NO_CLIP
                        );
                    }
                }

                if (s_drawCell->m_extraIndex != 0
                    && m_mapData->Extra(s_drawCell->m_extraIndex)->objectIndex
                           != MAPCELL_SPRITE_NONE) {
                    s_drawExtra = m_mapData->Extra(s_drawCell->m_extraIndex);
                } else {
                    s_drawExtra = NULL;
                }
                while (s_drawExtra != NULL) {
                    if (s_drawExtra->objectShadow && !s_drawExtra->objectGroundLayer
                        && (gbDrawingPuzzle == false
                            || bPuzzleDraw[H2EnumIndex(s_drawExtra->objectTileset)])) {
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawExtra->objectIndex,
                            ICON_DRAW_NO_CLIP
                        );
                        if (s_drawExtra->animatedObject) {
                            s_drawAnimationLength =
                                GetIconEntry(
                                    m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                    s_drawExtra->objectIndex
                                )
                                    ->flags;
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawExtra->objectIndex + m_animationFrame % s_drawAnimationLength + 1,
                                ICON_DRAW_NO_CLIP
                            );
                        }
                    }
                    if (s_drawExtra->nextIndex != 0
                        && m_mapData->Extra(s_drawExtra->nextIndex)->objectIndex
                               != MAPCELL_SPRITE_NONE) {
                        s_drawExtra = m_mapData->Extra(s_drawExtra->nextIndex);
                    } else {
                        s_drawExtra = NULL;
                    }
                }
            }

            if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OBJECT)))) {
                if (s_drawCell->m_objectIndex != MAPCELL_SPRITE_NONE
                    && !s_drawCell->m_objectGroundLayer && !s_drawCell->m_objectShadow
                    && !s_drawCell->m_objectDrawnAsOverlay
                    && s_drawCell->m_objectTileset != TILESET_MONS32
                    && (gbDrawingPuzzle == false
                        || bPuzzleDraw[H2EnumIndex(s_drawCell->m_objectTileset)])) {
                    DRAW_ADVENTURE_ICON(
                        m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                        s_drawPixelX,
                        s_drawPixelY,
                        s_drawCell->m_objectIndex,
                        ICON_DRAW_NO_CLIP
                    );
                    if (s_drawCell->m_animatedObject) {
                        s_drawAnimationLength = GetIconEntry(
                                                    m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                                                    s_drawCell->m_objectIndex
                        )
                                                    ->flags;
                        animFrame = m_animationFrame % s_drawAnimationLength;
                        if (s_drawCell->m_triggerType
                            == (MAP_ACTION_TRIGGER(MAP_OBJECT_MAGIC_GARDEN))) {
                            if (s_drawCell->m_objectMetadata != 0) {
                                animFrame = m_animationFrame % (s_drawAnimationLength - 1);
                            } else {
                                animFrame = s_drawAnimationLength - 1;
                            }
                        }
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawCell->m_objectIndex + animFrame + 1,
                            ICON_DRAW_NO_CLIP
                        );
                    }
                }

                if (s_drawCell->m_extraIndex != 0
                    && m_mapData->Extra(s_drawCell->m_extraIndex)->objectIndex
                           != MAPCELL_SPRITE_NONE) {
                    s_drawExtra = m_mapData->Extra(s_drawCell->m_extraIndex);
                } else {
                    s_drawExtra = NULL;
                }
                while (s_drawExtra != NULL) {
                    if (!s_drawExtra->objectGroundLayer && !s_drawExtra->objectShadow
                        && !s_drawExtra->objectDrawnAsOverlay
                        && s_drawExtra->objectTileset != TILESET_MONS32
                        && (gbDrawingPuzzle == false
                            || bPuzzleDraw[H2EnumIndex(s_drawExtra->objectTileset)])) {
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawExtra->objectIndex,
                            ICON_DRAW_NO_CLIP
                        );
                        if (s_drawExtra->animatedObject) {
                            s_drawAnimationLength =
                                GetIconEntry(
                                    m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                    s_drawExtra->objectIndex
                                )
                                    ->flags;
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawExtra->objectIndex + m_animationFrame % s_drawAnimationLength + 1,
                                ICON_DRAW_NO_CLIP
                            );
                        }
                    }
                    if (s_drawExtra->nextIndex != 0
                        && m_mapData->Extra(s_drawExtra->nextIndex)->objectIndex
                               != MAPCELL_SPRITE_NONE) {
                        s_drawExtra = m_mapData->Extra(s_drawExtra->nextIndex);
                    } else {
                        s_drawExtra = NULL;
                    }
                }
            }

            if (((H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO))) || (H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW))))
                && gbDrawingPuzzle == false) {
                s_drawHasHero = false;
                s_drawHero = NULL;
                if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO)))) {
                    if (mapX > 0) {
                        s_drawAdjacentCell = GetCell(mapX - 1, mapY);
                        if (s_drawAdjacentCell->m_triggerType
                            == (MAP_ACTION_TRIGGER(MAP_OBJECT_MINE))) {
                            s_drawMine = &gpGame->m_mines[s_drawAdjacentCell->m_objectMetadata];
                            if (s_drawMine->guardianType == CREATURE_GHOST) {
                                DRAW_ADVENTURE_ICON(
                                    m_objectIcons[H2EnumIndex(TILESET_OBJNHAUN)],
                                    s_drawPixelX - CELL_CENTER_PIXEL,
                                    s_drawPixelY,
                                    (m_animationFrame + mapX + mapY) % MINE_GHOST_FRAME_COUNT,
                                    ICON_DRAW_CLIP
                                );
                            } else if (s_drawMine->guardianType != CREATURE_NONE) {
                                DRAW_ADVENTURE_ICON(
                                    m_objectIcons[H2EnumIndex(TILESET_OBJNXTRA)],
                                    s_drawPixelX - CELL_PIXELS,
                                    s_drawPixelY,
                                    H2EnumIndex(s_drawMine->guardianType) - H2EnumIndex(CREATURE_EARTH_ELEMENTAL),
                                    ICON_DRAW_CLIP
                                );
                            }
                        }
                    }

                    if (s_drawCell->m_objectTileset == TILESET_MONS32) {
                        if (mapX == m_combatMonsterX && mapY == m_combatMonsterY) {
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(TILESET_MINIMON)],
                                s_drawPixelX + CELL_CENTER_PIXEL,
                                s_drawPixelY + OBJECT_BASELINE_Y,
                                s_drawCell->m_objectIndex * MONSTER_FRAME_STRIDE
                                    + (m_combatMonsterFacingLeft != false ? MONSTER_FACING_FRAME_BASE + 1
                                                                     : MONSTER_FACING_FRAME_BASE),
                                ICON_DRAW_CLIP
                            );
                        } else {
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(TILESET_MINIMON)],
                                s_drawPixelX + CELL_CENTER_PIXEL,
                                s_drawPixelY + OBJECT_BASELINE_Y,
                                s_drawCell->m_objectIndex * MONSTER_FRAME_STRIDE,
                                ICON_DRAW_CLIP
                            );
                            if (s_drawCell->m_objectIndex == MONSTER_SPECIAL_FRAME_FIRST
                                || s_drawCell->m_objectIndex == MONSTER_SPECIAL_FRAME_LAST) {
                                s_drawMonsterFrame =
                                    m_animationPhases[mapX & ANIMATION_PHASE_COLUMN_MASK]
                                    % UPDATE_ANIMATION_PHASES;
                            } else {
                                s_drawMonsterFrame = monAnimDrawFrame
                                    [m_animationPhases[mapX & ANIMATION_PHASE_COLUMN_MASK]];
                            }
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(TILESET_MINIMON)],
                                s_drawPixelX + CELL_CENTER_PIXEL,
                                s_drawPixelY + OBJECT_BASELINE_Y,
                                s_drawCell->m_objectIndex * MONSTER_FRAME_STRIDE
                                    + s_drawMonsterFrame + MONSTER_ANIMATION_FRAME_OFFSET,
                                ICON_DRAW_CLIP
                            );
                        }
                    }
                }

                if (s_drawCell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_BOAT))) {
                    s_drawPlayerColor = -1;
                    s_drawHeroType = HERO_TYPE_BOAT;
                    s_drawHeroFrame =
                        GetCursorBaseFrame(gpGame->m_boats[s_drawCell->m_objectMetadata].direction);
                    s_drawHasHero = true;
                    s_drawHeroYOffset = HERO_BOAT_Y_OFFSET;
                } else {
                    s_drawHeroYOffset = 0;
                    if (s_drawCell->m_triggerType
                        == (MAP_ACTION_TRIGGER(MAP_OBJECT_HERO_INTERACTION))) {
                        s_drawHero = gpGame->GetHero(s_drawCell->m_objectMetadata);
                        s_drawPlayerColor = gpGame->m_players[H2EnumIndex(s_drawHero->m_owner)].m_color;
                        s_drawHeroType =
                            s_drawHero->IsEmbarked()
                                ? HERO_TYPE_BOAT
                                : static_cast<HeroCursorType>(s_drawHero->m_faction);
                        s_drawHeroFrame = GetCursorBaseFrame(s_drawHero->m_direction);
                        s_drawHasHero = true;
                        if (s_drawHero->IsEmbarked()) {
                            s_drawHeroYOffset = HERO_BOAT_Y_OFFSET;
                        }
                    }
                }

                if (s_drawHasHero) {
                    if (s_drawHeroFrame & HERO_FRAME_MIRROR_FLAG) {
                        if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW)))) {
                            if (m_drawHeroShadows != 0 && s_drawHeroType != HERO_TYPE_BOAT) {
                                cursorFrame = s_drawHeroFrame & HERO_FRAME_INDEX_MASK;
                                if (cursorFrame == CURSOR_HERO_TURN_FRAME_51) {
                                    cursorFrame = CURSOR_HERO_TURN_SHADOW_FRAME_56;
                                }
                                if (cursorFrame == CURSOR_HERO_TURN_FRAME_50) {
                                    cursorFrame = CURSOR_HERO_TURN_SHADOW_FRAME_57;
                                }
                                if (cursorFrame == CURSOR_HERO_TURN_FRAME_49) {
                                    cursorFrame = CURSOR_HERO_TURN_SHADOW_FRAME_58;
                                }
                                if (cursorFrame == CURSOR_HERO_TURN_FRAME_47) {
                                    cursorFrame = CURSOR_HERO_TURN_SHADOW_FRAME_55;
                                }
                                if (cursorFrame == CURSOR_HERO_TURN_FRAME_46) {
                                    cursorFrame = CURSOR_HERO_TURN_SHADOW_FRAME_55;
                                }
                                DRAW_ADVENTURE_ICON(
                                    m_shadowIcon,
                                    s_drawPixelX,
                                    s_drawPixelY + CELL_LAST_PIXEL,
                                    cursorFrame
                                        + (cursorFrame >= HERO_SHADOW_FRAME_FIRST
                                                   && cursorFrame < HERO_SHADOW_FRAME_END
                                               ? HERO_SHADOW_FRAME_OFFSET
                                               : 0),
                                    ICON_DRAW_CLIP
                                );
                            }
                            if (m_drawHeroShadows != 0 && s_drawHeroType == HERO_TYPE_BOAT) {
                                boatFrameIndex = s_drawHeroFrame & HERO_FRAME_INDEX_MASK;
                                DRAW_ADVENTURE_ICON(
                                    m_boatShadowIcon,
                                    s_drawPixelX,
                                    s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                    boatFrameIndex
                                        + (boatFrameIndex >= HERO_SHADOW_FRAME_FIRST
                                                   && boatFrameIndex < HERO_SHADOW_FRAME_END
                                               ? HERO_SHADOW_FRAME_END
                                               : 0),
                                    ICON_DRAW_CLIP
                                );
                            }
                        } else {
                            if (s_drawHeroType == HERO_TYPE_BOAT
                                && (s_drawCell->m_flags & H2EnumIndex(MAP_CELL_SHORE)) == 0) {
                                DRAW_FLIPPED_ADVENTURE_ICON(
                                    m_heroIcons[HERO_ICON_FROTH],
                                    s_drawPixelX + CELL_PIXELS,
                                    s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                    s_drawHeroFrame & HERO_FRAME_INDEX_MASK,
                                    ICON_DRAW_CLIP
                                );
                            }
                            DRAW_FLIPPED_ADVENTURE_ICON(
                                m_heroIcons[H2EnumIndex(s_drawHeroType)],
                                s_drawPixelX + CELL_PIXELS,
                                s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                s_drawHeroFrame & HERO_FRAME_INDEX_MASK,
                                ICON_DRAW_CLIP
                            );
                            if (s_drawPlayerColor != -1) {
                                if (s_drawHeroType == HERO_TYPE_BOAT) {
                                    DRAW_FLIPPED_ADVENTURE_ICON(
                                        m_boatFlagIcons[s_drawPlayerColor],
                                        s_drawPixelX + CELL_PIXELS,
                                        s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                        s_drawHeroFrame & HERO_FRAME_INDEX_MASK,
                                        ICON_DRAW_CLIP
                                    );
                                } else {
                                    DRAW_FLIPPED_ADVENTURE_ICON(
                                        m_flagIcons[s_drawPlayerColor],
                                        s_drawPixelX + CELL_PIXELS,
                                        s_drawPixelY + CELL_LAST_PIXEL,
                                        (s_drawHeroFrame & HERO_FRAME_INDEX_MASK)
                                            + m_animationFrame % PLAYER_FLAG_FRAME_COUNT
                                            + PLAYER_FLAG_FRAME_BASE,
                                        ICON_DRAW_CLIP
                                    );
                                }
                            }
                        }
                    } else {
                        if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW)))) {
                            if (m_drawHeroShadows != 0 && s_drawHeroType != HERO_TYPE_BOAT
                                && (H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW)))) {
                                DRAW_ADVENTURE_ICON(
                                    m_shadowIcon,
                                    s_drawPixelX,
                                    s_drawPixelY + CELL_LAST_PIXEL,
                                    s_drawHeroFrame,
                                    ICON_DRAW_CLIP
                                );
                            }
                            if (m_drawHeroShadows != 0 && s_drawHeroType == HERO_TYPE_BOAT) {
                                DRAW_ADVENTURE_ICON(
                                    m_boatShadowIcon,
                                    s_drawPixelX,
                                    s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                    s_drawHeroFrame,
                                    ICON_DRAW_CLIP
                                );
                            }
                        } else {
                            if (s_drawHeroType == HERO_TYPE_BOAT
                                && (s_drawCell->m_flags & H2EnumIndex(MAP_CELL_SHORE)) == 0) {
                                DRAW_ADVENTURE_ICON(
                                    m_heroIcons[HERO_ICON_FROTH],
                                    s_drawPixelX,
                                    s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                    s_drawHeroFrame,
                                    ICON_DRAW_CLIP
                                );
                            }
                            DRAW_ADVENTURE_ICON(
                                m_heroIcons[H2EnumIndex(s_drawHeroType)],
                                s_drawPixelX,
                                s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                s_drawHeroFrame,
                                ICON_DRAW_CLIP
                            );
                            if (s_drawPlayerColor != -1) {
                                if (s_drawHeroType == HERO_TYPE_BOAT) {
                                    DRAW_ADVENTURE_ICON(
                                        m_boatFlagIcons[s_drawPlayerColor],
                                        s_drawPixelX,
                                        s_drawPixelY + s_drawHeroYOffset + CELL_LAST_PIXEL,
                                        s_drawHeroFrame & HERO_FRAME_INDEX_MASK,
                                        ICON_DRAW_CLIP
                                    );
                                } else {
                                    DRAW_ADVENTURE_ICON(
                                        m_flagIcons[s_drawPlayerColor],
                                        s_drawPixelX,
                                        s_drawPixelY + CELL_LAST_PIXEL,
                                        (s_drawHeroFrame & HERO_FRAME_INDEX_MASK)
                                            + m_animationFrame % PLAYER_FLAG_FRAME_COUNT
                                            + PLAYER_FLAG_FRAME_BASE,
                                        ICON_DRAW_CLIP
                                    );
                                }
                            }
                        }
                    }
                }

                if (m_cursorActive != false && (s_drawCell->m_flags & H2EnumIndex(MAP_CELL_HERO)) != 0
                    && (m_comboHeroDrawn == false || (H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW))))
                    && mapX == m_mapOriginX + VIEW_CENTER_CELL
                    && mapY == m_mapOriginY + VIEW_CENTER_CELL) {
                    if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_HERO_SHADOW)))) {
                        cursorSuppressed = 1;
                    } else {
                        DrawCursorShadow();
                        DrawCursor();
                        m_comboHeroDrawn = true;
                    }
                }
            }

            if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY))) || (H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY_TOP)))) {
                if ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY)))
                    && s_drawCell->m_objectIndex != MAPCELL_SPRITE_NONE) {
                    if (s_drawCell->m_objectDrawnAsOverlay
                        && (gbDrawingPuzzle == false
                            || bPuzzleDraw[H2EnumIndex(s_drawCell->m_objectTileset)])) {
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawCell->m_objectIndex,
                            ICON_DRAW_NO_CLIP
                        );
                        if (s_drawCell->m_animatedObject) {
                            s_drawAnimationLength = GetIconEntry(
                                                        m_objectIcons
                                                            [H2EnumIndex(s_drawCell->m_objectTileset)],
                                                        s_drawCell->m_objectIndex
                            )
                                                        ->flags;
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawCell->m_objectTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawCell->m_objectIndex + m_animationFrame % s_drawAnimationLength
                                    + 1,
                                ICON_DRAW_NO_CLIP
                            );
                        }
                    }

                    if (s_drawCell->m_extraIndex != 0
                        && m_mapData->Extra(s_drawCell->m_extraIndex)->objectIndex
                               != MAPCELL_SPRITE_NONE) {
                        s_drawExtra = m_mapData->Extra(s_drawCell->m_extraIndex);
                    } else {
                        s_drawExtra = NULL;
                    }
                    while (s_drawExtra != NULL) {
                        if (s_drawExtra->objectDrawnAsOverlay
                            && (gbDrawingPuzzle == false
                                || bPuzzleDraw[H2EnumIndex(s_drawExtra->objectTileset)])) {
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawExtra->objectIndex,
                                ICON_DRAW_NO_CLIP
                            );
                            if (s_drawExtra->animatedObject) {
                                s_drawAnimationLength =
                                    GetIconEntry(
                                        m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                        s_drawExtra->objectIndex
                                    )
                                        ->flags;
                                DRAW_ADVENTURE_ICON(
                                    m_objectIcons[H2EnumIndex(s_drawExtra->objectTileset)],
                                    s_drawPixelX,
                                    s_drawPixelY,
                                    s_drawExtra->objectIndex + m_animationFrame % s_drawAnimationLength
                                        + 1,
                                    ICON_DRAW_NO_CLIP
                                );
                            }
                        }
                        if (s_drawExtra->nextIndex != 0
                            && m_mapData->Extra(s_drawExtra->nextIndex)->objectIndex
                                   != MAPCELL_SPRITE_NONE) {
                            s_drawExtra = m_mapData->Extra(s_drawExtra->nextIndex);
                        } else {
                            s_drawExtra = NULL;
                        }
                    }
                }

                if (s_drawCell->m_overlayIndex != MAPCELL_SPRITE_NONE
                    && (((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY))) && !s_drawCell->m_drawOverlayOnTop)
                        || ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY_TOP)))
                            && s_drawCell->m_drawOverlayOnTop))
                    && (gbDrawingPuzzle == false
                        || bPuzzleDraw[H2EnumIndex(s_drawCell->m_overlayTileset)])) {
                    DRAW_ADVENTURE_ICON(
                        m_objectIcons[H2EnumIndex(s_drawCell->m_overlayTileset)],
                        s_drawPixelX,
                        s_drawPixelY,
                        s_drawCell->m_overlayIndex,
                        s_drawCell->m_overlayTileset == TILESET_FLAG32 ? ICON_DRAW_CLIP
                                                                       : ICON_DRAW_NO_CLIP
                    );
                    if (s_drawCell->m_animatedOverlay) {
                        s_drawAnimationLength =
                            GetIconEntry(
                                m_objectIcons[H2EnumIndex(s_drawCell->m_overlayTileset)],
                                s_drawCell->m_overlayIndex
                            )
                                ->flags;
                        DRAW_ADVENTURE_ICON(
                            m_objectIcons[H2EnumIndex(s_drawCell->m_overlayTileset)],
                            s_drawPixelX,
                            s_drawPixelY,
                            s_drawCell->m_overlayIndex + m_animationFrame % s_drawAnimationLength + 1,
                            ICON_DRAW_NO_CLIP
                        );
                    }
                }

                if (s_drawCell->m_extraIndex != 0
                    && m_mapData->Extra(s_drawCell->m_extraIndex)->overlayIndex
                           != MAPCELL_SPRITE_NONE) {
                    s_drawExtra = m_mapData->Extra(s_drawCell->m_extraIndex);
                } else {
                    s_drawExtra = NULL;
                }
                while (s_drawExtra != NULL) {
                    if (((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY))) && !s_drawExtra->drawOverlayOnTop)
                        || ((H2EnumIndex((drawMask) & (ADVMGR_DRAW_OVERLAY_TOP)))
                            && s_drawExtra->drawOverlayOnTop)) {
                        if (gbDrawingPuzzle == false
                            || bPuzzleDraw[H2EnumIndex(s_drawExtra->overlayTileset)]) {
                            DRAW_ADVENTURE_ICON(
                                m_objectIcons[H2EnumIndex(s_drawExtra->overlayTileset)],
                                s_drawPixelX,
                                s_drawPixelY,
                                s_drawExtra->overlayIndex,
                                s_drawExtra->overlayTileset == TILESET_FLAG32 ? ICON_DRAW_CLIP
                                                                              : ICON_DRAW_NO_CLIP
                            );
                            if (s_drawExtra->animatedOverlay) {
                                s_drawAnimationLength =
                                    GetIconEntry(
                                        m_objectIcons[H2EnumIndex(s_drawExtra->overlayTileset)],
                                        s_drawExtra->overlayIndex
                                    )
                                        ->flags;
                                DRAW_ADVENTURE_ICON(
                                    m_objectIcons[H2EnumIndex(s_drawExtra->overlayTileset)],
                                    s_drawPixelX,
                                    s_drawPixelY,
                                    s_drawExtra->overlayIndex + m_animationFrame % s_drawAnimationLength
                                        + 1,
                                    ICON_DRAW_NO_CLIP
                                );
                            }
                        }
                    }
                    if (s_drawExtra->nextIndex != 0
                        && m_mapData->Extra(s_drawExtra->nextIndex)->overlayIndex
                               != MAPCELL_SPRITE_NONE) {
                        s_drawExtra = m_mapData->Extra(s_drawExtra->nextIndex);
                    } else {
                        s_drawExtra = NULL;
                    }
                }
            }
        }
    }
}

class mapCell* advManager::GetCell(i32 x, i32 y) {
    if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT) {
        return m_mapData->GetCell(0, 0);
    } else {
        return m_mapData->GetCell(x, y);
    }
}

void advManager::UpdateRadar(i32 updateScreen, b32 partial) {
    u8* line;
    u8* pixelPointer;
    u8 color = RADAR_UNSEEN_COLOR;
    i32 xrem;
    i32 ymod;
    i32 unusedWidth [[maybe_unused]];
    i32 offX;
    i32 delta [[maybe_unused]];
    float fScale;
    i32 townx;
    i32 towny;
    i32 frame;
    i32 oldColor [[maybe_unused]];
    b32 bNoFrame;
    i32 i;
    i32 j;
    i32 unusedX [[maybe_unused]];
    i32 minX;
    i32 minY;
    i32 maxX;
    i32 maxY;
    mapCell* cell;
    H2EnumStorage<TilesetId, i32> setId;
    i32 owner;

    if (partial == false) {
        minX = 0;
        minY = 0;
        maxX = MAP_WIDTH - 1;
        maxY = MAP_HEIGHT - 1;
    } else {
        minX = m_mapOriginX - RADAR_PARTIAL_MARGIN;
        minY = m_mapOriginY - RADAR_PARTIAL_MARGIN;
        maxX = m_mapOriginX + RADAR_PARTIAL_SPAN;
        maxY = m_mapOriginY + RADAR_PARTIAL_SPAN;
        if (minX < 0) {
            minX = 0;
        }
        if (minY < 0) {
            minY = 0;
        }
        if (maxX > MAP_WIDTH - 1) {
            maxX = MAP_WIDTH - 1;
        }
        if (maxY > MAP_HEIGHT - 1) {
            maxY = MAP_HEIGHT - 1;
        }
    }

    if (gbThisNetHumanPlayer[giCurPlayer] == false) {
        return;
    }

    gpAdvManager->m_heroesLogoShown = false;
    xrem = ymod = 0;
    switch (MAP_HEIGHT) {
        case MAP_DIMENSION_SMALL:
            line = gpWindowManager->m_screen->m_pixels
                   + (minY * ADVENTURE_RADAR_SMALL_CELL_PIXELS + ADVENTURE_RADAR_TOP)
                         * LOGICAL_SCREEN_WIDTH
                   + ADVENTURE_RADAR_LEFT;
            offX = minX * ADVENTURE_RADAR_SMALL_CELL_PIXELS;
            break;
        case MAP_DIMENSION_MEDIUM:
            line = gpWindowManager->m_screen->m_pixels
                   + (minY * ADVENTURE_RADAR_MEDIUM_CELL_PIXELS + ADVENTURE_RADAR_TOP)
                         * LOGICAL_SCREEN_WIDTH
                   + ADVENTURE_RADAR_LEFT;
            offX = minX * ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
            break;
        case MAP_DIMENSION_LARGE:
            line = gpWindowManager->m_screen->m_pixels
                   + (minY
                      + (minY + ADVENTURE_RADAR_LARGE_SCALE_ROUNDING)
                            / ADVENTURE_RADAR_LARGE_SCALE_DIVISOR
                      + ADVENTURE_RADAR_TOP)
                         * LOGICAL_SCREEN_WIDTH
                   + ADVENTURE_RADAR_LEFT;
            offX = minX
                   + (minX + ADVENTURE_RADAR_LARGE_SCALE_ROUNDING)
                         / ADVENTURE_RADAR_LARGE_SCALE_DIVISOR;
            xrem = minX % ADVENTURE_RADAR_LARGE_SCALE_DIVISOR;
            ymod = minY % ADVENTURE_RADAR_LARGE_SCALE_DIVISOR;
            break;
        default:
            line = gpWindowManager->m_screen->m_pixels
                   + (minY + ADVENTURE_RADAR_TOP) * LOGICAL_SCREEN_WIDTH + ADVENTURE_RADAR_LEFT;
            offX = minX;
            break;
    }

    for (j = minY; j <= maxY; ++j) {
        pixelPointer = line + offX;
        switch (MAP_HEIGHT) {
            case MAP_DIMENSION_SMALL:
                line += H2EnumIndex(LOGICAL_SCREEN_WIDTH) * ADVENTURE_RADAR_SMALL_CELL_PIXELS;
                break;
            case MAP_DIMENSION_MEDIUM:
                line += H2EnumIndex(LOGICAL_SCREEN_WIDTH) * ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                break;
            case MAP_DIMENSION_LARGE:
                ++ymod;
                if (ymod > ADVENTURE_RADAR_LARGE_SCALE_DIVISOR - 1) {
                    ymod = 0;
                }
                if (ymod != 0) {
                    line += LOGICAL_SCREEN_WIDTH;
                } else {
                    line += H2EnumIndex(LOGICAL_SCREEN_WIDTH) * ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                }
                break;
            case MAP_DIMENSION_XLARGE:
                line += LOGICAL_SCREEN_WIDTH;
                break;
        }

        for (i = minX; i <= maxX; ++i) {
            if (gbAllBlack != false || (MAP_EXTRA_AT_WFIRST(i, j) & giCurPlayerBit) == 0) {
                color = RADAR_UNSEEN_COLOR;
            } else {
                cell = m_mapData->GetCell(i, j);
                if ((cell->m_flags & H2EnumIndex(MAP_CELL_HERO)) != 0
                    && i == m_mapOriginX + VIEW_CENTER_CELL
                    && j == m_mapOriginY + VIEW_CENTER_CELL) {
                    color = gOwnerColors[gpGame->m_players[giCurPlayer].m_color];
                } else {
                    if ((cell->m_triggerType & MAP_TRIGGER_TYPE_MASK)
                        == MAP_OBJECT_HERO_INTERACTION) {
                        owner = gpGame->m_heroOwners[cell->m_objectMetadata];
                        if (owner == giCurPlayer) {
                            color = gOwnerColors
                                [owner < 0 ? RADAR_NEUTRAL_OWNER
                                           : gpGame->m_players[owner].m_color];
                        }
                    } else {
                        setId = -1;
                        if (cell->m_objectIndex != MAPCELL_SPRITE_NONE) {
                            setId = cell->m_objectTileset;
                        } else if (cell->m_overlayIndex != MAPCELL_SPRITE_NONE) {
                            setId = cell->m_overlayTileset;
                        }

                        if (cell->m_triggerType == MAP_OBJECT_CASTLE
                            || (setId == TILESET_FLAG32 && i > 0
                                && i < MAP_WIDTH - 1
                                && m_mapData->GetCell(i - 1, j)->m_triggerType
                                       == (MAP_ACTION_TRIGGER(MAP_OBJECT_CASTLE)))
#if HOMM2_FIX_BUGS
                            || (i + 1 < MAP_WIDTH
                                && m_mapData->GetCell(i + 1, j)->m_triggerType
                                       == (MAP_ACTION_TRIGGER(MAP_OBJECT_CASTLE)))) {
#else
                            || m_mapData->GetCell(i + 1, j)->m_triggerType
                                   == (MAP_ACTION_TRIGGER(MAP_OBJECT_CASTLE))) {
#endif
                            setId = TILESET_OBJNTOWN;
                        }

                        if (setId == TILESET_X_LOC2
                            && cell->m_triggerType == MAP_OBJECT_ROCK) {
                            color = gMapColors[H2EnumIndex(CELL_TERRAIN(cell))] + RADAR_TERRAIN_SHADE;
                        } else {
                            switch (setId) {
                                case TILESET_OBJNTOWN:
                                case TILESET_OBJNTWBA:
                                    owner = gpGame->m_townOwners[cell->m_objectMetadata];
                                    townx = gpGame->m_castleRecs[cell->m_objectMetadata].m_x;
                                    towny = gpGame->m_castleRecs[cell->m_objectMetadata].m_y;
                                    color = gOwnerColors
                                        [owner < 0 ? RADAR_NEUTRAL_OWNER
                                                   : gpGame->m_players[owner].m_color];
                                    if (j < towny - RADAR_TOWN_RADIUS || j > towny
                                        || i < townx - RADAR_TOWN_RADIUS
                                        || i > townx + RADAR_TOWN_RADIUS) {
                                        goto radar_default_object;
                                    }
                                    break;
                                case TILESET_MTNSNOW:
                                case TILESET_MTNSWMP:
                                case TILESET_MTNLAVA:
                                case TILESET_MTNDSRT:
                                case TILESET_MTNDIRT:
                                case TILESET_MTNMULT:
                                case TILESET_MTNCRCK:
                                case TILESET_MTNGRAS:
                                case TILESET_TREJNGL:
                                case TILESET_TREEVIL:
                                case TILESET_TRESNOW:
                                case TILESET_TREFIR:
                                case TILESET_TREFALL:
                                case TILESET_TREDECI:
                                    switch (cell->m_triggerType) {
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_ALCHEMIST_LAB):
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_MINE):
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_SAWMILL):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_ALCHEMIST_LAB)):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_MINE)):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_SAWMILL)):
                                            owner = gpGame->m_mineOwners[cell->m_objectMetadata];
                                            color = gOwnerColors
                                                [owner < 0
                                                     ? RADAR_NEUTRAL_OWNER
                                                     : gpGame->m_players[owner].m_color];
                                            break;
                                        default:
                                            color = gMapColors[H2EnumIndex(CELL_TERRAIN(cell))]
                                                    + RADAR_TERRAIN_SHADE;
                                            break;
                                    }
                                    break;
                                default:
                                radar_default_object:
                                    switch (cell->m_triggerType) {
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_ALCHEMIST_LAB):
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_MINE):
                                        case MAP_PASSIVE_TRIGGER(MAP_OBJECT_SAWMILL):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_ALCHEMIST_LAB)):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_MINE)):
                                        case (MAP_ACTION_TRIGGER(MAP_OBJECT_SAWMILL)):
                                            owner = gpGame->m_mineOwners[cell->m_objectMetadata];
                                            color = gOwnerColors
                                                [owner < 0
                                                     ? RADAR_NEUTRAL_OWNER
                                                     : gpGame->m_players[owner].m_color];
                                            break;
                                        default:
                                            color = gMapColors[H2EnumIndex(CELL_TERRAIN(cell))];
                                            break;
                                    }
                                    break;
                            }
                        }
                    }
                }
            }

            switch (MAP_HEIGHT) {
                case MAP_DIMENSION_SMALL:
                    memset(pixelPointer, color, ADVENTURE_RADAR_SMALL_CELL_PIXELS);
                    memset(
                        pixelPointer + LOGICAL_SCREEN_WIDTH,
                        color,
                        ADVENTURE_RADAR_SMALL_CELL_PIXELS
                    );
                    memset(
                        pixelPointer
                            + H2EnumIndex(LOGICAL_SCREEN_WIDTH) * ADVENTURE_RADAR_MEDIUM_CELL_PIXELS,
                        color,
                        ADVENTURE_RADAR_SMALL_CELL_PIXELS
                    );
                    memset(
                        pixelPointer
                            + LOGICAL_SCREEN_WIDTH * (ADVENTURE_RADAR_SMALL_CELL_PIXELS - 1),
                        color,
                        ADVENTURE_RADAR_SMALL_CELL_PIXELS
                    );
                    pixelPointer += ADVENTURE_RADAR_SMALL_CELL_PIXELS;
                    break;
                case MAP_DIMENSION_MEDIUM:
                    memset(pixelPointer, color, ADVENTURE_RADAR_MEDIUM_CELL_PIXELS);
                    memset(
                        pixelPointer + LOGICAL_SCREEN_WIDTH,
                        color,
                        ADVENTURE_RADAR_MEDIUM_CELL_PIXELS
                    );
                    pixelPointer += ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                    break;
                case MAP_DIMENSION_LARGE:
                    if (xrem != 0) {
                        if (ymod != 0) {
                            pixelPointer[0] = color;
                            ++pixelPointer;
                        } else {
                            pixelPointer[0] = color;
                            pixelPointer[LOGICAL_SCREEN_WIDTH] = color;
                            ++pixelPointer;
                        }
                    } else if (ymod != 0) {
                        pixelPointer[0] = color;
                        pixelPointer[1] = color;
                        pixelPointer += ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                    } else {
                        pixelPointer[0] = color;
                        pixelPointer[1] = color;
                        pixelPointer[LOGICAL_SCREEN_WIDTH] = color;
                        pixelPointer[LOGICAL_SCREEN_WIDTH + 1] = color;
                        pixelPointer += ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                    }
                    ++xrem;
                    if (xrem > ADVENTURE_RADAR_LARGE_SCALE_DIVISOR - 1) {
                        xrem = 0;
                    }
                    break;
                case MAP_DIMENSION_XLARGE:
                    *pixelPointer++ = color;
                    break;
            }
        }
    }

    frame = RADAR_FRAME_NONE;
    bNoFrame = false;
    if (gbInViewWorld != false) {
        switch (MAP_HEIGHT) {
            case MAP_DIMENSION_SMALL:
                fScale = ADVENTURE_RADAR_SMALL_CELL_PIXELS;
                bNoFrame = true;
                break;
            case MAP_DIMENSION_MEDIUM:
                fScale = ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                if (giViewWorldScale <= VIEW_WORLD_SCALE_MIDDLE) {
                    bNoFrame = true;
                } else {
                    frame = RADAR_FRAME_VIEW_MIDDLE;
                }
                break;
            case MAP_DIMENSION_LARGE:
                fScale = 1.33f;
                if (giViewWorldScale <= VIEW_WORLD_SCALE_FAR) {
                    bNoFrame = true;
                } else if (giViewWorldScale == VIEW_WORLD_SCALE_MIDDLE) {
                    frame = RADAR_FRAME_VIEW_MIDDLE_LARGE;
                } else {
                    frame = RADAR_FRAME_VIEW_NEAR_LARGE;
                }
                break;
            default:
                fScale = 1.0f;
                if (giViewWorldScale == VIEW_WORLD_SCALE_FAR) {
                    frame = RADAR_FRAME_VIEW_FAR_XLARGE;
                } else if (giViewWorldScale == VIEW_WORLD_SCALE_MIDDLE) {
                    frame = RADAR_FRAME_VIEW_MIDDLE;
                } else {
                    frame = RADAR_FRAME_VIEW_NEAR_XLARGE;
                }
                break;
        }
    } else {
        switch (MAP_HEIGHT) {
            case MAP_DIMENSION_SMALL:
                frame = RADAR_FRAME_NORMAL_SMALL;
                fScale = ADVENTURE_RADAR_SMALL_CELL_PIXELS;
                break;
            case MAP_DIMENSION_MEDIUM:
                frame = RADAR_FRAME_NORMAL_MEDIUM;
                fScale = ADVENTURE_RADAR_MEDIUM_CELL_PIXELS;
                break;
            case MAP_DIMENSION_LARGE:
                frame = RADAR_FRAME_NORMAL_LARGE;
                fScale = 1.33f;
                break;
            default:
                frame = RADAR_FRAME_NORMAL_XLARGE;
                fScale = 1.0f;
                break;
        }
    }

    if (bNoFrame == false) {
        if (gbInViewWorld != false) {
            m_radarIcon->ClipFillToBuffer(
                static_cast<i32>(iVWMapOriginX * fScale + ADVMGR_RADAR_LEFT_FLOAT),
                static_cast<i32>(iVWMapOriginY * fScale + ADVMGR_RADAR_TOP_FLOAT),
                frame,
                RADAR_VIEWPORT_COLOR,
                ICON_DRAW_NORMAL,
                ADVENTURE_RADAR_LEFT,
                ADVENTURE_RADAR_TOP,
                ADVENTURE_RADAR_SIZE,
                ADVENTURE_RADAR_SIZE
            );
        } else {
            m_radarIcon->ClipFillToBuffer(
                static_cast<i32>(m_mapOriginX * fScale + ADVMGR_RADAR_LEFT_FLOAT),
                static_cast<i32>(m_mapOriginY * fScale + ADVMGR_RADAR_TOP_FLOAT),
                frame,
                RADAR_VIEWPORT_COLOR,
                ICON_DRAW_NORMAL,
                ADVENTURE_RADAR_LEFT,
                ADVENTURE_RADAR_TOP,
                ADVENTURE_RADAR_SIZE,
                ADVENTURE_RADAR_SIZE
            );
        }
    }

    if (updateScreen != 0) {
        if (partial != false) {
            gpWindowManager->UpdateScreenRegion(
                static_cast<i32>(minX * fScale + ADVMGR_RADAR_LEFT_FLOAT),
                static_cast<i32>(minY * fScale + ADVMGR_RADAR_TOP_FLOAT),
                static_cast<i32>((maxX - minX + 1) * fScale),
                static_cast<i32>((maxY - minY + 1) * fScale)
            );
        } else {
            gpWindowManager->UpdateScreenRegion(
                ADVENTURE_RADAR_LEFT,
                ADVENTURE_RADAR_TOP,
                ADVENTURE_RADAR_SIZE,
                ADVENTURE_RADAR_SIZE
            );
        }
    }
}

void advManager::QuickInfo(i32 cellX, i32 cellY) {
    HeroEventFlag visitedMaskValue;
    TilesetId tileset;
    mapCell* currentCell;
    i32 posX;
    heroWindow* pWin;
    i32 iFrame;
    hero* pHero;
    i32 posY;
    char guardStr[QUICK_INFO_TEXT_CAPACITY];
    char savedTextLocal[QUICK_INFO_SAVED_TEXT_CAPACITY];
    tag_message message;
    char character [[maybe_unused]];
    i32 quickInfoShowFlag [[maybe_unused]];
    i32 j [[maybe_unused]];
    i32 expansionSite;
    char uppercaseResult;
    b32 blocked;

    quickInfoShowFlag = 1;
    currentCell = NULL;
    pHero = NULL;
    if (gpCurPlayer->CurrentHero() != -1) {
        pHero = &gpGame->m_heroRecs[gpCurPlayer->CurrentHero()];
    } else {
        pHero = NULL;
    }

    posX = cellX * CELL_PIXELS - QUICK_INFO_X_OFFSET;
    if (posX < QUICK_INFO_MIN_X) {
        posX = QUICK_INFO_MIN_X;
    }
    if (posX + QUICK_INFO_WIDTH > QUICK_INFO_RIGHT) {
        posX = QUICK_INFO_RIGHT_X;
    }

    posY = cellY * CELL_PIXELS - QUICK_INFO_Y_OFFSET;
    if (posY < QUICK_INFO_MIN_Y) {
        posY = QUICK_INFO_MIN_Y;
    }
    if (posY + QUICK_INFO_HEIGHT > QUICK_INFO_BOTTOM) {
        posY = QUICK_INFO_BOTTOM_Y;
    }

    pWin = new heroWindow(
        posX,
        posY,
        "qwikinfo.bin"
    );
    if (pWin == NULL) {
        MemError();
    }
    visitedMaskValue = HERO_EVENT_NONE;

    if (m_mapOriginX + cellX < 0 || m_mapOriginX + cellX >= MAP_WIDTH || m_mapOriginY + cellY < 0
        || m_mapOriginY + cellY >= MAP_HEIGHT) {
        sprintf(
            gText,
            "%s",
            localization::Tr("adventure.quick.border")
        );
    } else {
        currentCell = GetCell(m_mapOriginX + cellX, m_mapOriginY + cellY);
        if ((MAP_EXTRA_AT_WFIRST((m_mapOriginX + cellX), m_mapOriginY + cellY)
             & giCurPlayerBit)
            == 0) {
            sprintf(
                gText,
                "%s",
                localization::Tr("adventure.quick.uncharted")
            );
        } else {

            switch (currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK) {
                case MAP_OBJECT_ARTIFACT:
                    sprintf(
                        gText,
                        "%s",
                        localization::Tr("adventure.quick.artifact")
                    );
                    break;
                case MAP_OBJECT_OBELISK:
                    if (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (gpGame->m_obeliskVisitors
                                 [currentCell->m_objectMetadata - OBELISK_INDEX_BASE]
                             & (1u << giCurPlayer))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_GAZEBO:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_gazeboVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_FORT:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_fortVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_WITCH_DOCTOR_HUT:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_witchDoctorVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_MERCENARY_CAMP:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_mercenaryCampVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_STANDING_STONES:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_standingStoneVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_TREE_OF_KNOWLEDGE:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_treeKnowledgeVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_XANADU:
                    if (pHero != NULL
                        && (H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (pHero->m_xanaduVisits
                             & (1u << (currentCell->m_objectMetadata & VISIT_BIT_INDEX_MASK)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                case MAP_OBJECT_BUOY:
                    visitedMaskValue = HERO_EVENT_BUOY;
                    goto quick_info_default;
                case MAP_OBJECT_FOUNTAIN:
                    visitedMaskValue = HERO_EVENT_FOUNTAIN;
                    goto quick_info_default;
                case MAP_OBJECT_OASIS:
                    visitedMaskValue = HERO_EVENT_OASIS;
                    goto quick_info_default;
                case MAP_OBJECT_FAERIE_RING:
                    visitedMaskValue = HERO_EVENT_FAERIE_RING;
                    goto quick_info_default;
                case MAP_OBJECT_TEMPLE:
                    visitedMaskValue = HERO_EVENT_TEMPLE;
                    goto quick_info_default;
                case MAP_OBJECT_WATERING_HOLE:
                    visitedMaskValue = HERO_EVENT_WATERING_HOLE;
                    goto quick_info_default;
                case MAP_OBJECT_MAGIC_WELL:
                    visitedMaskValue = HERO_EVENT_MAGIC_WELL;
                    goto quick_info_default;
                case MAP_OBJECT_IDOL:
                    visitedMaskValue = HERO_EVENT_IDOL;
                    goto quick_info_default;
                case MAP_OBJECT_NONE:
                case MAP_OBJECT_MAP_EVENT:
                case MAP_OBJECT_COAST:
                case MAP_OBJECT_RANDOM_ULTIMATE_ARTIFACT:
                case MAP_OBJECT_MOSSY_ROCK:
                    if ((currentCell->m_objectIndex != MAPCELL_SPRITE_NONE
                         && currentCell->m_objectTileset != TILESET_DUMMY)
                        || currentCell->m_overlayIndex != MAPCELL_SPRITE_NONE
                        || CELL_TERRAIN(currentCell) == TERRAIN_WATER) {
                        blocked = true;
                    } else {
                        blocked = false;
                    }
                    sprintf(
                        gText,
                        "%s\n%s",
                        gTerrainNames[H2EnumIndex(CELL_TERRAIN(currentCell))],
                        blocked ? localization::Tr("adventure.quick_info.cannot_dig")
                                : localization::Tr("adventure.quick_info.can_dig")
                    );
                    break;
                case MAP_OBJECT_ABANDONED_MINE:
                    sprintf(
                        gText,
                        "%s",
                        gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)]
                    );
                    goto quick_info_guarded;
                case MAP_OBJECT_MINE:
                    if (gpGame->m_mines[currentCell->m_objectMetadata].guardianType
                        != CREATURE_NONE) {
                        sprintf(
                            gText,
                            "%s",
                            gMineNames[H2EnumIndex(gpGame->m_mines[currentCell->m_objectMetadata]
                                               .resourceType)]
                        );
                    quick_info_guarded:
                        sprintf(
                            guardStr,
                            localization::Tr("adventure.quick_info.guarded_by"),
                            GetArmySizeName(
                                gpGame->m_mines[currentCell->m_objectMetadata].guardianCount,
                                ARMY_SIZE_NAME_INLINE
                            ),
                            gArmyNamesPlural[H2EnumIndex(gpGame->m_mines[currentCell->m_objectMetadata]
                                                     .guardianType)]
                        );
                        strcat(gText, guardStr);
                    } else {
                        sprintf(
                            gText,
                            "%s",
                            gMineNames[H2EnumIndex(gpGame->m_mines[currentCell->m_objectMetadata]
                                               .resourceType)]
                        );
                    }
                    break;
                case MAP_OBJECT_RESOURCE:
                    sprintf(
                        gText,
                        "%s",
                        gResourceNames[currentCell->m_objectIndex / MAP_ITEM_FRAME_STRIDE]
                    );
                    break;
                case MAP_OBJECT_MONSTER:
                    if (IsCrystalBallInEffect(
                            m_mapOriginX + cellX,
                            m_mapOriginY + cellY,
                            CRYSTAL_BALL_RADIUS
                        )) {
                        sprintf(
                            gText,
                            "%d %s",
                            currentCell->m_objectMetadata & H2EnumIndex(MAP_MONSTER_COUNT_MASK),
                            gArmyNamesPlural[currentCell->m_objectIndex]
                        );
                    } else {
                        sprintf(
                            gText,
                            "%s %s",
                            GetArmySizeName(
                                currentCell->m_objectMetadata & H2EnumIndex(MAP_MONSTER_COUNT_MASK),
                                ARMY_SIZE_NAME_SENTENCE
                            ),
                            gArmyNamesPlural[currentCell->m_objectIndex]
                        );
                    }
                    break;
                case MAP_OBJECT_BARRIER:
                case MAP_OBJECT_TRAVELER_TENT:
                    if ((H2EnumIndex((currentCell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                        sprintf(
                            gText,
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            xBarrierColor[currentCell->m_objectMetadata & EVENT_BARRIER_COLOR_MASK]
                        );
                        uppercaseResult = static_cast<char>(
                            toupper(static_cast<i32>(static_cast<i8>(gText[0])))
                        );
                        gText[0] = uppercaseResult;
                    } else {
                        sprintf(gText, "%s", gTerrainNames[H2EnumIndex(CELL_TERRAIN(currentCell))]);
                    }
                    break;
                case MAP_OBJECT_EXPANSION_OBJECT: {
                    character = -1;
                    if (currentCell->m_objectIndex != MAPCELL_SPRITE_NONE) {
                        iFrame = currentCell->m_objectIndex;
                        tileset = currentCell->m_objectTileset;
                    } else {
                        iFrame = currentCell->m_overlayIndex;
                        tileset = currentCell->m_overlayTileset;
                    }
                    expansionSite = H2EnumIndex(GENERIC_SITE_UNKNOWN);
                    switch (tileset) {
                        case TILESET_X_LOC1:
                            if (iFrame < 0) {
                                break;
                            } else {
                                if (iFrame < X_LOC1_ALCHEMIST_TOWER_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_ALCHEMIST_TOWER);
                                } else if (iFrame < X_LOC1_ARENA_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_ARENA);
                                    visitedMaskValue = HERO_EVENT_ARENA;
                                }
                            }
                            break;
                        case TILESET_X_LOC2:
                            if (iFrame < 0) {
                                break;
                            } else {
                                if (iFrame < X_LOC2_STABLES_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_STABLES);
                                    visitedMaskValue = HERO_EVENT_STABLES;
                                } else if (iFrame < X_LOC2_UNKNOWN_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_UNKNOWN);
                                } else if (iFrame < X_LOC2_MERMAID_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_MERMAID);
                                    visitedMaskValue = HERO_EVENT_MERMAID;
                                } else if (iFrame < X_LOC2_SIRENS_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_SIRENS);
                                    visitedMaskValue = HERO_EVENT_SIRENS;
                                }
                            }
                            break;
                        case TILESET_X_LOC3:
                            if (iFrame < 0) {
                                break;
                            } else {
                                if (iFrame < X_LOC3_HUT_OF_MAGI_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_HUT_OF_MAGI);
                                } else if (iFrame < X_LOC3_EYE_OF_MAGI_FRAME_END) {
                                    expansionSite = H2EnumIndex(GENERIC_SITE_EYE_OF_MAGI);
                                }
                            }
                            break;
                    }
                    if (expansionSite == H2EnumIndex(GENERIC_SITE_UNKNOWN)) {
                        sprintf(
                            gText,
                            localization::Tr("adventure.quick.unknown")
                        );
                    } else {
                        sprintf(gText, xGenericSiteNames[expansionSite]);
                    }
                    if (pHero != NULL && visitedMaskValue != HERO_EVENT_NONE) {
                        strcat(
                            gText,
                            "\n\n"
                        );
                        strcat(
                            gText,
                            (H2EnumIndex((pHero->m_eventFlags) & (visitedMaskValue)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    }
                    break;
                }
                case MAP_OBJECT_EXPANSION_DWELLING: {
                    if (currentCell->m_overlayIndex == MAPCELL_SPRITE_NONE) {
                        iFrame = currentCell->m_objectIndex;
                        tileset = currentCell->m_objectTileset;
                    } else {
                        iFrame = currentCell->m_overlayIndex;
                        tileset = currentCell->m_overlayTileset;
                    }
                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_UNKNOWN);
                    switch (tileset) {
                        case TILESET_X_LOC1:
                            if (iFrame < RECRUITMENT_START) {
                                break;
                            } else {
                                if (iFrame < X_LOC1_BARROW_MOUNDS_FRAME_END) {
                                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_BARROW_MOUNDS);
                                } else if (iFrame < X_LOC1_EARTH_ALTAR_FRAME_END) {
                                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_EARTH_ALTAR);
                                } else if (iFrame < X_LOC1_AIR_ALTAR_FRAME_END) {
                                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_AIR_ALTAR);
                                } else if (iFrame < X_LOC1_FIRE_ALTAR_FRAME_END) {
                                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_FIRE_ALTAR);
                                } else if (iFrame < X_LOC1_WATER_ALTAR_FRAME_END) {
                                    expansionSite = H2EnumIndex(RECRUITMENT_SITE_WATER_ALTAR);
                                }
                            }
                            break;
                    }
                    if (expansionSite == H2EnumIndex(RECRUITMENT_SITE_UNKNOWN)) {
                        sprintf(
                            gText,
                            localization::Tr("adventure.quick.unknown")
                        );
                    } else {
                        sprintf(gText, xRecruitmentSiteNames[expansionSite]);
                    }
                    break;
                }
                case MAP_OBJECT_ROCK:
                    if (currentCell->m_objectTileset == TILESET_X_LOC2) {
                        sprintf(
                            gText,
                            localization::Tr("adventure.quick.reefs")
                        );
                    } else {
                        goto quick_info_default;
                    }
                    break;
                default:
                quick_info_default:
                    if (visitedMaskValue != HERO_EVENT_NONE && pHero != NULL) {
                        sprintf(
                            gText,
                            "%s\n\n%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)],
                            (H2EnumIndex((pHero->m_eventFlags) & (visitedMaskValue)))
                                ? localization::Tr("adventure.quick.already_visited")
                                : localization::Tr("adventure.quick.not_visited")
                        );
                    } else {
                        sprintf(
                            gText,
                            "%s",
                            gQuickViewText[H2EnumIndex(currentCell->m_triggerType & MAP_TRIGGER_TYPE_MASK)]
                        );
                    }
                    break;
            }
        }
    }

    strcpy(savedTextLocal, gText);
    if (giDebugLevel > 0 && currentCell != NULL) {
        sprintf(
            gText,
            "gi%d obtile%d obi%d ot%d ei%d bl%d %s X%d Y%d",
            currentCell->m_terrainImageIndex,
            currentCell->m_objectTileset,
            currentCell->m_objectIndex,
            H2EnumIndex(currentCell->m_triggerType),
            currentCell->m_objectMetadata,
            currentCell->m_flags & H2EnumIndex(MAP_CELL_OCCUPIED),
            savedTextLocal,
            m_mapOriginX + cellX,
            m_mapOriginY + cellY
        );
    }
    SET_WIDGET_MESSAGE(message, WIDGET_COMMAND_SET_TEXT, 1);
    message.payload.widget.data.text = gText;
    pWin->BroadcastMessage(message);
    gpWindowManager->AddWindow(pWin, -1, 1);
    QuickViewWait();
    gpWindowManager->RemoveWindow(pWin);
    delete pWin;
}

void advManager::UpdateHeroLocator(i32 locatorSlot, b32 drawWindow, b32 updateScreen) {
    i32 widgetBase;
    i32 whichHero;
    i32 curHero;
    tag_message message;
    i32 i;
    i32 manaFr;
    hero* heroPointer;
    i32 moveFrm;

    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }

    if (locatorSlot == -1) {
        curHero = gpCurPlayer->m_currentHero;
        DebugCheck();
        if (curHero == INVALID_HERO) {
            return;
        }
        for (i = 0; i < LOCATOR_VISIBLE_COUNT; ++i) {
            if (curHero == gpCurPlayer->m_heroIds[gpCurPlayer->m_heroLocatorPage + i]) {
                locatorSlot = i;
            }
        }
        if (locatorSlot == -1) {
            return;
        }
    }

    widgetBase = locatorSlot * LOCATOR_HERO_WIDGET_STRIDE + LOCATOR_HERO_WIDGET_BASE;
    message.type = MESSAGE_WIDGET;
    whichHero = gpCurPlayer->m_heroIds[gpCurPlayer->m_heroLocatorPage + locatorSlot];
    message.payload.widget.command = WIDGET_COMMAND_SET_FILL_COLOR;
    message.payload.widget.id = widgetBase + LOCATOR_HERO_BORDER_OFFSET;
    message.payload.widget.data.value =
        (whichHero == gpCurPlayer->m_currentHero && gpCurPlayer->m_currentHero != INVALID_HERO
         && !gbAllBlack)
            ? LOCATOR_SELECTED_COLOR
            : LOCATOR_NORMAL_COLOR;
    m_adventureWindow->BroadcastMessage(message);

    if (whichHero == INVALID_HERO || gbAllBlack) {
        message.payload.widget.id = widgetBase + LOCATOR_HERO_IMAGE_OFFSET;
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.data.value = locatorSlot + LOCATOR_HERO_EMPTY_FRAME_BASE;
        m_adventureWindow->BroadcastMessage(message);

        message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_DRAW);
        for (i = 0; i <= LOCATOR_VISIBLE_COUNT - 1; ++i) {
            message.payload.widget.id = widgetBase + i;
            m_adventureWindow->BroadcastMessage(message);
        }
    } else {
        heroPointer = gpGame->GetHero(whichHero);
        message.payload.widget.id = widgetBase + LOCATOR_HERO_IMAGE_OFFSET;
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.data.value = LOCATOR_HERO_DEFAULT_FRAME;
        m_adventureWindow->BroadcastMessage(message);

        message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED | WIDGET_FLAG_DRAW);
        for (i = 0; i <= LOCATOR_HERO_WIDGET_STRIDE - 1; ++i) {
            message.payload.widget.id = widgetBase + i;
            m_adventureWindow->BroadcastMessage(message);
        }

        moveFrm = GetMobilityFrame(heroPointer->m_remainingMobility);
        message.payload.widget.id = widgetBase + LOCATOR_HERO_MOBILITY_OFFSET;
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.data.value = moveFrm;
        m_adventureWindow->BroadcastMessage(message);

        manaFr = GetManaFrame(heroPointer->m_spellPoints);
        message.payload.widget.id = widgetBase + LOCATOR_HERO_MANA_OFFSET;
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.data.value = manaFr;
        m_adventureWindow->BroadcastMessage(message);

        message.payload.widget.id = widgetBase + LOCATOR_HERO_PORTRAIT_OFFSET;
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.data.value = H2EnumIndex(heroPointer->m_portrait);
        m_adventureWindow->BroadcastMessage(message);
    }

    if (drawWindow) {
        m_adventureWindow->DrawWindow(
            LOCATOR_HERO_DRAW_LEFT,
            widgetBase,
            widgetBase + LOCATOR_HERO_BORDER_OFFSET
        );
        if (updateScreen) {
            gpWindowManager->UpdateScreenRegion(
                LOCATOR_SCREEN_LEFT,
                locatorSlot * LOCATOR_SCREEN_ROW_HEIGHT + LOCATOR_SCREEN_TOP,
                LOCATOR_SCREEN_WIDTH,
                LOCATOR_SCREEN_HEIGHT
            );
        }
    }
}

void advManager::UpdateHeroLocators(b32 drawWindow, b32 updateScreen) {
    i32 locatorSlot;
    double scrollStep;

    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }

    for (locatorSlot = 0; locatorSlot < LOCATOR_VISIBLE_COUNT; ++locatorSlot) {
        UpdateHeroLocator(locatorSlot, false, false);
    }

    if (gpCurPlayer->m_heroCount < LOCATOR_PAGE_THRESHOLD) {
        m_heroScrollKnob->m_y = LOCATOR_SCROLL_NO_PAGES_Y;
    } else {
        scrollStep = ADVMGR_LOCATOR_HERO_SCROLL_SPAN_DOUBLE

                     / (gpCurPlayer->m_heroCount - LOCATOR_PAGE_DENOMINATOR_OFFSET);
        m_heroScrollKnob->m_y = static_cast<i16>(
            gpCurPlayer->m_heroLocatorPage * scrollStep + ADVMGR_LOCATOR_SCROLL_BASE_Y_DOUBLE
        );
    }
    if (drawWindow) {
        m_adventureWindow->DrawWindow(updateScreen);
    }
}

void advManager::UpdateTownLocators(b32 drawWindow, b32 updateScreen) {
    i32 i;
    i32 whichTown;
    tag_message message;
    double step;

    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }

    message.type = MESSAGE_WIDGET;
    for (i = 0; i < LOCATOR_VISIBLE_COUNT; ++i) {
        whichTown = gpCurPlayer->m_townIds[gpCurPlayer->m_townLocatorPage + i];
        message.payload.widget.command = WIDGET_COMMAND_SET_FILL_COLOR;
        message.payload.widget.id = i + LOCATOR_TOWN_BORDER_BASE;
        message.payload.widget.data.value =
            (gpCurPlayer->m_currentTown != TOWN_ID_NONE
             && whichTown == gpCurPlayer->m_currentTown && !gbAllBlack)
                ? LOCATOR_SELECTED_COLOR
                : LOCATOR_NORMAL_COLOR;
        m_adventureWindow->BroadcastMessage(message);

        message.payload.widget.id = i + LOCATOR_TOWN_IMAGE_BASE;
        if (whichTown == TOWN_ID_NONE || gbAllBlack) {
            message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
            message.payload.widget.data.value =
                i + LOCATOR_TOWN_EMPTY_FRAME_BASE;
            m_adventureWindow->BroadcastMessage(message);
            message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED);
            m_adventureWindow->BroadcastMessage(message);
            message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_DRAW);
            message.payload.widget.id = i + LOCATOR_TOWN_FLAG_BASE;
            m_adventureWindow->BroadcastMessage(message);
        } else {
            message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED);
            m_adventureWindow->BroadcastMessage(message);
            message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
            message.payload.widget.data.value =
                H2EnumIndex(gpGame->GetTown(whichTown)->m_type) + LOCATOR_TOWN_TYPE_FRAME_BASE;
            if (!(H2EnumIndex((gpGame->GetTown(whichTown)->m_buildings) & (H2EnumIndex(TOWN_BUILDING_CASTLE))))) {
                message.payload.widget.data.value += LOCATOR_TOWN_VILLAGE_FRAME_OFFSET;
            }
            m_adventureWindow->BroadcastMessage(message);

            if (H2BitTest(gpGame->m_townBuiltToday, whichTown)) {
                message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
            } else {
                message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
            }
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_DRAW);
            message.payload.widget.id = i + LOCATOR_TOWN_FLAG_BASE;
            m_adventureWindow->BroadcastMessage(message);
        }
    }

    if (gpCurPlayer->m_townCount < LOCATOR_PAGE_THRESHOLD) {
        m_townScrollKnob->m_y = LOCATOR_SCROLL_NO_PAGES_Y;
    } else {
        step = ADVMGR_LOCATOR_TOWN_SCROLL_SPAN_DOUBLE

                     / (gpCurPlayer->m_townCount - LOCATOR_PAGE_DENOMINATOR_OFFSET);
        m_townScrollKnob->m_y = static_cast<i16>(
            gpCurPlayer->m_townLocatorPage * step + ADVMGR_LOCATOR_SCROLL_BASE_Y_DOUBLE
        );
    }
    if (drawWindow) {
        m_adventureWindow->DrawWindow(updateScreen);
    }
}

void advManager::UpdBottomView(b32 forceUpdate, b32 drawWindow, b32 updateScreen) {
    b32 updated;

    updated = false;
    gbForceUpdate = forceUpdate;
    if (giBottomViewOverride == BOTTOM_VIEW_OVERRIDE_DISABLED) {
        return;
    }

    if (giBottomViewOverride > BOTTOM_VIEW_NONE) {
        if (KBTickCount() > giBottomViewOverrideEndTime) {
            giBottomViewOverride = BOTTOM_VIEW_NONE;
        } else {
            switch (giBottomViewOverride) {
                case BOTTOM_VIEW_NEW_TURN:
                    updated = UpdBottomViewNewTurn();
                    break;
                case BOTTOM_VIEW_KINGDOM:
                    updated = UpdBottomViewKingdom();
                    break;
                case BOTTOM_VIEW_RESOURCE:
                    updated = UpdBottomViewResMsg();
                    break;
            }
            goto update_bottom_view;
        }
    }

    if (!gbThisNetHumanPlayer[giCurPlayer] || gbAllBlack
        || gpCurPlayer->m_color != gpGame->m_players[giCurPlayer].m_color) {
        updated = UpdBottomViewEnemyTurn();
    } else if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        updated = UpdBottomViewKingdom();
    } else {
        updated = UpdBottomViewHero();
    }

update_bottom_view:
    if (updated && drawWindow) {
        m_adventureWindow->DrawWindow(
            WINDOW_DRAW_BUFFER_ONLY,
            BOTTOM_VIEW_DRAW_FIRST_WIDGET,
            BOTTOM_VIEW_DRAW_LAST_WIDGET
        );
        if (updateScreen) {
            gpWindowManager->UpdateScreenRegion(
                BOTTOM_VIEW_PANEL_X,
                BOTTOM_VIEW_PANEL_Y,
                BOTTOM_VIEW_PANEL_WIDTH,
                BOTTOM_VIEW_PANEL_HEIGHT
            );
        }
    }
    forceUpdate = gbForceUpdate;
}

void advManager::ClearBottomView(void) {
    i32 widgetIndex;

    if (iCurBottomView == BOTTOM_VIEW_NONE) {
        return;
    }

    for (widgetIndex = 0; widgetIndex < ADVMGR_BOTTOM_VIEW_WIDGET_COUNT; ++widgetIndex) {
        if (m_bottomViewIconWidgets[widgetIndex] != NULL) {
            m_adventureWindow->RemoveWidget(m_bottomViewIconWidgets[widgetIndex]);
            delete m_bottomViewIconWidgets[widgetIndex];
        }
        if (m_bottomViewTextWidgets[widgetIndex] != NULL) {
            m_adventureWindow->RemoveWidget(m_bottomViewTextWidgets[widgetIndex]);
            delete m_bottomViewTextWidgets[widgetIndex];
        }
        m_bottomViewIconWidgets[widgetIndex] = NULL;
        m_bottomViewTextWidgets[widgetIndex] = NULL;
    }
    iCurBottomViewEnemy = BOTTOM_VIEW_NO_ENEMY;
    iCurBottomView = BOTTOM_VIEW_NONE;
    iLastAnimFrame = BOTTOM_VIEW_NO_ANIMATION;
}

b32 advManager::UpdBottomViewEnemyTurn(void) {
    b32 updated;
    tag_message message;

    updated = false;
    message.type = MESSAGE_WIDGET;
    if (iCurBottomView != BOTTOM_VIEW_ENEMY_TURN) {
        updated = true;
        gbForceUpdate = true;
        ClearBottomView();
        iCurBottomView = BOTTOM_VIEW_ENEMY_TURN;

        m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] = new iconWidget(
            BOTTOM_VIEW_PANEL_X,
            BOTTOM_VIEW_PANEL_Y,
            BOTTOM_VIEW_PANEL_WIDTH,
            BOTTOM_VIEW_PANEL_HEIGHT,
            "stonback.icn",
            0,
            ICON_DRAW_NORMAL,
            BOTTOM_VIEW_BACKGROUND_ID,
            WIDGET_KIND_ICON_DIRECT,
            1
        );
        if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND], ENEMY_TURN_BACKGROUND_Z);

        m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] = new iconWidget(
            ENEMY_TURN_HOURGLASS_X,
            ENEMY_TURN_HOURGLASS_Y,
            ENEMY_TURN_HOURGLASS_WIDTH,
            ENEMY_TURN_HOURGLASS_HEIGHT,
            "hourglas.icn",
            0,
            ICON_DRAW_NORMAL,
            BOTTOM_VIEW_FOREGROUND_ID,
            WIDGET_KIND_ICON_DIRECT,
            1
        );
        if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND], ENEMY_TURN_HOURGLASS_Z);
    }

    if (gbForceUpdate || KBTickCount() - iLastSandAnimTime > ENEMY_TURN_ANIMATION_DELAY) {
        iLastSandAnimTime = KBTickCount();
        iLastAnimFrame = m_animationTick;
        if (KBTickCount() - iLastNewSandAnimTime > ENEMY_TURN_ANIMATION_DELAY) {
            iLastNewSandAnimTime = KBTickCount();
            ++iSandAnim;
            if (iSandAnim >= ENEMY_TURN_SAND_FRAME_LIMIT) {
                iSandAnim = ENEMY_TURN_SAND_RESTART_FRAME;
            }
            updated = true;

            if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_SAND_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] != NULL) {
                message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
                message.payload.widget.id = ENEMY_TURN_SAND_ID;
                message.payload.widget.data.value = iSandAnim + ENEMY_TURN_SAND_FRAME_OFFSET;
                m_adventureWindow->BroadcastMessage(message);
            } else {
                m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_SAND_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] = new iconWidget(
                    ENEMY_TURN_ANIMATION_X,
                    ENEMY_TURN_ANIMATION_Y,
                    ENEMY_TURN_ANIMATION_WIDTH,
                    ENEMY_TURN_ANIMATION_HEIGHT,
                    "hourglas.icn",
                    iSandAnim + ENEMY_TURN_SAND_FRAME_OFFSET,
                    ICON_DRAW_NORMAL,
                    ENEMY_TURN_SAND_ID,
                    WIDGET_KIND_ICON_DIRECT,
                    1
                );
                if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_SAND_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] == NULL) {
                    MemError();
                }
                m_adventureWindow->AddWidget(
                    m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_SAND_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST],
                    ENEMY_TURN_SAND_Z
                );
            }
        }
    }

    if (gbForceUpdate || iCurBottomViewEnemy != giCurPlayer) {
        updated = true;
        iCurBottomViewEnemy = giCurPlayer;
        if (iCurBottomViewEnemy != giCurPlayer) {
            iCurHourGlassPhase = 0;
        }
        if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_CREST_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] != NULL) {
            message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
            message.payload.widget.id = ENEMY_TURN_CREST_ID;
            message.payload.widget.data.value =
                gpGame->m_players[H2EnumIndex(static_cast<char>(giCurPlayer))].m_color;
            m_adventureWindow->BroadcastMessage(message);
        } else {
            m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_CREST_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] = new iconWidget(
                ENEMY_TURN_CREST_X,
                ENEMY_TURN_ANIMATION_Y,
                ENEMY_TURN_ANIMATION_WIDTH,
                ENEMY_TURN_ANIMATION_HEIGHT,
                "brcrest.icn",
                gpGame->GetPlayerColor(static_cast<char>(giCurPlayer)),
                ICON_DRAW_NORMAL,
                ENEMY_TURN_CREST_ID,
                WIDGET_KIND_ICON_DIRECT,
                1
            );
            if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_CREST_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] == NULL) {
                MemError();
            }
            m_adventureWindow->AddWidget(
                m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_CREST_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST],
                ENEMY_TURN_CREST_Z
            );
        }
    }

    if (gbForceUpdate || iCurHourGlassPhase < iLastHourGlassPhase || iLastHourGlassPhase < 0
        || (iCurHourGlassPhase > iLastHourGlassPhase
            && KBTickCount() - giLastHourGlassUpdateTime >= ENEMY_TURN_PHASE_DELAY)) {
        updated = true;
        iLastHourGlassPhase = iCurHourGlassPhase;
        giLastHourGlassUpdateTime = KBTickCount();
        if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_PHASE_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] != NULL) {
            message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
            message.payload.widget.id = ENEMY_TURN_PHASE_ID;
            message.payload.widget.data.value = iCurHourGlassPhase + ENEMY_TURN_PHASE_FRAME_OFFSET;
            m_adventureWindow->BroadcastMessage(message);
        } else {
            m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_PHASE_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] = new iconWidget(
                ENEMY_TURN_ANIMATION_X,
                ENEMY_TURN_ANIMATION_Y,
                ENEMY_TURN_ANIMATION_WIDTH,
                ENEMY_TURN_ANIMATION_HEIGHT,
                "hourglas.icn",
                iCurHourGlassPhase + ENEMY_TURN_PHASE_FRAME_OFFSET,
                ICON_DRAW_NORMAL,
                ENEMY_TURN_PHASE_ID,
                WIDGET_KIND_ICON_DIRECT,
                1
            );
            if (m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_PHASE_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST] == NULL) {
                MemError();
            }
            m_adventureWindow->AddWidget(
                m_bottomViewIconWidgets[H2EnumIndex(ENEMY_TURN_PHASE_SLOT) + ADVMGR_BOTTOM_VIEW_ICON_FIRST],
                ENEMY_TURN_PHASE_Z
            );
        }
    }
    return updated;
}

b32 advManager::UpdBottomViewNewTurn(void) {

    i32 frameIndex;
    i32 month [[maybe_unused]];
    char* week;
    char* day;

    frameIndex = 0;
    if (!gbForceUpdate && iCurBottomView == BOTTOM_VIEW_NEW_TURN) {
        return false;
    }

    ClearBottomView();
    iCurBottomView = BOTTOM_VIEW_NEW_TURN;
    if (gpGame->m_day == NEW_TURN_FIRST_DAY
        && (gpGame->m_month != NEW_TURN_FIRST_DAY || gpGame->m_week != NEW_TURN_FIRST_DAY
            || gpGame->m_day != NEW_TURN_FIRST_DAY)) {
        frameIndex = gpGame->m_week;
    }

    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] = new iconWidget(
        BOTTOM_VIEW_PANEL_X,
        BOTTOM_VIEW_PANEL_Y,
        BOTTOM_VIEW_BACKGROUND_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "stonback.icn",
        0,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_BACKGROUND_ID,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND], -1);

    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] = new iconWidget(
        BOTTOM_VIEW_PANEL_X,
        BOTTOM_VIEW_PANEL_Y,
        BOTTOM_VIEW_PANEL_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "sunmoon.icn",
        frameIndex,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_FOREGROUND_ID,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND], -1);

    week = static_cast<char*>(H2_ALLOC(BOTTOM_VIEW_TEXT_BUFFER_SIZE));
    sprintf(
        week,
        "%s: %d  %s: %d",
        localization::Tr("calendar.month.label"),
        gpGame->m_month,
        localization::Tr("calendar.week.label"),
        gpGame->m_week
    );
    m_bottomViewTextWidgets[0] = new textWidget(
        NEW_TURN_DATE_TEXT_X,
        NEW_TURN_WEEK_TEXT_Y,
        NEW_TURN_DATE_TEXT_WIDTH,
        NEW_TURN_WEEK_TEXT_HEIGHT,
        week,
        "smalfont.fnt",
        FONT_DRAW_DEFAULT,
        BOTTOM_VIEW_TEXT_ID,
        WIDGET_KIND_TEXT,
        FONT_ALIGN_CENTER
    );
    if (m_bottomViewTextWidgets[0] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewTextWidgets[0], -1);

    day = static_cast<char*>(H2_ALLOC(BOTTOM_VIEW_TEXT_BUFFER_SIZE));
    sprintf(
        day,
        "%s: %d",
        localization::Tr("calendar.day.label"),
        gpGame->m_day
    );
    m_bottomViewTextWidgets[0] = new textWidget(
        NEW_TURN_DATE_TEXT_X,
        NEW_TURN_DAY_TEXT_Y,
        NEW_TURN_DATE_TEXT_WIDTH,
        NEW_TURN_DAY_TEXT_HEIGHT,
        day,
        "bigfont.fnt",
        FONT_DRAW_DEFAULT,
        BOTTOM_VIEW_TEXT_ID,
        WIDGET_KIND_TEXT,
        FONT_ALIGN_CENTER
    );
    if (m_bottomViewTextWidgets[0] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewTextWidgets[0], -1);
    return true;
}

b32 advManager::UpdBottomViewResMsg(void) {

    i32 iconWidth;
    i32 iconHeight;
    i32 textY;
    i32 lineCount;
    char* messageText;
    char* countString;

    if (!gbForceUpdate && iCurBottomView == BOTTOM_VIEW_RESOURCE) {
        return false;
    }

    ClearBottomView();
    iCurBottomView = BOTTOM_VIEW_RESOURCE;
    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] = new iconWidget(
        BOTTOM_VIEW_PANEL_X,
        BOTTOM_VIEW_PANEL_Y,
        BOTTOM_VIEW_BACKGROUND_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "stonback.icn",
        0,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_BACKGROUND_ID,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND], -1);

    textY = 0;
    if (giBottomViewResource < RES_VALID_BEGIN) {
        textY = RESOURCE_VIEW_MULTILINE_HEIGHT;
        lineCount = smallFont->LineLength(gcBottomViewText, BOTTOM_VIEW_PANEL_WIDTH);
        textY -= lineCount * RESOURCE_VIEW_LINE_HEIGHT;
    }
    messageText = static_cast<char*>(H2_ALLOC(strlen(gcBottomViewText) + 1));
    sprintf(messageText, gcBottomViewText);
    m_bottomViewTextWidgets[0] = new textWidget(
        BOTTOM_VIEW_PANEL_X,
        textY + RESOURCE_VIEW_TEXT_BASE_Y,
        BOTTOM_VIEW_PANEL_WIDTH,
        RESOURCE_VIEW_TEXT_HEIGHT,
        messageText,
        "smalfont.fnt",
        FONT_DRAW_DEFAULT,
        BOTTOM_VIEW_TEXT_ID,
        WIDGET_KIND_TEXT,
        FONT_ALIGN_CENTER
    );
    if (m_bottomViewTextWidgets[0] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewTextWidgets[0], -1);

    if (giBottomViewResource >= RES_VALID_BEGIN) {
        if (giBottomViewResource == RES_GOLD) {
            iconWidth = RESOURCE_VIEW_GOLD_WIDTH;
            iconHeight = RESOURCE_VIEW_GOLD_HEIGHT;
        } else {
            iconWidth = RESOURCE_VIEW_ICON_WIDTH;
            iconHeight = RESOURCE_VIEW_ICON_HEIGHT;
        }
        m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] = new iconWidget(
            (BOTTOM_VIEW_PANEL_WIDTH - iconWidth) / BOTTOM_VIEW_CENTER_DIVISOR
                + BOTTOM_VIEW_PANEL_X,
            RESOURCE_VIEW_ICON_BOTTOM - iconHeight - RESOURCE_VIEW_ICON_BOTTOM_PADDING,
            iconWidth,
            iconHeight,
            "resource.icn",
            H2EnumIndex(giBottomViewResource),
            ICON_DRAW_NORMAL,
            BOTTOM_VIEW_FOREGROUND_ID,
            WIDGET_KIND_ICON_DIRECT,
            1
        );
        if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND], -1);

        countString = static_cast<char*>(H2_ALLOC(BOTTOM_VIEW_COUNT_BUFFER_SIZE));
        sprintf(
            countString,
            "%d",
            giBottomViewResourceQty
        );
        m_bottomViewTextWidgets[1] = new textWidget(
            RESOURCE_VIEW_COUNT_X,
            RESOURCE_VIEW_COUNT_Y,
            RESOURCE_VIEW_COUNT_WIDTH,
            RESOURCE_VIEW_COUNT_HEIGHT,
            countString,
            "smalfont.fnt",
            FONT_DRAW_DEFAULT,
            BOTTOM_VIEW_TEXT_ID_2,
            WIDGET_KIND_TEXT,
            FONT_ALIGN_CENTER
        );
        if (m_bottomViewTextWidgets[1] == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_bottomViewTextWidgets[1], -1);
    }
    return true;
}

b32 advManager::UpdBottomViewKingdom(void) {

    i32 numVillage;
    i32 i;
    i32 nCastles;
    i8 rowY[KINGDOM_VIEW_ENTRY_COUNT];
    u8 textX[KINGDOM_VIEW_ENTRY_COUNT];
    char* countText[KINGDOM_VIEW_ENTRY_COUNT];

    if (!gbForceUpdate && iCurBottomView == BOTTOM_VIEW_KINGDOM) {
        return false;
    }

    ClearBottomView();
    iCurBottomView = BOTTOM_VIEW_KINGDOM;
    rowY[H2EnumIndex(RES_WOOD)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_MERCURY)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_ORE)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_SULFUR)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_CRYSTAL)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_GEMS)] = KINGDOM_VIEW_RESOURCE_TEXT_Y;
    rowY[H2EnumIndex(RES_GOLD)] = KINGDOM_VIEW_TOP_ROW_Y;
    rowY[KINGDOM_VIEW_CASTLE_ENTRY] = KINGDOM_VIEW_TOP_ROW_Y;
    rowY[KINGDOM_VIEW_VILLAGE_ENTRY] = KINGDOM_VIEW_TOP_ROW_Y;
    textX[H2EnumIndex(RES_WOOD)] = KINGDOM_VIEW_WOOD_TEXT_X;
    textX[H2EnumIndex(RES_MERCURY)] = KINGDOM_VIEW_MERCURY_TEXT_X;
    textX[H2EnumIndex(RES_ORE)] = KINGDOM_VIEW_ORE_TEXT_X;
    textX[H2EnumIndex(RES_SULFUR)] = KINGDOM_VIEW_SULFUR_TEXT_X;
    textX[H2EnumIndex(RES_CRYSTAL)] = KINGDOM_VIEW_CRYSTAL_TEXT_X;
    textX[H2EnumIndex(RES_GEMS)] = KINGDOM_VIEW_GEMS_TEXT_X;
    textX[H2EnumIndex(RES_GOLD)] = KINGDOM_VIEW_GOLD_TEXT_X;
    textX[KINGDOM_VIEW_CASTLE_ENTRY] = KINGDOM_VIEW_CASTLE_TEXT_X;
    textX[KINGDOM_VIEW_VILLAGE_ENTRY] = KINGDOM_VIEW_VILLAGE_TEXT_X;
    numVillage = 0;
    nCastles = 0;

    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] = new iconWidget(
        BOTTOM_VIEW_PANEL_X,
        BOTTOM_VIEW_PANEL_Y,
        BOTTOM_VIEW_BACKGROUND_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "stonback.icn",
        0,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_BACKGROUND_ID,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND], -1);

    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] = new iconWidget(
        KINGDOM_VIEW_ICON_X,
        KINGDOM_VIEW_ICON_Y,
        BOTTOM_VIEW_PANEL_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "ressmall.icn",
        0,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_FOREGROUND_ID,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_FOREGROUND], -1);

    for (i = 0; i < gpCurPlayer->m_townCount; ++i) {
        if ((H2EnumIndex((gpGame->m_castleRecs[gpCurPlayer->m_townIds[i]].m_buildings) & (H2EnumIndex(TOWN_BUILDING_CASTLE))))) {
            ++nCastles;
        } else {
            ++numVillage;
        }
    }

    for (i = 0; i < KINGDOM_VIEW_ENTRY_COUNT; ++i) {
        countText[i] = static_cast<char*>(H2_ALLOC(BOTTOM_VIEW_COUNT_BUFFER_SIZE));
        if (i < H2EnumIndex(RES_COUNT)) {
            sprintf(
                countText[i],
                "%d",
                gpCurPlayer->m_resources[i]
            );
        } else if (i == KINGDOM_VIEW_CASTLE_ENTRY) {
            sprintf(
                countText[i],
                "%d",
                nCastles
            );
        } else {
            sprintf(
                countText[i],
                "%d",
                numVillage
            );
        }

        m_bottomViewTextWidgets[i] = new textWidget(
            textX[i] + KINGDOM_VIEW_TEXT_X_BASE,
            rowY[i] + KINGDOM_VIEW_TEXT_Y_BASE,
            KINGDOM_VIEW_TEXT_WIDTH,
            KINGDOM_VIEW_TEXT_HEIGHT,
            countText[i],
            "smalfont.fnt",
            FONT_DRAW_DEFAULT,
            i + BOTTOM_VIEW_TEXT_ID,
            WIDGET_KIND_TEXT,
            FONT_ALIGN_CENTER
        );
        if (m_bottomViewTextWidgets[i] == NULL) {
            MemError();
        }
        m_adventureWindow->AddWidget(m_bottomViewTextWidgets[i], -1);
    }
    return true;
}

b32 advManager::UpdBottomViewHero(void) {

    i32 iconX;
    i32 usedCount;
    i32 labelDrawX;
    i32 iconY;
    i32 slotNumber;
    hero* targetHero;
    char* armyCountLabelsResult[ARMY_GROUP_SLOT_COUNT];
    i32 labelY;
    i32 leftEdge [[maybe_unused]];
    icon* creatureIcons;
    i32 layoutPosition;
    i32 countWidth;
    i32 blockWidth;
    i32 displayIndex;
    i32 creature;
    IconEntry* iconEntryValue;
    i32 rightEdge [[maybe_unused]];

    if (!gbForceUpdate && iCurBottomView == BOTTOM_VIEW_HERO) {
        return false;
    }

    ClearBottomView();
    iCurBottomView = BOTTOM_VIEW_HERO;
    targetHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    usedCount = 0;

    m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] = new iconWidget(
        BOTTOM_VIEW_PANEL_X,
        BOTTOM_VIEW_PANEL_Y,
        BOTTOM_VIEW_PANEL_WIDTH,
        BOTTOM_VIEW_PANEL_HEIGHT,
        "stonback.icn",
        0,
        ICON_DRAW_NORMAL,
        BOTTOM_VIEW_FIRST_MESSAGE,
        WIDGET_KIND_ICON_DIRECT,
        1
    );
    if (m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND] == NULL) {
        MemError();
    }
    m_adventureWindow->AddWidget(m_bottomViewIconWidgets[ADVMGR_BOTTOM_VIEW_BACKGROUND], -1);

    for (slotNumber = 0; slotNumber < ARMY_GROUP_SLOT_COUNT; ++slotNumber) {
        if (targetHero->m_army.m_creatureTypes[slotNumber] != CREATURE_NONE) {
            ++usedCount;
        }
    }

    if (usedCount != 0) {
        displayIndex = 0;
        creatureIcons = gpResourceManager->GetIcon("mons32.icn");
        for (slotNumber = 0; slotNumber < ARMY_GROUP_SLOT_COUNT; ++slotNumber) {
            creature = H2EnumIndex(targetHero->m_army.m_creatureTypes[slotNumber]);
            if (creature != BOTTOM_HERO_EMPTY_SLOT) {
                u8 iconPositions[BOTTOM_HERO_ICON_POSITION_BYTES] =
                    {50, 3, 96, 3, 50, 17, 73, 17, 96, 17, 27, 32, 73, 32, 119, 32};
                i8 slotLayouts[ARMY_GROUP_SLOT_COUNT][ARMY_GROUP_SLOT_COUNT] = {
                    {3, -1, -1, -1, -1},
                    {2, 4, -1, -1, -1},
                    {0, 1, 6, -1, -1},
                    {0, 1, 5, 6, -1},
                    {0, 1, 5, 6, 7}
                };

                armyCountLabelsResult[displayIndex] =
                    static_cast<char*>(H2_ALLOC(BOTTOM_HERO_LABEL_BYTES));
                if (targetHero->m_army.m_creatureCounts[slotNumber] > BOTTOM_HERO_MAX_FULL_COUNT) {
                    sprintf(
                        armyCountLabelsResult[displayIndex],
                        "%dk",
                        targetHero->m_army.m_creatureCounts[slotNumber] / BOTTOM_HERO_COUNT_DIVISOR
                    );
                } else {
                    sprintf(
                        armyCountLabelsResult[displayIndex],
                        "%d",
                        targetHero->m_army.m_creatureCounts[slotNumber]
                    );
                }

                layoutPosition = slotLayouts[usedCount - 1][displayIndex];
                iconX = iconPositions[layoutPosition * BOTTOM_HERO_POSITION_COMPONENT_COUNT];
                iconY = iconPositions[layoutPosition * BOTTOM_HERO_POSITION_COMPONENT_COUNT + 1];
                labelY = iconY + BOTTOM_HERO_LABEL_Y_OFFSET;
                iconEntryValue = reinterpret_cast<IconEntry*>(
                    creature * sizeof(IconEntry) + creatureIcons->m_data
                );
                if (layoutPosition == 0 || layoutPosition == 1) {
                    labelY -= BOTTOM_HERO_TOP_LABEL_SHIFT;
                    if (iconEntryValue->h < BOTTOM_HERO_TOP_MIN_HEIGHT) {
                        iconY += BOTTOM_HERO_TOP_MIN_HEIGHT - iconEntryValue->h;
                    }
                } else if (iconEntryValue->h < BOTTOM_HERO_LOWER_MIN_HEIGHT) {
                    iconY += BOTTOM_HERO_LOWER_MIN_HEIGHT - iconEntryValue->h;
                }

                countWidth = smallFont->LineWidth(armyCountLabelsResult[displayIndex]);
                blockWidth = iconEntryValue->w + countWidth;
                if (blockWidth > BOTTOM_HERO_GROUP_WIDTH) {
                    blockWidth = BOTTOM_HERO_GROUP_WIDTH;
                }
                iconX -= (blockWidth + 1) / BOTTOM_VIEW_CENTER_DIVISOR;
                labelDrawX = iconX + blockWidth - 1 - (countWidth - 1);

                m_bottomViewIconWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_ICON_FIRST] = new iconWidget(
                    iconX + BOTTOM_VIEW_PANEL_X,
                    iconY + BOTTOM_VIEW_PANEL_Y,
                    BOTTOM_HERO_ICON_WIDTH,
                    BOTTOM_HERO_ICON_HEIGHT,
                    "mons32.icn",
                    creature,
                    ICON_DRAW_NORMAL,
                    displayIndex + BOTTOM_HERO_FIRST_ICON_ID,
                    WIDGET_KIND_ICON_DIRECT,
                    1
                );
                if (m_bottomViewIconWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_ICON_FIRST] == NULL) {
                    MemError();
                }

                m_bottomViewTextWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_HERO_TEXT_FIRST] = new textWidget(
                    labelDrawX + BOTTOM_VIEW_PANEL_X,
                    labelY + BOTTOM_VIEW_PANEL_Y,
                    strlen(armyCountLabelsResult[displayIndex]) * BOTTOM_HERO_CHARACTER_WIDTH
                        + (targetHero->m_army.m_creatureCounts[slotNumber]
                                   > BOTTOM_HERO_MAX_FULL_COUNT
                               ? BOTTOM_HERO_ABBREVIATED_LABEL_PADDING
                               : 0),
                    BOTTOM_HERO_LABEL_HEIGHT,
                    armyCountLabelsResult[displayIndex],
                    "smalfont.fnt",
                    FONT_DRAW_DEFAULT,
                    displayIndex + BOTTOM_HERO_FIRST_TEXT_ID,
                    WIDGET_KIND_TEXT,
                    FONT_ALIGN_CENTER
                );
                if (m_bottomViewTextWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_HERO_TEXT_FIRST] == NULL) {
                    MemError();
                }

                m_adventureWindow->AddWidget(m_bottomViewIconWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_ICON_FIRST], -1);
                m_adventureWindow->AddWidget(m_bottomViewTextWidgets[displayIndex + ADVMGR_BOTTOM_VIEW_HERO_TEXT_FIRST], -1);
                ++displayIndex;
            }
        }
        gpResourceManager->Dispose(creatureIcons);
    }
    return true;
}

void advManager::HeroQuickView(i32 heroId, i32 locatorSlot, i32 windowX, i32 windowY) {

    i32 creatureCount;
    i16 armyWidth [[maybe_unused]] = HERO_QUICK_ARMY_AREA_WIDTH;
    i16 leftEdge [[maybe_unused]] = ARMY_QUICK_AREA_LEFT;
    i16 creatureY [[maybe_unused]] = HERO_QUICK_DETAILED_CREATURE_Y;
    i16 iconWidth [[maybe_unused]] = ARMY_QUICK_ICON_SIZE;
    i16 creatureIconHeight [[maybe_unused]] = ARMY_QUICK_ICON_SIZE;
    textWidget* sizeWidgets[ARMY_GROUP_SLOT_COUNT];
    i16 enableFlag [[maybe_unused]] = 1;
    i16 portId [[maybe_unused]] = HERO_QUICK_PORTRAIT_WIDGET;
    icon* iconRef;
    i16 statId [[maybe_unused]] = HERO_QUICK_PRIMARY_STAT_WIDGET;
    i16 playerColorWidget [[maybe_unused]] = HERO_QUICK_PLAYER_COLOR_WIDGET;
    heroWindow* window;
    hero* targetHero;
    char* labels[ARMY_GROUP_SLOT_COUNT];
    i32 index;
    i32 savedY;
    i32 oldX;
    iconWidget* stackIcons[ARMY_GROUP_SLOT_COUNT];
    tag_message message;

    message.type = MESSAGE_WIDGET;
    if (heroId == INVALID_HERO) {
        return;
    }

    iconRef = gpResourceManager->GetIcon("mons32.icn");
    targetHero = gpGame->GetHero(heroId);
    if (targetHero->m_owner == giCurPlayer || m_identifyHeroActive == true
        || IsCrystalBallInEffect(targetHero->m_x, targetHero->m_y, CRYSTAL_BALL_RADIUS)) {
        if (windowX == -1) {
            windowX = HERO_QUICK_DEFAULT_WINDOW_X;
            windowY = locatorSlot * HERO_QUICK_LOCATOR_ROW_HEIGHT + HERO_QUICK_LOCATOR_BASE_Y;
        }
        window = new heroWindow(
            windowX,
            windowY,
            "qhero0.bin"
        );
        if (window == NULL) {
            MemError();
        }
        SetWinText(window, HERO_QUICK_WINDOW_TEXT);
    } else {
        window = new heroWindow(
            windowX,
            windowY,
            "qhero1.bin"
        );
        if (window == NULL) {
            MemError();
        }
    }

    message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
    message.payload.widget.id = HERO_QUICK_PORTRAIT_WIDGET;
    message.payload.widget.data.value = H2EnumIndex(targetHero->m_portrait);
    window->BroadcastMessage(message);
    message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
    message.payload.widget.id = HERO_QUICK_PLAYER_COLOR_WIDGET;
    message.payload.widget.data.value =
        gpGame->m_players[H2EnumIndex(targetHero->m_owner)].m_color * HERO_QUICK_PLAYER_COLOR_STRIDE;
    window->BroadcastMessage(message);
    ++message.payload.widget.id;
    ++message.payload.widget.data.value;
    window->BroadcastMessage(message);
    sprintf(
        gText,
        "%s",
        targetHero->m_name
    );
    message.payload.widget.command = WIDGET_COMMAND_SET_TEXT;
    message.payload.widget.id = HERO_QUICK_NAME_WIDGET;
    message.payload.widget.data.text = gText;
    window->BroadcastMessage(message);

    creatureCount = 0;
    for (index = 0; index < ARMY_GROUP_SLOT_COUNT; ++index) {
        if (targetHero->m_army.m_creatureTypes[index] != CREATURE_NONE) {
            ++creatureCount;
        }
    }

    if (targetHero->m_owner == giCurPlayer || m_identifyHeroActive == true
        || IsCrystalBallInEffect(targetHero->m_x, targetHero->m_y, CRYSTAL_BALL_RADIUS)) {
        for (index = 0; index < HERO_PRIMARY_STAT_COUNT; ++index) {
            sprintf(
                gText,
                "%d",
                targetHero->Stats(HeroPrimaryStat(index))
            );
            message.payload.widget.id = index + HERO_QUICK_PRIMARY_STAT_WIDGET;
            message.payload.widget.data.text = gText;
            window->BroadcastMessage(message);
        }
        sprintf(gText, "%d/%d", targetHero->m_spellPoints, HERO_NORMAL_SPELL_POINTS(*targetHero));
        message.payload.widget.id = HERO_QUICK_MANA_WIDGET;
        message.payload.widget.data.text = gText;
        window->BroadcastMessage(message);

        if (creatureCount != 0) {
            i32 armyStart =
                (HERO_QUICK_ARMY_AREA_WIDTH - creatureCount * ARMY_QUICK_ICON_SIZE)
                    / ARMY_QUICK_CENTER_DIVISOR
                + ARMY_QUICK_AREA_LEFT;
            i32 currentIndex = 0;
            i32 monster;
            for (index = 0; index < creatureCount; ++index) {
                while (targetHero->m_army.m_creatureTypes[currentIndex]
                       == CREATURE_NONE) {
                    ++currentIndex;
                }
                monster = H2EnumIndex(targetHero->m_army.m_creatureTypes[currentIndex]);
                if (monster != ARMY_QUICK_EMPTY_SLOT) {
                    stackIcons[index] = new iconWidget(
                        static_cast<i16>(
                            armyStart + index * ARMY_QUICK_ICON_SIZE
                            - GetIconEntry(iconRef, monster)->x
                            + (ARMY_QUICK_ICON_SIZE - GetIconEntry(iconRef, monster)->w)
                                  / ARMY_QUICK_CENTER_DIVISOR
                            + 1
                        ),
                        static_cast<i16>(
                            HERO_QUICK_DETAILED_CREATURE_Y
                            - GetIconEntry(iconRef, monster)->y
                            + (ARMY_QUICK_ICON_BASELINE - GetIconEntry(iconRef, monster)->h)
                        ),
                        ARMY_QUICK_ICON_SIZE,
                        ARMY_QUICK_ICON_SIZE,
                        "mons32.icn",
                        static_cast<i16>(monster),
                        ICON_DRAW_NORMAL,
                        -1,
                        WIDGET_KIND_ICON_DIRECT,
                        1
                    );
                    if (stackIcons[index] == NULL) {
                        MemError();
                    }
                    labels[index] =
                        static_cast<char*>(H2_ALLOC(HERO_QUICK_ARMY_LABEL_CAPACITY));
                    sprintf(
                        labels[index],
                        "%d",
                        targetHero->m_army.m_creatureCounts[currentIndex]
                    );
                    sizeWidgets[index] = new textWidget(
                        static_cast<i16>(armyStart + index * ARMY_QUICK_ICON_SIZE),
                        static_cast<i16>(
                            HERO_QUICK_DETAILED_CREATURE_Y + H2EnumIndex(ARMY_QUICK_ICON_SIZE)
                        ),
                        ARMY_QUICK_ICON_SIZE,
                        ARMY_QUICK_LABEL_HEIGHT,
                        labels[index],
                        "smalfont.fnt",
                        FONT_DRAW_DEFAULT,
                        -1,
                        WIDGET_KIND_TEXT,
                        FONT_ALIGN_CENTER
                    );
                    if (sizeWidgets[index] == NULL) {
                        MemError();
                    }
                    window->AddWidget(stackIcons[index], -1);
                    window->AddWidget(sizeWidgets[index], -1);
                }
                ++currentIndex;
            }
        }
    } else if (creatureCount != 0) {
        i32 rowY = HERO_QUICK_VAGUE_FIRST_ROW_Y;
        i32 topRow;
        i32 rowCreatureCount;
        i32 monster;
        switch (creatureCount) {
            case 1:
            case ARMY_QUICK_FIRST_ROW_COUNT:
            case ARMY_QUICK_TOP_ROW_MAX:
                rowY += ARMY_QUICK_FIRST_ROW_SHIFT;
                topRow = creatureCount;
                rowCreatureCount = 0;
                break;
            case ARMY_QUICK_FOUR_STACK_COUNT:
                topRow = ARMY_QUICK_FIRST_ROW_COUNT;
                rowCreatureCount = ARMY_QUICK_FIRST_ROW_COUNT;
                break;
            default:
                topRow = ARMY_QUICK_FIRST_ROW_COUNT;
                rowCreatureCount = ARMY_QUICK_TOP_ROW_MAX;
                break;
        }

        i32 currentIndex = 0;
        i32 stride = HERO_QUICK_ARMY_AREA_WIDTH / topRow;
        i32 armyStart =
            (stride - ARMY_QUICK_ICON_SIZE) / ARMY_QUICK_CENTER_DIVISOR + ARMY_QUICK_AREA_LEFT;
        for (index = 0; index < topRow; ++index) {
            while (targetHero->m_army.m_creatureTypes[currentIndex] == CREATURE_NONE) {
                ++currentIndex;
            }
            monster = H2EnumIndex(targetHero->m_army.m_creatureTypes[currentIndex]);
            stackIcons[index] = new iconWidget(
                static_cast<i16>(
                    armyStart + stride * index
                    - GetIconEntry(iconRef, monster)->x
                    + (ARMY_QUICK_ICON_SIZE - GetIconEntry(iconRef, monster)->w)
                          / ARMY_QUICK_CENTER_DIVISOR
                    + 1
                ),
                static_cast<i16>(
                    rowY - GetIconEntry(iconRef, monster)->y
                    + (ARMY_QUICK_ICON_BASELINE - GetIconEntry(iconRef, monster)->h)
                ),
                ARMY_QUICK_ICON_SIZE,
                ARMY_QUICK_ICON_SIZE,
                "mons32.icn",
                static_cast<i16>(monster),
                ICON_DRAW_NORMAL,
                -1,
                WIDGET_KIND_ICON_DIRECT,
                1
            );
            if (stackIcons[index] == NULL) {
                MemError();
            }
            labels[index] = static_cast<char*>(H2_ALLOC(15));
            strcpy(
                labels[index],
                GetArmySizeName(
                    targetHero->m_army.m_creatureCounts[currentIndex],
                    ARMY_SIZE_NAME_TITLE
                )
            );
            sizeWidgets[index] = new textWidget(
                static_cast<i16>(stride * index + ARMY_QUICK_AREA_LEFT),
                static_cast<i16>(rowY + ARMY_QUICK_ICON_SIZE),
                stride,
                ARMY_QUICK_LABEL_HEIGHT,
                labels[index],
                "smalfont.fnt",
                FONT_DRAW_DEFAULT,
                -1,
                WIDGET_KIND_TEXT,
                FONT_ALIGN_CENTER
            );
            if (sizeWidgets[index] == NULL) {
                MemError();
            }
            window->AddWidget(stackIcons[index], -1);
            window->AddWidget(sizeWidgets[index], -1);
            ++currentIndex;
        }

        if (rowCreatureCount != 0) {
            stride = HERO_QUICK_ARMY_AREA_WIDTH / rowCreatureCount;
            armyStart = (stride - ARMY_QUICK_ICON_SIZE) / ARMY_QUICK_CENTER_DIVISOR
                                + ARMY_QUICK_AREA_LEFT;
            rowY += ARMY_QUICK_SECOND_ROW_SHIFT;
            for (index = topRow; index < topRow + rowCreatureCount;
                 ++index) {
                while (targetHero->m_army.m_creatureTypes[currentIndex] == CREATURE_NONE) {
                    ++currentIndex;
                }
                monster = H2EnumIndex(targetHero->m_army.m_creatureTypes[currentIndex]);
                stackIcons[index] = new iconWidget(
                    static_cast<i16>(
                        armyStart + stride * (index - HERO_QUICK_SECOND_ROW_FIRST_SLOT)
                        - GetIconEntry(iconRef, monster)->x
                        + (ARMY_QUICK_ICON_SIZE - GetIconEntry(iconRef, monster)->w)
                              / ARMY_QUICK_CENTER_DIVISOR
                        + 1
                    ),
                    static_cast<i16>(
                        rowY - GetIconEntry(iconRef, monster)->y
                        + (ARMY_QUICK_ICON_BASELINE - GetIconEntry(iconRef, monster)->h)
                        + ARMY_QUICK_SECOND_ROW_ICON_SHIFT
                    ),
                    ARMY_QUICK_ICON_SIZE,
                    ARMY_QUICK_ICON_SIZE,
                    "mons32.icn",
                    static_cast<i16>(monster),
                    ICON_DRAW_NORMAL,
                    -1,
                    WIDGET_KIND_ICON_DIRECT,
                    1
                );
                if (stackIcons[index] == NULL) {
                    MemError();
                }
                labels[index] = static_cast<char*>(H2_ALLOC(15));
                strcpy(
                    labels[index],
                    GetArmySizeName(
                        targetHero->m_army.m_creatureCounts[currentIndex],
                        ARMY_SIZE_NAME_TITLE
                    )
                );
                sizeWidgets[index] = new textWidget(
                    static_cast<i16>(
                        stride * (index - HERO_QUICK_SECOND_ROW_FIRST_SLOT)
                        + ARMY_QUICK_AREA_LEFT
                    ),
                    static_cast<i16>(rowY + HERO_QUICK_SECOND_ROW_TEXT_SHIFT),
                    stride,
                    ARMY_QUICK_LABEL_HEIGHT,
                    labels[index],
                    "smalfont.fnt",
                    FONT_DRAW_DEFAULT,
                    -1,
                    WIDGET_KIND_TEXT,
                    FONT_ALIGN_CENTER
                );
                if (sizeWidgets[index] == NULL) {
                    MemError();
                }
                window->AddWidget(stackIcons[index], -1);
                window->AddWidget(sizeWidgets[index], -1);
                ++currentIndex;
            }
        }
    }

    oldX = m_mapOriginX;
    savedY = m_mapOriginY;
    m_mapOriginX = targetHero->m_x - VIEW_CENTER_CELL;
    m_mapOriginY = targetHero->m_y - VIEW_CENTER_CELL;
    UpdateRadar(1, false);
    gpWindowManager->AddWindow(window, -1, 1);
    QuickViewWait();
    gpWindowManager->RemoveWindow(window);
    delete window;
    m_mapOriginX = oldX;
    m_mapOriginY = savedY;
    UpdateRadar(1, false);
    CompleteDraw(false);
    UpdateScreen(false, false);
    if (message.type == MESSAGE_LEFT_BUTTON_DOWN
        && targetHero->m_owner == giCurPlayer) {
        SetHeroContext(targetHero->m_id, false);
    }
    gpResourceManager->Dispose(iconRef);
}

const char* advManager::GetArmySizeName(
    i32 armySize, ArmySizeNameVariant grammar
) {
    if (giDebugLevel > 0) {
        sprintf(
            cArmySizeName,
            "%d",
            armySize
        );
        return cArmySizeName;
    }
    if (armySize < ARMY_FEW_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_FEW][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_SEVERAL_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_SEVERAL][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_PACK_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_PACK][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_LOTS_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_LOTS][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_HORDE_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_HORDE][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_THRONG_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_THRONG][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_SWARM_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_SWARM][H2EnumIndex(grammar)];
    }
    if (armySize < ARMY_ZOUNDS_LIMIT) {
        return gArmySizeNames[ARMY_SIZE_ZOUNDS][H2EnumIndex(grammar)];
    }
    return gArmySizeNames[ARMY_SIZE_LEGION][H2EnumIndex(grammar)];
}

void advManager::TownQuickView(
    i32 townId,
    i32 locatorSlot [[maybe_unused]],
    i32 windowX,
    i32 windowY
) {

    i32 creatureCount;
    i16 creatureIconHeight [[maybe_unused]];
    i16 unusedEnabled [[maybe_unused]];
    heroWindow* window;
    town* townPointer;
    i16 playerColorWidget [[maybe_unused]];
    i32 oldX;
    i32 informationLevel;
    i32 oldY;
    i32 armyIndex;
    i16 leftEdge [[maybe_unused]];
    i16 creatureIconWidth [[maybe_unused]];
    i16 faceWidget [[maybe_unused]];
    tag_message message;
    icon* creatureIcon;
    i16 armyAreaWidth [[maybe_unused]];
    widget* noArmyText;
    char* blankLabel;

    armyAreaWidth = TOWN_QUICK_ARMY_AREA_WIDTH;
    leftEdge = ARMY_QUICK_AREA_LEFT;
    creatureIconWidth = ARMY_QUICK_ICON_SIZE;
    creatureIconHeight = ARMY_QUICK_ICON_SIZE;
    unusedEnabled = 1;
    faceWidget = TOWN_QUICK_PORTRAIT_WIDGET;
    playerColorWidget = TOWN_QUICK_PLAYER_COLOR_WIDGET;

    if (townId == INVALID_HERO) {
        return;
    }

    creatureIcon = gpResourceManager->GetIcon("mons32.icn");
    townPointer = gpGame->GetTown(townId);
    if (windowX == -1) {
        windowX = TOWN_QUICK_DEFAULT_WINDOW_X;
        windowY = TOWN_QUICK_DEFAULT_WINDOW_Y;
    }
    window = new heroWindow(
        windowX,
        windowY,
        "qtown1.bin"
    );
    if (window == NULL) {
        MemError();
    }

    if (townPointer->m_owner == giCurPlayer || giDebugLevel >= TOWN_QUICK_DEBUG_INFORMATION) {
        informationLevel = TOWN_QUICK_INFORMATION_EXACT;
    } else {
        informationLevel = gpGame->GetNumThievesGuilds(giCurPlayer);
        if (informationLevel > TOWN_QUICK_INFORMATION_ESTIMATES) {
            informationLevel = TOWN_QUICK_INFORMATION_ESTIMATES;
        }
    }
    if (IsCrystalBallInEffect(townPointer->m_x, townPointer->m_y, CRYSTAL_BALL_RADIUS)) {
        informationLevel = TOWN_QUICK_INFORMATION_EXACT;
    }

    SetWinText(window, TOWN_QUICK_WINDOW_TEXT);
    creatureCount = 0;
    SET_WIDGET_MESSAGE(message, WIDGET_COMMAND_SET_FRAME, TOWN_QUICK_PORTRAIT_WIDGET);
    message.payload.widget.data.value =
        H2EnumIndex(townPointer->m_type) + TOWN_QUICK_TYPE_FRAME_BASE;
    if ((H2EnumIndex((gpGame->GetTown(townId)->m_buildings) & ((1 << H2EnumIndex(BUILDING_SLOT_CASTLE))))) == 0) {
        message.payload.widget.data.value += TOWN_QUICK_VILLAGE_FRAME_OFFSET;
    }
    window->BroadcastMessage(message);

    if (informationLevel != TOWN_QUICK_INFORMATION_EXACT
        || H2BitTest(gpGame->m_townBuiltToday, townPointer->m_id) == 0) {
        message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
        message.payload.widget.id = TOWN_QUICK_BUILT_TODAY_WIDGET;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_DRAW);
        window->BroadcastMessage(message);
    }

    if (townPointer->m_owner == -1) {
        message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
        message.payload.widget.id = TOWN_QUICK_PLAYER_COLOR_WIDGET;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_DRAW);
        window->BroadcastMessage(message);
        ++message.payload.widget.id;
        window->BroadcastMessage(message);
    } else {
        message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;
        message.payload.widget.id = TOWN_QUICK_PLAYER_COLOR_WIDGET;
        message.payload.widget.data.value =
            gpGame->m_players[H2EnumIndex(townPointer->m_owner)].m_color * HERO_QUICK_PLAYER_COLOR_STRIDE;
        window->BroadcastMessage(message);
        ++message.payload.widget.id;
        ++message.payload.widget.data.value;
        window->BroadcastMessage(message);
    }

    sprintf(gText, GetTownName(townPointer->m_id));
    message.payload.widget.command = WIDGET_COMMAND_SET_TEXT;
    message.payload.widget.id = TOWN_QUICK_NAME_WIDGET;
    message.payload.widget.data.text = gText;
    window->BroadcastMessage(message);

    creatureCount = 0;
    for (armyIndex = 0; armyIndex < ARMY_GROUP_SLOT_COUNT; ++armyIndex) {
        if (townPointer->m_army.m_creatureTypes[armyIndex] != CREATURE_NONE) {
            ++creatureCount;
        }
    }

    if (informationLevel == TOWN_QUICK_INFORMATION_UNKNOWN || creatureCount == 0) {
        blankLabel = static_cast<char*>(H2_ALLOC(TOWN_QUICK_EMPTY_LABEL_CAPACITY));
        if (informationLevel == TOWN_QUICK_INFORMATION_UNKNOWN) {
            sprintf(
                blankLabel,
                localization::Tr("adventure.quick.unknown")
            );
        } else {
            sprintf(
                blankLabel,
                localization::Tr("adventure.quick.none")
            );
        }
        noArmyText = new textWidget(
            TOWN_QUICK_EMPTY_LABEL_X,
            TOWN_QUICK_EMPTY_LABEL_Y,
            TOWN_QUICK_EMPTY_LABEL_WIDTH,
            ARMY_QUICK_LABEL_HEIGHT,
            blankLabel,
            "smalfont.fnt",
            FONT_DRAW_DEFAULT,
            -1,
            WIDGET_KIND_TEXT,
            FONT_ALIGN_CENTER
        );
        if (noArmyText == NULL) {
            MemError();
        }
        window->AddWidget(noArmyText, -1);
    } else {
        i32 wIndex;
        textWidget* sizeWidgets[ARMY_GROUP_SLOT_COUNT];
        i32 monster;
        iconWidget* stackIcons[ARMY_GROUP_SLOT_COUNT];
        i32 rowCreatureCount;
        i32 stride;
        i32 armySlot [[maybe_unused]];
        char* troopNames[ARMY_GROUP_SLOT_COUNT];
        i32 fiveShift;
        i32 basePosition;
        i32 curY;
        i32 creatureSlot;
        i32 topRow;

        curY = TOWN_QUICK_FIRST_ROW_Y;
        switch (creatureCount) {
            case 1:
            case ARMY_QUICK_FIRST_ROW_COUNT:
            case ARMY_QUICK_TOP_ROW_MAX:
                curY += ARMY_QUICK_FIRST_ROW_SHIFT;
                topRow = creatureCount;
                rowCreatureCount = 0;
                break;
            case ARMY_QUICK_FOUR_STACK_COUNT:
                topRow = ARMY_QUICK_FIRST_ROW_COUNT;
                rowCreatureCount = ARMY_QUICK_FIRST_ROW_COUNT;
                break;
            default:
                topRow = ARMY_QUICK_FIRST_ROW_COUNT;
                rowCreatureCount = ARMY_QUICK_TOP_ROW_MAX;
                break;
        }

        armySlot = 0;
        wIndex = 0;
        creatureSlot = 0;
        stride = TOWN_QUICK_ARMY_AREA_WIDTH / topRow;
        basePosition = (stride - ARMY_QUICK_ICON_SIZE) / ARMY_QUICK_CENTER_DIVISOR
                         + ARMY_QUICK_AREA_LEFT;
        fiveShift = 0;
        for (armyIndex = 0; armyIndex < topRow; ++armyIndex) {
            if (creatureCount == ARMY_GROUP_SLOT_COUNT) {
                fiveShift =
                    armyIndex == 0 ? ARMY_QUICK_FIVE_STACK_X_SHIFT : -ARMY_QUICK_FIVE_STACK_X_SHIFT;
            }
            while (townPointer->m_army.m_creatureTypes[creatureSlot] == CREATURE_NONE) {
                ++creatureSlot;
            }
            monster = H2EnumIndex(townPointer->m_army.m_creatureTypes[creatureSlot]);
            stackIcons[wIndex] = new iconWidget(
                static_cast<i16>(
                    basePosition + stride * wIndex + fiveShift
                    - GetIconEntry(creatureIcon, monster)->x
                    + (ARMY_QUICK_ICON_SIZE - GetIconEntry(creatureIcon, monster)->w)
                          / ARMY_QUICK_CENTER_DIVISOR
                    + 1
                ),
                static_cast<i16>(
                    curY - GetIconEntry(creatureIcon, monster)->y
                    + (ARMY_QUICK_ICON_BASELINE - GetIconEntry(creatureIcon, monster)->h)
                ),
                ARMY_QUICK_ICON_SIZE,
                ARMY_QUICK_ICON_SIZE,
                "mons32.icn",
                static_cast<i16>(monster),
                ICON_DRAW_NORMAL,
                -1,
                WIDGET_KIND_ICON_DIRECT,
                1
            );
            if (stackIcons[wIndex] == NULL) {
                MemError();
            }
            troopNames[wIndex] =
                static_cast<char*>(H2_ALLOC(TOWN_QUICK_ARMY_LABEL_CAPACITY));
            if (informationLevel == TOWN_QUICK_INFORMATION_EXACT) {
                sprintf(
                    troopNames[wIndex],
                    "%d",
                    townPointer->m_army.m_creatureCounts[creatureSlot]
                );
            } else if (informationLevel == TOWN_QUICK_INFORMATION_ESTIMATES) {
                strcpy(
                    troopNames[wIndex],
                    GetArmySizeName(
                        townPointer->m_army.m_creatureCounts[creatureSlot],
                        ARMY_SIZE_NAME_TITLE
                    )
                );
            } else {
                strcpy(
                    troopNames[wIndex],
                    "???"
                );
            }
            sizeWidgets[wIndex] = new textWidget(
                static_cast<i16>(
                    basePosition + stride * wIndex + fiveShift
                    - ARMY_QUICK_TEXT_X_ADJUSTMENT
                ),
                static_cast<i16>(curY + ARMY_QUICK_ICON_SIZE),
                ARMY_QUICK_TEXT_WIDTH,
                ARMY_QUICK_LABEL_HEIGHT,
                troopNames[wIndex],
                "smalfont.fnt",
                FONT_DRAW_DEFAULT,
                -1,
                WIDGET_KIND_TEXT,
                FONT_ALIGN_CENTER
            );
            if (sizeWidgets[wIndex] == NULL) {
                MemError();
            }
            window->AddWidget(stackIcons[wIndex], -1);
            window->AddWidget(sizeWidgets[wIndex], -1);
            ++wIndex;
            ++creatureSlot;
        }

        if (rowCreatureCount != 0) {
            stride = TOWN_QUICK_ARMY_AREA_WIDTH / rowCreatureCount;
            basePosition = (stride - ARMY_QUICK_ICON_SIZE) / ARMY_QUICK_CENTER_DIVISOR
                             + ARMY_QUICK_AREA_LEFT;
            curY += ARMY_QUICK_SECOND_ROW_SHIFT;
            for (armyIndex = topRow;
                 armyIndex < topRow + rowCreatureCount;
                 ++armyIndex) {
                while (townPointer->m_army.m_creatureTypes[creatureSlot] == CREATURE_NONE) {
                    ++creatureSlot;
                }
                monster = H2EnumIndex(townPointer->m_army.m_creatureTypes[creatureSlot]);
                stackIcons[wIndex] = new iconWidget(
                    static_cast<i16>(
                        basePosition + stride * (wIndex - topRow)
                        - GetIconEntry(creatureIcon, monster)->x
                        + (ARMY_QUICK_ICON_SIZE - GetIconEntry(creatureIcon, monster)->w)
                              / ARMY_QUICK_CENTER_DIVISOR
                        + 1
                    ),
                    static_cast<i16>(
                        curY - GetIconEntry(creatureIcon, monster)->y
                        + (ARMY_QUICK_ICON_BASELINE - GetIconEntry(creatureIcon, monster)->h)
                    ),
                    ARMY_QUICK_ICON_SIZE,
                    ARMY_QUICK_ICON_SIZE,
                    "mons32.icn",
                    static_cast<i16>(monster),
                    ICON_DRAW_NORMAL,
                    -1,
                    WIDGET_KIND_ICON_DIRECT,
                    1
                );
                if (stackIcons[wIndex] == NULL) {
                    MemError();
                }
                troopNames[wIndex] =
                    static_cast<char*>(H2_ALLOC(TOWN_QUICK_ARMY_LABEL_CAPACITY));
                if (informationLevel == TOWN_QUICK_INFORMATION_EXACT) {
                    sprintf(
                        troopNames[wIndex],
                        "%d",
                        townPointer->m_army.m_creatureCounts[creatureSlot]
                    );
                } else if (informationLevel == TOWN_QUICK_INFORMATION_ESTIMATES) {
                    strcpy(
                        troopNames[wIndex],
                        GetArmySizeName(
                            townPointer->m_army.m_creatureCounts[creatureSlot],
                            ARMY_SIZE_NAME_TITLE
                        )
                    );
                } else {
                    strcpy(
                        troopNames[wIndex],
                        "???"
                    );
                }
                sizeWidgets[wIndex] = new textWidget(
                    static_cast<i16>(
                        basePosition + stride * (wIndex - topRow)
                        - ARMY_QUICK_TEXT_X_ADJUSTMENT
                    ),
                    static_cast<i16>(curY + ARMY_QUICK_ICON_SIZE),
                    ARMY_QUICK_TEXT_WIDTH,
                    ARMY_QUICK_LABEL_HEIGHT,
                    troopNames[wIndex],
                    "smalfont.fnt",
                    FONT_DRAW_DEFAULT,
                    -1,
                    WIDGET_KIND_TEXT,
                    FONT_ALIGN_CENTER
                );
                if (sizeWidgets[wIndex] == NULL) {
                    MemError();
                }
                window->AddWidget(stackIcons[wIndex], -1);
                window->AddWidget(sizeWidgets[wIndex], -1);
                ++wIndex;
                ++creatureSlot;
            }
        }
    }

    gpWindowManager->AddWindow(window, -1, 1);
    oldX = m_mapOriginX;
    oldY = m_mapOriginY;
    m_mapOriginX = townPointer->m_x - VIEW_CENTER_CELL;
    m_mapOriginY = townPointer->m_y - VIEW_CENTER_CELL;
    UpdateRadar(1, false);
    QuickViewWait();
    gpWindowManager->RemoveWindow(window);
    delete window;
    m_mapOriginX = oldX;
    m_mapOriginY = oldY;
    UpdateRadar(1, false);
    CompleteDraw(false);
    UpdateScreen(false, false);
    if (message.type == MESSAGE_LEFT_BUTTON_DOWN && townPointer->m_owner == giCurPlayer) {
        SetTownContext(townPointer->m_id);
    }
    gpResourceManager->Dispose(creatureIcon);
}

void advManager::RedrawAdvScreen(i32 update, b32 freeBorder) {

    if (!bShowIt) {
        return;
    }
    gpResourceManager->GetBackdrop(
        "advbord.icn",
        gpWindowManager->m_screen,
        1
    );
    if (freeBorder) {
        H2_FREE(m_adventureBorder);
        m_adventureBorder = NULL;
    }
    SaveAdventureBorder();
    UpdateHeroLocators(false, false);
    UpdateTownLocators(false, false);
    UpdBottomView(true, false, false);
    m_adventureWindow->DrawWindow(WINDOW_DRAW_BUFFER_ONLY);
    if (update) {
        gpWindowManager->UpdateScreenRegion(0, 0, LOGICAL_SCREEN_WIDTH, LOGICAL_SCREEN_HEIGHT);
    }
    UpdateRadar(update, false);
    CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
    if (update) {
        UpdateScreen(false, false);
    }
}

void advManager::DeactivateCurrTown(void) {
    gpCurPlayer->m_currentTown = -1;
}

void advManager::DeactivateCurrHero(void) {
    DemobilizeCurrHero();
    gpCurPlayer->m_currentHero = -1;
}

void advManager::MobilizeCurrHero(b32 update) {
    if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        return;
    }
    if (m_heroMobilized) {
        return;
    }
    SetHeroContext(gpCurPlayer->m_currentHero, update);
}

void advManager::DemobilizeCurrHero(void) {
    if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        return;
    }
    if (!m_heroMobilized) {
        return;
    }

    m_heroMobilized = false;
    hero* heroPointer = gpGame->GetHero(gpCurPlayer->m_currentHero);
    StopCursor(1);
    mapCell* cell = GetCell(heroPointer->m_x, heroPointer->m_y);
    heroPointer->m_locationType = cell->m_triggerType;
    heroPointer->m_locationMetadata = cell->m_objectMetadata;
    heroPointer->m_direction = m_cursorDirection;
    if (m_cursorType == HERO_TYPE_BOAT) {
        heroPointer->m_eventFlags =
            HeroEventFlag(static_cast<i32>(heroPointer->m_eventFlags) | H2EnumIndex(HERO_EVENT_EMBARKED));
    }
    cell->m_triggerType = MAP_ACTION_TRIGGER(MAP_OBJECT_HERO_INTERACTION);
    cell->m_objectMetadata = heroPointer->m_id;
    cell->m_flags &= ~H2EnumIndex(MAP_CELL_HERO);
    m_cursorActive = false;
    CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
    UpdateScreen(false, false);
}

void advManager::SetTownContext(i32 townId) {
    DeactivateCurrHero();
    gpCurPlayer->m_currentTown = static_cast<i8>(townId);
    town* townPointer = gpGame->GetTown(gpCurPlayer->m_currentTown);
    m_mapOriginX = townPointer->m_x - VIEW_CENTER_CELL;
    m_mapOriginY = townPointer->m_y - VIEW_CENTER_CELL;

    i32 townNo = 0;
    i32 index;
    for (index = 0; index < gpCurPlayer->m_townCount; ++index) {
        if (gpCurPlayer->m_townIds[index] == townId) {
            townNo = index;
        }
    }
    if (townNo < gpCurPlayer->m_townLocatorPage) {
        gpCurPlayer->m_townLocatorPage = static_cast<i8>(townNo);
    } else if (townNo > gpCurPlayer->m_townLocatorPage + LOCATOR_VISIBLE_COUNT - 1) {
        gpCurPlayer->m_townLocatorPage =
            static_cast<i8>(townNo - (LOCATOR_VISIBLE_COUNT - 1));
    }

    UpdateHeroLocators(true, true);
    UpdateTownLocators(true, true);
    HideRoute(false, false, true);
    UpdBottomView(true, true, true);
    UpdateRadar(1, false);
    CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
    UpdateScreen(false, false);
    SetEnvironmentOrigin(m_mapOriginX + VIEW_CENTER_CELL, m_mapOriginY + VIEW_CENTER_CELL, true);

    townNo = H2EnumIndex(CELL_TERRAIN(GetCell(townPointer->m_x, townPointer->m_y)));
    if (static_cast<TerrainType>(townNo) != m_currentTerrain) {
        m_currentTerrain = townNo;
        gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
    }
    gpInputManager->ForceMouseMove();
    m_hoverCellX = 0;
}

void advManager::SetHeroContext(i32 heroId, b32 update) {
    if (heroId == INVALID_HERO) {
        return;
    }

    DeactivateCurrTown();
    HideRoute(false, false, true);
    DeactivateCurrHero();
    m_heroMobilized = true;
    gpCurPlayer->m_currentHero = static_cast<i8>(heroId);
    hero* contextHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    m_mapOriginX = contextHero->m_x - VIEW_CENTER_CELL;
    m_mapOriginY = contextHero->m_y - VIEW_CENTER_CELL;
    m_cursorMapY = VIEW_CENTER_CELL;
    m_cursorMapX = VIEW_CENTER_CELL;
    m_previousCursorMapY = CURSOR_INVALID_POSITION;
    m_previousCursorMapX = CURSOR_INVALID_POSITION;
    m_cursorType = contextHero->IsEmbarked()
                       ? HERO_TYPE_BOAT
                       : static_cast<HeroCursorType>(contextHero->m_faction);
    m_cursorDirection = contextHero->m_direction;
    m_cursorFrame = GetCursorBaseFrame(m_cursorDirection);

    mapCell* currentCell = GetCell(contextHero->m_x, contextHero->m_y);
    currentCell->m_flags |= H2EnumIndex(MAP_CELL_HERO);
    gpGame->RestoreCell(
        contextHero->m_x,
        contextHero->m_y,
        contextHero->m_locationType,
        contextHero->m_locationMetadata,
        NULL,
        4
    );

    i32 heroSlot = 0;
    i32 slotIndex;
    for (slotIndex = 0; slotIndex < gpCurPlayer->m_heroCount; ++slotIndex) {
        if (gpCurPlayer->m_heroIds[slotIndex] == heroId) {
            heroSlot = slotIndex;
        }
    }
    if (heroSlot < gpCurPlayer->m_heroLocatorPage) {
        gpCurPlayer->m_heroLocatorPage = static_cast<i8>(heroSlot);
    } else if (heroSlot > gpCurPlayer->m_heroLocatorPage + LOCATOR_VISIBLE_COUNT - 1) {
        gpCurPlayer->m_heroLocatorPage =
            static_cast<i8>(heroSlot - (LOCATOR_VISIBLE_COUNT - 1));
    }

    UpdateHeroLocators(true, true);
    UpdateTownLocators(true, true);
    if (!update && (m_active == true || gbThisNetHumanPlayer[giCurPlayer])) {
        Reseed(0, 0);
        SeedTo(contextHero->m_destinationX, contextHero->m_destinationY);
        ShowRoute(false, false, !update);
    }
    UpdBottomView(true, true, true);
    m_cursorActive = true;
    UpdateRadar(1, false);
    CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
    UpdateScreen(false, false);
    SetEnvironmentOrigin(m_mapOriginX + VIEW_CENTER_CELL, m_mapOriginY + VIEW_CENTER_CELL, true);

    heroSlot = static_cast<i32>(CELL_TERRAIN(currentCell));
    if (static_cast<TerrainType>(heroSlot) != m_currentTerrain) {
        m_currentTerrain = heroSlot;
        gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
    }
    if (!gbHeroMoving) {
        gpInputManager->ForceMouseMove();
        m_hoverCellX = 0;
    }
}

void advManager::DoHeroKnob(void) {
    i32 prevPage = gpCurPlayer->m_heroLocatorPage;
    i32 count = gpCurPlayer->m_heroCount;
    i32 pageIndex;
    double scale = ADVMGR_LOCATOR_HERO_SCROLL_SPAN_DOUBLE / (count - LOCATOR_VISIBLE_COUNT);
    i32 x;
    i32 y;
    gpMouseManager->MouseCoords(x, y);
    i32 offset = y - m_heroScrollKnob->m_y;
    gpInputManager->Flush();
    tag_message message;
    message = gpInputManager->GetEvent();

    while (message.type != MESSAGE_LEFT_BUTTON_UP && message.type != MESSAGE_RIGHT_BUTTON_UP) {
        if (message.type == MESSAGE_MOUSE_MOVE) {
            if (message.payload.mouse.y < offset + LOCATOR_SCROLL_BASE_Y) {
                message.payload.mouse.y = offset + LOCATOR_SCROLL_BASE_Y;
            }
            if (message.payload.mouse.y > offset + LOCATOR_KNOB_MAX_Y) {
                message.payload.mouse.y = offset + LOCATOR_KNOB_MAX_Y;
            }
            gpMouseManager->Main(message);
            m_heroScrollKnob->m_y = message.payload.mouse.y - offset;
            m_adventureWindow->DrawWindow();
            if (count > LOCATOR_VISIBLE_COUNT) {
                pageIndex = static_cast<i32>(
                    (m_heroScrollKnob->m_y - LOCATOR_SCROLL_BASE_Y) / scale
                );
                if (pageIndex != prevPage) {
                    gpCurPlayer->m_heroLocatorPage = static_cast<i8>(pageIndex);
                    if (pageIndex > count - (LOCATOR_VISIBLE_COUNT - 1)) {
                        pageIndex = count - (LOCATOR_VISIBLE_COUNT - 1);
                    }
                    UpdateHeroLocators(false, true);
                    m_heroScrollKnob->m_y = message.payload.mouse.y - offset;
                    m_adventureWindow->DrawWindow();
                    prevPage = pageIndex;
                }
            }
        }
        Process1WindowsMessage();
        message = gpInputManager->GetEvent();
    }
    m_heroScrollKnob->m_flags &= ~WIDGET_FLAG_SELECTED;
    UpdateHeroLocators(true, true);
}

void advManager::DoTownKnob(void) {
    i32 prevPage = gpCurPlayer->m_townLocatorPage;
    i32 count = gpCurPlayer->m_townCount;
    i32 pageIndex;
    double scale = ADVMGR_LOCATOR_HERO_SCROLL_SPAN_DOUBLE / (count - LOCATOR_VISIBLE_COUNT);
    i32 x;
    i32 y;
    gpMouseManager->MouseCoords(x, y);
    i32 offset = y - m_townScrollKnob->m_y;
    gpInputManager->Flush();
    tag_message message;
    message = gpInputManager->GetEvent();

    while (message.type != MESSAGE_LEFT_BUTTON_UP && message.type != MESSAGE_RIGHT_BUTTON_UP) {
        if (message.type == MESSAGE_MOUSE_MOVE) {
            if (message.payload.mouse.y < offset + LOCATOR_SCROLL_BASE_Y) {
                message.payload.mouse.y = offset + LOCATOR_SCROLL_BASE_Y;
            }
            if (message.payload.mouse.y > offset + LOCATOR_KNOB_MAX_Y) {
                message.payload.mouse.y = offset + LOCATOR_KNOB_MAX_Y;
            }
            gpMouseManager->Main(message);
            m_townScrollKnob->m_y = message.payload.mouse.y - offset;
            m_adventureWindow->DrawWindow();
            if (count > LOCATOR_VISIBLE_COUNT) {
                pageIndex = static_cast<i32>(
                    (m_townScrollKnob->m_y - LOCATOR_SCROLL_BASE_Y) / scale
                );
                if (pageIndex != prevPage) {
                    gpCurPlayer->m_townLocatorPage = static_cast<i8>(pageIndex);
                    if (pageIndex > count - (LOCATOR_VISIBLE_COUNT - 1)) {
                        pageIndex = count - (LOCATOR_VISIBLE_COUNT - 1);
                    }
                    UpdateTownLocators(false, true);
                    m_townScrollKnob->m_y = message.payload.mouse.y - offset;
                    m_adventureWindow->DrawWindow();
                    prevPage = pageIndex;
                }
            }
        }
        Process1WindowsMessage();
        message = gpInputManager->GetEvent();
    }
    m_townScrollKnob->m_flags &= ~WIDGET_FLAG_SELECTED;
    UpdateTownLocators(true, true);
}

void advManager::CastSpell(SpellType spell) {
    hero* hero;
    CreatureType mineGuard;
    i32 guardianCount [[maybe_unused]];
    mapCell* cell;
    i32 power;
    if (gpCurPlayer->m_currentHero != INVALID_HERO) {
        hero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    } else {
        hero = NULL;
    }

    switch (spell) {
        case SPELL_SET_EARTH_GUARDIAN:
            mineGuard = CREATURE_EARTH_ELEMENTAL;
            goto setMineGuardian;
        case SPELL_SET_AIR_GUARDIAN:
            mineGuard = CREATURE_AIR_ELEMENTAL;
            goto setMineGuardian;
        case SPELL_SET_FIRE_GUARDIAN:
            mineGuard = CREATURE_FIRE_ELEMENTAL;
            goto setMineGuardian;
        case SPELL_SET_WATER_GUARDIAN:
            mineGuard = CREATURE_WATER_ELEMENTAL;
            goto setMineGuardian;
        case SPELL_HAUNT:
            mineGuard = CREATURE_GHOST;
            goto setMineGuardian;
        setMineGuardian:
            cell = gpAdvManager->GetCell(hero->m_x, hero->m_y);
            if (cell->m_triggerType != (MAP_ACTION_TRIGGER(MAP_OBJECT_MINE))) {
                NormalDialog(
                    localization::Tr("adventure.spell.mine_guardian.requires_mine"),
                    1
                );
                return;
            }
            gpGame->m_mines[cell->m_objectMetadata].guardianType =
                mineGuard;
            power = hero->Stats(HERO_PRIMARY_SPELL_POWER);
            if (power > MINE_GUARDIAN_MAX_POWER) {
                power = MINE_GUARDIAN_MAX_POWER;
            }
            gpGame->m_mines[cell->m_objectMetadata].guardianCount =
                static_cast<u8>(power * MINE_GUARDIANS_PER_POWER);
            if (spell == SPELL_HAUNT) {
                gpGame->ClaimMine(cell->m_objectMetadata, -1);
            }
            break;
        case SPELL_VIEW_MINES:
        case SPELL_VIEW_RESOURCES:
        case SPELL_VIEW_ARTIFACTS:
        case SPELL_VIEW_TOWNS:
        case SPELL_VIEW_HEROES:
        case SPELL_VIEW_ALL:
            ViewWorld(spell, spell == SPELL_VIEW_ALL, spell == SPELL_VIEW_ALL);
            break;
        case SPELL_IDENTIFY_HERO:
            m_identifyHeroActive = true;
            NormalDialog(
                localization::Tr("adventure.spell.identify_hero.success"),
                1
            );
            break;
        case SPELL_SUMMON_BOAT:
            SummonBoat();
            break;
        case SPELL_DIMENSION_DOOR:
        case SPELL_TOWN_GATE:
        case SPELL_TOWN_PORTAL:
            if (hero->m_remainingMobility == 0) {
                NormalDialog(
                    localization::Tr("adventure.spell.travel.too_tired"),
                    1
                );
                return;
            }
            if (hero->m_remainingMobility < TRAVEL_SPELL_MOBILITY_COST) {
                hero->m_remainingMobility = 0;
            } else {
                hero->m_remainingMobility -= TRAVEL_SPELL_MOBILITY_COST;
            }
            UpdateHeroLocator(-1, true, true);
            if (spell == SPELL_DIMENSION_DOOR) {
                DimensionDoor();
            } else {
                TownGate(spell);
            }
            break;
        case SPELL_VISIONS:
            if (!DoVisions(hero)) {
                return;
            }
            break;
        default:
            break;
    }

    if (spell != SPELL_DIMENSION_DOOR && spell != SPELL_TOWN_GATE && spell != SPELL_TOWN_PORTAL) {
        gpGame->GetHero(gpCurPlayer->m_currentHero)->UseSpell(spell);
    }
}

i32 SaveGame(void) {
    i32 currentSuccess = 0;
    i32 nPlayers = 0;
    gpAdvManager->DisableButtons();
    gpMouseManager->SetPointer(
        "advmice.mse",
        ADVENTURE_POINTER_DEFAULT,
        MOUSE_AUTO_CURSOR_TYPE
    );
    i32 i;
    for (i = 0; i < GAME_PLAYER_COUNT; ++i) {
        if (!gpGame->m_playerDead[i] && gbHumanPlayer[i]) {
            ++nPlayers;
        }
    }

    char suffix[SAVE_EXTENSION_SIZE];
    char pattern[SAVE_PATTERN_SIZE];
    if (gbInCampaign) {
        sprintf(suffix, ".GMC");
        sprintf(pattern, "*.GMC");
    } else if (xIsPlayingExpansionCampaign) {
        sprintf(suffix, ".GXC");
        sprintf(pattern, "*.GXC");
    } else if (xIsExpansionMap) {
        sprintf(suffix, ".GX%d", nPlayers);
        sprintf(pattern, "*.GX%d", nPlayers);
    } else {
        sprintf(suffix, ".GM%d", nPlayers);
        sprintf(pattern, "*.GM%d", nPlayers);
    }

    fileRequester* requester = new fileRequester(
        SAVE_REQUESTER_X,
        SAVE_REQUESTER_Y,
        FILE_REQUESTER_SAVE_GAME,
        pattern,
        gcGamePath,
        suffix
    );
    if (requester == NULL) {
        MemError();
    }
    i32 status = gpExec->DoDialog(requester);
    if (status == FILE_REQUESTER_OK) {
        currentSuccess = 1;
        bFreshSave = true;
        currentSuccess = gpGame->SaveGame(gLastFilename, false, false);
        if (currentSuccess) {
            NormalDialog(
                localization::Tr("save.success")
                ,
                1
            );
        }
    }
    delete requester;
    gpAdvManager->EnableButtons();
    return currentSuccess;
}

void advManager::CheckCastSpell(void) {
    if (gpCurPlayer->m_currentHero != INVALID_HERO) {
        MobilizeCurrHero(false);
        CompleteDraw(false);
        UpdateScreen(false, false);
        gpMouseManager->SetPointer(
            "advmice.mse",
            ADVENTURE_POINTER_DEFAULT,
            MOUSE_AUTO_CURSOR_TYPE
        );
        CastSpell(gpGame->ViewSpells(
            gpGame->GetHero(gpCurPlayer->m_currentHero),
            SPELL_TYPE_ADVENTURE,
            NullHandler,
            0
        ));
    }
}

MessageDispatchResult DimensionDoorHandler(tag_message& message) {
    if (glTimers[0] < KBTickCount()) {
        gpAdvManager
            ->CompleteDraw(gpAdvManager->m_mapOriginX, gpAdvManager->m_mapOriginY, false, true);
        gpAdvManager->UpdateScreen(false, false);
    }

    i32 mouseX = message.payload.mouse.screenX;
    i32 mouseY = message.payload.mouse.screenY;
    b32 result = false;

    switch (message.type) {
        case MESSAGE_WIDGET:
            switch (message.payload.widget.command) {
                case WIDGET_NOTIFY_SELECT:
                    switch (message.payload.widget.id) {
                        case DIMENSION_DOOR_FIRST_BUTTON:
                        case DIMENSION_DOOR_LAST_BUTTON:
                            if ((H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
                            } else {
                                if (gpWindowManager->m_dialogResult == TRAVEL_DIALOG_ACCEPT) {
                                    result = true;
                                }
                            }
                            break;
                    }
                    break;
                case WIDGET_NOTIFY_DESELECT:
                    switch (message.payload.widget.id) {
                        case DIMENSION_DOOR_CLOSE_BUTTON:
                            gpWindowManager->m_dialogResult = 0;
                            result = true;
                            break;
                    }
                    break;
            }
            break;

        case MESSAGE_MOUSE_MOVE:
            if (InMapArea(message.payload.mouse.screenX, message.payload.mouse.screenY)) {
                mouseX /= CELL_PIXELS;
                mouseY /= CELL_PIXELS;
                if (mouseX < 0) {
                    mouseX = 0;
                }
                if (mouseY < 0) {
                    mouseY = 0;
                }
                if (mouseX > VIEW_LAST_CELL) {
                    mouseX = VIEW_LAST_CELL;
                }
                if (mouseY > VIEW_LAST_CELL) {
                    mouseY = VIEW_LAST_CELL;
                }

                if (gpAdvManager->m_hoverCellX != mouseX
                    || gpAdvManager->m_hoverCellY != mouseY) {
                    gpAdvManager->m_hoverCellX = mouseX;
                    gpAdvManager->m_hoverCellY = mouseY;
                    mapCell* cell = gpAdvManager->GetCell(
                        gpAdvManager->m_mapOriginX + mouseX,
                        gpAdvManager->m_mapOriginY + mouseY
                    );
                    if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))
                        || (cell->m_flags & H2EnumIndex(MAP_CELL_OCCUPIED))) {
                        gpWindowManager->m_dialogResult = 0;
                        gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                    } else {
                        gpWindowManager->m_dialogResult = TRAVEL_DIALOG_ACCEPT;
                        gpMouseManager->SetPointer(ADVENTURE_POINTER_MOVE);
                    }
                }
            } else {
                gpWindowManager->m_dialogResult = 0;
                gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
                return MESSAGE_DISPATCH_CONSUME;
            }
            break;
    }

    if (result) {
        message.payload.widget.id = DIMENSION_DOOR_FIRST_BUTTON;
        message.payload.widget.command = WIDGET_COMMAND_DIALOG_SELECT;
        return MESSAGE_DISPATCH_FORWARD;
    }
    return MESSAGE_DISPATCH_CONSUME;
}

b32 advManager::ComboDraw(i32 originX, i32 originY, b32 animate) {
    i32 updateCount [[maybe_unused]];
    i32 tileX;
    i32 drawX;
    i32 tileY;
    i32 drawY;
    mapCell* cell;

    PollSound();
    if (bShowIt == false) {
        return false;
    }

    if (m_forceCompleteDraw != false) {
        CompleteDraw(originX, originY, false, true);
        return true;
    }

    if (animate != false) {
        giFrameCount += giFrameStep;
        if (giFrameCount < COMBO_FRAME_LIMIT) {
            Process1WindowsMessage();
            if (glTimers[0] < KBTickCount()) {
                glTimers[0] = KBTickCount() + TIMER_DELAY;
            }
            PollSound();
            return false;
        } else {
            giFrameCount = 0;
        }
    }

    m_previousOriginX = m_mapOriginX;
    m_previousOriginY = m_mapOriginY;
#if HOMM2_FIX_BUGS
    memset(bComboDraw, 0, sizeof(bComboDraw));
#else
    memset(bComboDraw, 0, COMBO_CLEAR_BYTES);
#endif
    m_comboHeroDrawn = false;

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (originX + drawX >= 0 && originX + drawX < MAP_WIDTH && originY + drawY >= 0
                && originY + drawY < MAP_HEIGHT) {
                cell = GetCell(originX + drawX, originY + drawY);

                if (cell->m_animatedObject || cell->m_animatedOverlay) {
                    ++bComboDraw[drawX][drawY];
                }
                if ((cell->m_triggerType & MAP_TRIGGER_TYPE_MASK) == MAP_OBJECT_WINDMILL) {
                    ++bComboDraw[drawX][drawY];
                }
                if ((cell->m_triggerType & MAP_TRIGGER_TYPE_MASK) == MAP_OBJECT_ALCHEMIST_LAB) {
                    ++bComboDraw[drawX][drawY];
                }

                if (cell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_MONSTER))) {
                    ++bComboDraw[drawX][drawY];
                    ++bComboDraw[drawX - 1][drawY];
                    if (GetCloudLookup(drawX + originX, drawY + originY) != 0) {
                        bComboDraw[drawX + 1][drawY] += COMBO_CLOUD_MARK;
                        if (drawY >= 1) {
                            bComboDraw[drawX][drawY - 1] += COMBO_CLOUD_MARK;
                            bComboDraw[drawX + 1][drawY - 1] += COMBO_CLOUD_MARK;
                        }
                    } else {
                        ++bComboDraw[drawX + 1][drawY];
                        if (drawY >= 1) {
                            ++bComboDraw[drawX][drawY - 1];
                            ++bComboDraw[drawX + 1][drawY - 1];
                        }
                    }
                }

                if (cell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_HERO_INTERACTION))
                    || cell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_BOAT))) {
                    ++bComboDraw[drawX][drawY];
                    if (GetCloudLookup(drawX + originX, drawY + originY) != 0) {
                        bComboDraw[drawX + 1][drawY] += COMBO_CLOUD_MARK;
                        bComboDraw[drawX][drawY + 1] += COMBO_CLOUD_MARK;
                        bComboDraw[drawX + 1][drawY + 1] += COMBO_CLOUD_MARK;
                        bComboDraw[drawX + COMBO_FAR_NEIGHBOR_OFFSET][drawY] += COMBO_CLOUD_MARK;
                        if (drawY >= 1) {
                            bComboDraw[drawX][drawY - 1] += COMBO_CLOUD_MARK;
                        }
                        if (drawX >= 1) {
                            bComboDraw[drawX - 1][drawY] += COMBO_CLOUD_MARK;
                            *(bComboDraw[drawX - 1] + drawY + 1) += COMBO_CLOUD_MARK;
                            if (drawX >= COMBO_FAR_NEIGHBOR_OFFSET) {
                                bComboDraw[drawX - COMBO_FAR_NEIGHBOR_OFFSET][drawY] +=
                                    COMBO_CLOUD_MARK;
                            }
                            if (drawY >= 1) {
                                ++bComboDraw[drawX - COMBO_FAR_NEIGHBOR_OFFSET][drawY - 1];
                            }
                        }
                    } else {
                        ++bComboDraw[drawX + 1][drawY];
                        ++bComboDraw[drawX][drawY + 1];
                        ++bComboDraw[drawX + 1][drawY + 1];
                        ++bComboDraw[drawX + COMBO_FAR_NEIGHBOR_OFFSET][drawY];
                        if (drawY >= 1) {
                            ++bComboDraw[drawX][drawY - 1];
                        }
                        if (drawX >= 1) {
                            ++bComboDraw[drawX - 1][drawY];
                            ++bComboDraw[drawX - 1][drawY + 1];
                            if (drawX >= COMBO_FAR_NEIGHBOR_OFFSET) {
                                ++bComboDraw[drawX - COMBO_FAR_NEIGHBOR_OFFSET][drawY];
                            }
                            if (drawY >= 1) {
                                ++bComboDraw[drawX - COMBO_FAR_NEIGHBOR_OFFSET][drawY - 1];
                            }
                        }
                    }
                }
            }
        }
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
            if (bComboDraw[drawX][drawY] != 0) {
                if (originX + drawX < 0 || originX + drawX >= MAP_WIDTH || originY + drawY < 0
                    || originY + drawY >= MAP_HEIGHT) {
                    *(bComboDraw[drawX] + drawY) = 0;
                } else if (*(bComboDraw[drawX] + drawY) < COMBO_CLOUD_MARK
                           && GetCloudLookup(drawX + originX, drawY + originY) == 0) {
                    *(bComboDraw[drawX] + drawY) = 0;
                }
            }
        }
    }

    if (m_heroMobilized != false) {
        for (drawY = COMBO_HERO_AREA_TOP; drawY <= COMBO_HERO_AREA_BOTTOM - 1; ++drawY) {
            for (drawX = COMBO_HERO_AREA_LEFT; drawX <= COMBO_HERO_AREA_RIGHT - 1; ++drawX) {
                ++bComboDraw[drawX][drawY];
            }
        }
    }

    if (m_cursorType == HERO_TYPE_BOAT) {
        ++bComboDraw[VIEW_CENTER_CELL - 1][COMBO_HERO_AREA_LEFT];
        ++bComboDraw[VIEW_CENTER_CELL][COMBO_HERO_AREA_LEFT];
        ++bComboDraw[VIEW_CENTER_CELL + 1][COMBO_HERO_AREA_LEFT];
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
            cell = GetCell(originX + drawX, originY + drawY);
            if (cell->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_MINE))) {
                if (gpGame->m_mines[cell->m_objectMetadata].guardianType == CREATURE_GHOST) {
                    ++bComboDraw[drawX][drawY];
                    ++bComboDraw[drawX + 1][drawY];
                    if (drawX < VIEW_CELL_COUNT) {
                        ++bComboDraw[drawX + COMBO_FAR_NEIGHBOR_OFFSET][drawY];
                    }
                    if (drawX > 0) {
                        ++bComboDraw[drawX - 1][drawY];
                    }
                    if (drawY > 0) {
                        ++bComboDraw[drawX][drawY - 1];
                        ++bComboDraw[drawX + 1][drawY - 1];
                        if (drawX < VIEW_CELL_COUNT) {
                            ++bComboDraw[drawX + COMBO_FAR_NEIGHBOR_OFFSET][drawY - 1];
                        }
                        if (drawX > 0) {
                            ++bComboDraw[drawX - 1][drawY - 1];
                        }
                    }
                    if (drawY > 1) {
                        ++bComboDraw[drawX][drawY - COMBO_FAR_NEIGHBOR_OFFSET];
                        ++bComboDraw[drawX + 1][drawY - COMBO_FAR_NEIGHBOR_OFFSET];
                        if (drawX < VIEW_CELL_COUNT) {
                            ++bComboDraw[drawX + COMBO_FAR_NEIGHBOR_OFFSET]
                                        [drawY - COMBO_FAR_NEIGHBOR_OFFSET];
                        }
                        if (drawX > 0) {
                            ++bComboDraw[drawX - 1][drawY - COMBO_FAR_NEIGHBOR_OFFSET];
                        }
                    }
                } else if (drawY > 0 && bComboDraw[drawX][drawY - 1] != 0) {
                    ++bComboDraw[drawX][drawY];
                }
            }
        }
    }

    if (m_routeShown != false && m_routeMap != NULL) {
        for (drawY = 1; drawY < VIEW_CELL_COUNT - 1; ++drawY) {
            for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
                if (bComboDraw[drawX][drawY] == 0) {
                    continue;
                }
                tileX = originX + drawX;
                tileY = originY + drawY;
                if (tileX < 0 || tileX > MAP_WIDTH - 1 || tileY < 1
                    || tileY > MAP_HEIGHT - COMBO_FAR_NEIGHBOR_OFFSET) {
                    continue;
                }
                if (ADVMGR_ROUTE_AT(tileX, tileY) != 0) {
                    ++bComboDraw[drawX][drawY + 1];
                }
                if (ADVMGR_ROUTE_AT(tileX, tileY - 1) != 0) {
                    ++bComboDraw[drawX][drawY - 1];
                }
            }
        }
    }

    gpMouseManager->m_cursorReady = false;
    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY] != 0) {
                DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_GROUND, false);
            }
        }
    }

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY] != 0) {
                DrawCell(
                    originX + drawX,
                    originY + drawY,
                    drawX,
                    drawY,
                    ADVMGR_DRAW_HERO_SHADOW,
                    false
                );
            }
        }
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        if (bComboDraw[drawX][0] != 0) {
            DrawCell(originX + drawX, originY, drawX, 0, ADVMGR_DRAW_OBJECT, false);
        }
    }

    for (drawY = 1; drawY < VIEW_CELL_COUNT; ++drawY) {
        PollSound();
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY - 1] != 0) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_HERO,
                    false
                );
            }
        }
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY - 1] != 0) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_OVERLAY,
                    false
                );
            }
        }
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (giDeferObjDrawX == originX + drawX && giDeferObjDrawY == originY + drawY) {
                continue;
            }
            if (giDeferObjDrawX == originX + drawX && giDeferObjDrawY + 1 == originY + drawY) {
                DrawCell(
                    originX + drawX,
                    originY + drawY - 1,
                    drawX,
                    drawY - 1,
                    ADVMGR_DRAW_OBJECT,
                    false
                );
            }
            if (bComboDraw[drawX][drawY] != 0) {
                DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_OBJECT, false);
            }
        }
    }

    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        if (bComboDraw[drawX][VIEW_CELL_COUNT - 1] != 0) {
            DrawCell(
                originX + drawX,
                originY + VIEW_CELL_COUNT - 1,
                drawX,
                VIEW_CELL_COUNT - 1,
                ADVMGR_DRAW_HERO,
                false
            );
        }
    }
    for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
        if (bComboDraw[drawX][VIEW_CELL_COUNT - 1] != 0) {
            DrawCell(
                originX + drawX,
                originY + VIEW_CELL_COUNT - 1,
                drawX,
                VIEW_CELL_COUNT - 1,
                ADVMGR_DRAW_OVERLAY,
                false
            );
        }
    }

    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY] != 0) {
                DrawCell(
                    originX + drawX,
                    originY + drawY,
                    drawX,
                    drawY,
                    ADVMGR_DRAW_OVERLAY_TOP,
                    false
                );
            }
        }
    }
    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY] != 0) {
                DrawCell(originX + drawX, originY + drawY, drawX, drawY, ADVMGR_DRAW_CLOUD, false);
            }
        }
    }

    DrawAdventureBorder();
    gpMouseManager->m_cursorReady = true;
    PollSound();
    UpdBottomView(false, true, true);

    giLimitUpdMinX = VIEW_CELL_COUNT;
    giLimitUpdMinY = VIEW_CELL_COUNT;
    giLimitUpdMaxX = 0;
    giLimitUpdMaxY = 0;
    updateCount = 0;
    for (drawY = 0; drawY < VIEW_CELL_COUNT; ++drawY) {
        for (drawX = 0; drawX < VIEW_CELL_COUNT; ++drawX) {
            if (bComboDraw[drawX][drawY] != 0) {
                ++updateCount;
                if (drawX < giLimitUpdMinX) {
                    giLimitUpdMinX = drawX;
                }
                if (drawX > giLimitUpdMaxX) {
                    giLimitUpdMaxX = drawX;
                }
                if (drawY < giLimitUpdMinY) {
                    giLimitUpdMinY = drawY;
                }
                if (drawY > giLimitUpdMaxY) {
                    giLimitUpdMaxY = drawY;
                }
            }
        }
    }

    giLimitUpdMinX *= CELL_PIXELS;
    giLimitUpdMinY *= CELL_PIXELS;
    giLimitUpdMaxX = (giLimitUpdMaxX + 1) * CELL_PIXELS - 1;
    giLimitUpdMaxY = (giLimitUpdMaxY + 1) * CELL_PIXELS - 1;
    if (giLimitUpdMinX < COMBO_UPDATE_MIN) {
        giLimitUpdMinX = COMBO_UPDATE_MIN;
    }
    if (giLimitUpdMaxX > COMBO_UPDATE_MAX) {
        giLimitUpdMaxX = COMBO_UPDATE_MAX;
    }
    if (giLimitUpdMinY < COMBO_UPDATE_MIN) {
        giLimitUpdMinY = COMBO_UPDATE_MIN;
    }
    if (giLimitUpdMaxY > COMBO_UPDATE_MAX) {
        giLimitUpdMaxY = COMBO_UPDATE_MAX;
    }

    if (giLimitUpdMinX > giLimitUpdMaxX || giLimitUpdMinY > giLimitUpdMaxY) {
        giLimitUpdMinX = giLimitUpdMaxX - 1;
        giLimitUpdMinY = giLimitUpdMaxY - 1;
        return false;
    }
    return true;
}

b32 advManager::ComboDraw(b32 animate) {
    return ComboDraw(m_mapOriginX, m_mapOriginY, animate);
}

void advManager::SetEnvironmentOrigin(i32 originX, i32 originY, b32 stopSounds) {
    i32 soundRadius;
    i32 edgeOffset;
    i32 maxCells [[maybe_unused]] = ADVMGR_ACTIVE_SOUND_COUNT;
    i32 layer;

    if (gbSoundEnabled == false) {
        return;
    }

    for (edgeOffset = 0; edgeOffset < ADVMGR_ACTIVE_SOUND_COUNT; ++edgeOffset) {
        if (m_activeSounds[edgeOffset].soundId != ADVMGR_ENVIRONMENT_SOUND_NONE) {
            if (stopSounds != false) {
                gpSoundManager->StopSample(
                    m_loopingSamples[H2EnumIndex(m_activeSounds[edgeOffset].soundId)]
                );
                m_activeSounds[edgeOffset].soundId = ADVMGR_ENVIRONMENT_SOUND_NONE;
                m_activeSounds[edgeOffset].distance = ENVIRONMENT_SOUND_FAR_DISTANCE;
            } else {
                m_activeSounds[edgeOffset].distance = ENVIRONMENT_SOUND_FAR_DISTANCE;
            }
        }
    }

    if (originX == ENVIRONMENT_ORIGIN_NONE) {
        return;
    }

    if (gConfig.soundVolume != CONFIG_VOLUME_MUTED) {
        m_activeSoundMask = 0;
        for (layer = ENVIRONMENT_SOUND_FIRST_LAYER;
             layer <= ENVIRONMENT_SOUND_LAYER_COUNT;
             ++layer) {
            InsertSound(originX, originY, 0, layer);
            for (soundRadius = 0; soundRadius < ADVMGR_ACTIVE_SOUND_COUNT; ++soundRadius) {
                for (edgeOffset = 0; edgeOffset < soundRadius * ENVIRONMENT_SOUND_EDGE_SPAN;
                     ++edgeOffset) {
                    InsertSound(
                        originX - soundRadius + edgeOffset,
                        originY - soundRadius,
                        soundRadius,
                        layer
                    );
                    InsertSound(
                        originX + soundRadius,
                        originY - soundRadius + edgeOffset,
                        soundRadius,
                        layer
                    );
                    InsertSound(
                        originX + soundRadius - edgeOffset,
                        originY + soundRadius,
                        soundRadius,
                        layer
                    );
                    InsertSound(
                        originX - soundRadius,
                        originY + soundRadius - edgeOffset,
                        soundRadius,
                        layer
                    );
                }
            }
        }

        for (edgeOffset = 0; edgeOffset < ADVMGR_ACTIVE_SOUND_COUNT; ++edgeOffset) {
            if (m_activeSounds[edgeOffset].soundId != ADVMGR_ENVIRONMENT_SOUND_NONE
                && m_activeSounds[edgeOffset].distance > ENVIRONMENT_SOUND_MAX_DISTANCE) {
                gpSoundManager->StopSample(
                    m_loopingSamples[H2EnumIndex(m_activeSounds[edgeOffset].soundId)]
                );
                m_activeSounds[edgeOffset].soundId = ADVMGR_ENVIRONMENT_SOUND_NONE;
            }
            if (m_activeSounds[edgeOffset].soundId != ADVMGR_ENVIRONMENT_SOUND_NONE
                && (m_activeSoundMask & (1 << H2EnumIndex(m_activeSounds[edgeOffset].soundId))) != 0) {
                gpSoundManager->ModifySample(
                    m_loopingSamples[H2EnumIndex(m_activeSounds[edgeOffset].soundId)],
                    ADVMGR_ENVIRONMENT_VOLUME(m_activeSounds[edgeOffset].distance)
                );
            }
        }
    }
}

void advManager::CheckLoadSample(i32 index) {
    if (m_loopingSamples[index] == NULL) {
        TrimLoopingSounds(ADVMGR_ACTIVE_SOUND_COUNT);
        sprintf(
            gText,
            "loop%04d.82M",
            index
        );
        m_loopingSamples[index] = gpResourceManager->GetSample(gText);
    }
}

AdventureEnvironmentSoundId advManager::GetSoundId(i32 x, i32 y) {
    mapCell* cell = m_mapData->GetCell(x, y);
    AdventureEnvironmentSoundId soundId [[maybe_unused]] = ADVMGR_ENVIRONMENT_SOUND_NONE;

    if (CELL_TERRAIN(cell) == TERRAIN_WATER
        && (giGroundShape[cell->m_terrainImageIndex] & SOUND_GROUND_SHAPE_MASK)) {
        return ADVMGR_SOUND_COASTLINE;
    }

    if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
        switch (cell->m_triggerType & MAP_TRIGGER_TYPE_MASK) {
            case MAP_OBJECT_ARCHER_HOUSE:
                return ADVMGR_SOUND_DWELLING;
            case MAP_OBJECT_DWARF_COTTAGE:
                return ADVMGR_SOUND_DWELLING;
            case MAP_OBJECT_PEASANT_HUT:
                return ADVMGR_SOUND_DWELLING;
            case MAP_OBJECT_LOG_CABIN:
                return ADVMGR_SOUND_DWELLING;
            case MAP_OBJECT_DWARF_CABIN:
                return ADVMGR_SOUND_DWELLING;
            case MAP_OBJECT_RUINS:
                return ADVMGR_SOUND_RUINS;
            case MAP_OBJECT_DERELICT_SHIP:
                return ADVMGR_SOUND_DERELICT_SHIP;
            case MAP_OBJECT_TRADING_POST:
                return ADVMGR_SOUND_TRADING_POST;
            case MAP_OBJECT_SHRINE_FIRST_CIRCLE:
                return ADVMGR_SOUND_SHRINE;
            case MAP_OBJECT_SHRINE_SECOND_CIRCLE:
                return ADVMGR_SOUND_SHRINE;
            case MAP_OBJECT_SHRINE_THIRD_CIRCLE:
                return ADVMGR_SOUND_SHRINE;
            case MAP_OBJECT_BUOY:
                return ADVMGR_SOUND_BUOY;
            case MAP_OBJECT_SHIPWRECK:
                return ADVMGR_SOUND_SHIPWRECK;
            case MAP_OBJECT_WHIRLPOOL:
                return ADVMGR_SOUND_COAST;
            case MAP_OBJECT_CAMPFIRE:
                return ADVMGR_SOUND_CAMPFIRE;
            case MAP_OBJECT_WINDMILL:
                return ADVMGR_SOUND_WINDMILL;
            case MAP_OBJECT_FOUNTAIN:
                return ADVMGR_SOUND_FOUNTAIN;
            case MAP_OBJECT_ARTESIAN_SPRING:
                return ADVMGR_SOUND_FOUNTAIN;
            case MAP_OBJECT_WATERING_HOLE:
                return ADVMGR_SOUND_WATERING_HOLE;
            case MAP_OBJECT_STONE_LITHS:
                return ADVMGR_SOUND_STONE_LITHS;
            case MAP_OBJECT_ORACLE:
                return ADVMGR_SOUND_ORACLE;
            case MAP_OBJECT_WATER_WHEEL:
                return ADVMGR_SOUND_WATER_WHEEL;
            case MAP_OBJECT_ALCHEMIST_LAB:
                if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                    return ADVMGR_SOUND_ALCHEMIST_LAB_ACTION;
                }
                break;
            case MAP_OBJECT_MINE:
                if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                    return ADVMGR_SOUND_MINE;
                }
                break;
            case MAP_OBJECT_ABANDONED_MINE:
                if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                    return ADVMGR_SOUND_ABANDONED_MINE;
                }
                break;
            case MAP_OBJECT_SAWMILL:
                if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                    return ADVMGR_SOUND_SAWMILL;
                }
                break;
            case MAP_OBJECT_DAEMON_CAVE:
                if ((H2EnumIndex((cell->m_triggerType) & (MAP_TRIGGER_ACTION_FLAG)))) {
                    return ADVMGR_SOUND_DAEMON_CAVE;
                }
                break;
        }
    } else {
        switch (cell->m_triggerType) {
            case MAP_PASSIVE_TRIGGER(MAP_OBJECT_TAR_PIT):
                return ADVMGR_SOUND_TAR_PIT;
            case MAP_PASSIVE_TRIGGER(MAP_OBJECT_LAVA_POOL):
                if (cell->m_objectIndex >= SOUND_ALCHEMIST_FRAME_FIRST
                    && cell->m_objectIndex <= SOUND_ALCHEMIST_FRAME_LAST) {
                    return ADVMGR_SOUND_ALCHEMIST_LAB;
                } else {
                    return ADVMGR_SOUND_LAVA_POOL;
                }
            case MAP_PASSIVE_TRIGGER(MAP_OBJECT_VOLCANO):
                if (cell->m_objectTileset == TILESET_OBJNLAV3
                    || cell->m_objectTileset == TILESET_OBJNLAV2) {
                    return ADVMGR_SOUND_LARGE_VOLCANO;
                } else {
                    return ADVMGR_SOUND_SMALL_VOLCANO;
                }
            case MAP_PASSIVE_TRIGGER(MAP_OBJECT_WATER_LAKE):
                if (cell->m_objectTileset == TILESET_OBJNSNOW) {
                    break;
                }
                return ADVMGR_SOUND_WATERING_HOLE;
        }

        switch (cell->m_objectTileset) {
            case TILESET_STREAM:
                return ADVMGR_SOUND_STREAM;
            case TILESET_OBJNWAT2:
                if (cell->m_objectIndex == SOUND_SEAGULL_FRAME_FIRST
                    || cell->m_objectIndex == SOUND_SEAGULL_FRAME_LAST) {
                    return ADVMGR_SOUND_SEAGULLS;
                }
                break;
        }
    }

    return ADVMGR_ENVIRONMENT_SOUND_NONE;
}

void advManager::InsertSound(i32 x, i32 mapY, i32 distance, i32 soundLayer) {
    i32 soundSlot;
    i32 distanceLimit;
    i32 activeIndex;
    AdventureEnvironmentSoundId soundId;

    if (x < 0 || mapY < 0 || x >= MAP_WIDTH || mapY >= MAP_HEIGHT) {
        return;
    }

    soundId = GetSoundId(x, mapY);
    if (soundId == ADVMGR_ENVIRONMENT_SOUND_NONE) {
        return;
    }

    for (activeIndex = 0; activeIndex < ADVMGR_ACTIVE_SOUND_COUNT; ++activeIndex) {
        if (m_activeSounds[activeIndex].soundId == soundId) {
            if (m_activeSounds[activeIndex].distance > distance) {
                m_activeSounds[activeIndex].distance = distance;
                m_activeSoundMask |= (1 << H2EnumIndex(m_activeSounds[activeIndex].soundId));
            }
            return;
        }
    }

    if (soundLayer == ENVIRONMENT_SOUND_FIRST_LAYER) {
        return;
    }

    distanceLimit = distance;
    soundSlot = -1;
    for (activeIndex = 0; activeIndex < ADVMGR_ACTIVE_SOUND_COUNT; ++activeIndex) {
        if (m_activeSounds[activeIndex].distance > distanceLimit) {
            distanceLimit = m_activeSounds[activeIndex].distance;
            soundSlot = activeIndex;
        }
    }

    if (soundSlot != -1) {
        if (m_activeSounds[soundSlot].soundId != ADVMGR_ENVIRONMENT_SOUND_NONE) {
            gpSoundManager->StopSample(m_loopingSamples[H2EnumIndex(m_activeSounds[soundSlot].soundId)]);
        }
        m_activeSounds[soundSlot].soundId = soundId;
        m_activeSounds[soundSlot].distance = distance;
        CheckLoadSample(H2EnumIndex(soundId));
        m_loopingSamples[H2EnumIndex(soundId)]->m_playbackData.volume = ADVMGR_ENVIRONMENT_VOLUME(distance);
        m_loopingSamples[H2EnumIndex(soundId)]->m_playbackData.looping = true;
        m_loopingSamples[H2EnumIndex(soundId)]->m_playbackData.channelType = ENVIRONMENT_SOUND_CHANNEL_TYPE;
        gpSoundManager->MemorySample(m_loopingSamples[H2EnumIndex(soundId)]);
        m_activeSoundMask ^= 1 << H2EnumIndex(m_activeSounds[soundSlot].soundId);
    }
}

void advManager::TeleportTo(
    hero* mapHero,
    i32 destinationX,
    i32 destinationY,
    b32,
    b32 skipMapChange
) {
    b32 savedShow;
    H2EnumStorage<TerrainType, i32> terrain;
    mapCell* cellOld;
    b32 heroWasMobilized;
    i32 unused [[maybe_unused]];
    mapCell* destinationCell;
    i32 fizzleTime [[maybe_unused]];
    town* occupiedTown;

    savedShow = bShowIt;
    if (skipMapChange == false) {
        SendMapChange(
            MAP_CHANGE_TELEPORT_HERO,
            mapHero->m_id,
            static_cast<u8>(destinationX),
            static_cast<u8>(destinationY),
            MAP_CHANGE_CURRENT_PLAYER,
            0,
            0
        );
    }

    destinationCell = GetCell(destinationX, destinationY);
    cellOld = GetCell(mapHero->m_x, mapHero->m_y);
    if (mapHero->m_locationType == (MAP_ACTION_TRIGGER(MAP_OBJECT_CASTLE))) {
        occupiedTown = gpGame->GetTown(mapHero->m_locationMetadata);
        occupiedTown->m_occupyingHeroId = INVALID_HERO;
    }

    heroWasMobilized = false;
    if (cellOld->m_flags & H2EnumIndex(MAP_CELL_HERO)) {
        cellOld->m_flags -= H2EnumIndex(MAP_CELL_HERO);
        heroWasMobilized = true;
    } else {
        gpGame->RestoreCell(
            mapHero->m_x,
            mapHero->m_y,
            mapHero->m_locationType,
            mapHero->m_locationMetadata,
            NULL,
            TELEPORT_RESTORE_MODE
        );
    }

    CompleteDraw(false);
    if (gbThisNetHumanPlayer[giCurPlayer] == false) {
        if ((gConfig.blackoutComputer == false
             && MapExtraPosAndAdjacentsSet(mapHero->m_x, mapHero->m_y, giCurWatchPlayerBit))
            || MapExtraPosAndAdjacentsSet(destinationX, destinationY, giCurWatchPlayerBit)) {
            bShowIt = true;
        } else {
            bShowIt = false;
        }
    }

    if (savedShow != false) {
        HideRoute(true, true, true);
    }

    if (bShowIt != false) {
        m_mapOriginX = destinationX - VIEW_CENTER_CELL;
        m_mapOriginY = destinationY - VIEW_CENTER_CELL;
        DelayMilli(TELEPORT_DELAY);
    }

    mapHero->m_x = destinationX;
    mapHero->m_y = destinationY;
    gpGame->SetVisibility(
        m_mapOriginX + VIEW_CENTER_CELL,
        m_mapOriginY + VIEW_CENTER_CELL,
        giCurPlayer,
        HERO_SCOUTING_VISIBILITY_RADIUS(*mapHero)
    );

    if (bShowIt != false) {
        destinationCell->m_flags |= H2EnumIndex(MAP_CELL_HERO);
        gpWindowManager->SaveFizzleSource(
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_SIZE,
            ADVENTURE_VIEW_SIZE
        );
        CompleteDraw(false);
        PollSound();
        fizzleTime = TELEPORT_FIZZLE_TIME;
        if (gbThisNetHumanPlayer[giCurPlayer] == false) {
            fizzleTime -= TELEPORT_REMOTE_FIZZLE_ADJUSTMENT;
        }
        gpWindowManager->FizzleForward(
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_SIZE,
            ADVENTURE_VIEW_SIZE,
            -1,
            NULL,
            NULL
        );
        PollSound();
    } else {
        mapHero->m_locationType = destinationCell->m_triggerType;
        mapHero->m_locationMetadata = destinationCell->m_objectMetadata;
        if (heroWasMobilized != false) {
            destinationCell->m_flags |= H2EnumIndex(MAP_CELL_HERO);
        } else {
            destinationCell->m_triggerType =
                (MAP_ACTION_TRIGGER(MAP_OBJECT_HERO_INTERACTION));
            destinationCell->m_objectMetadata = mapHero->m_id;
        }
        if (m_cursorType == HERO_TYPE_BOAT) {
            mapHero->m_eventFlags =
                HeroEventFlag(static_cast<i32>(mapHero->m_eventFlags) | H2EnumIndex(HERO_EVENT_EMBARKED));
        }
        m_cursorActive = false;
    }

    SetEnvironmentOrigin(
        m_mapOriginX + VIEW_CENTER_CELL,
        m_mapOriginY + VIEW_CENTER_CELL,
        true
    );
    terrain = CELL_TERRAIN(destinationCell);
    if (terrain != m_currentTerrain) {
        m_currentTerrain = terrain;
        gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
    }
    Reseed(0, 0);
    UpdateRadar(1, false);
    CompleteDraw(false);
    ForceNewHover();
}

void advManager::DimensionDoor(void) {
    hero* targetHero;
    heroWindow* window;
    i32 newX;
    i32 newY;
    mapCell* targetCell;

    window = new heroWindow(
        0,
        0,
        "dimdoor.bin"
    );
    if (window == NULL) {
        MemError();
    }
    gpWindowManager->DoDialog(window, DimensionDoorHandler, false);
    delete window;

    targetHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    if (gpWindowManager->m_dialogResult == TRAVEL_DIALOG_ACCEPT) {
        newX = m_mapOriginX + m_hoverCellX;
        newY = m_mapOriginY + m_hoverCellY;
        targetCell = GetCell(newX, newY);
        if ((targetHero->IsEmbarked() && CELL_TERRAIN(targetCell) != TERRAIN_WATER)
            || (!targetHero->IsEmbarked() && CELL_TERRAIN(targetCell) == TERRAIN_WATER)) {
            NormalDialog(
                localization::Tr("adventure.spell.dimension_door.failed"),
                OPTION_DIALOG_MESSAGE
            );
            UpdateRadar(1, false);
        } else {
            gpSoundManager->SwitchAmbientMusic(TRAVEL_MUSIC);
            TeleportTo(targetHero, newX, newY, false, false);
            gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
        }
        gpGame->GetHero(gpCurPlayer->m_currentHero)->UseSpell(SPELL_DIMENSION_DOOR);
    } else {
        UpdateRadar(1, false);
    }
}

MessageDispatchResult TownPortalHandler(tag_message& message) {
    tag_message choiceMessage;

    if (!gpSoundManager->MusicPlaying() && gpAdvManager->m_active == true) {
        gpSoundManager->SwitchAmbientMusic(
            giTerrainToMusicTrack[H2EnumIndex(gpAdvManager->m_currentTerrain)]
        );
    }

    if (message.type == MESSAGE_WIDGET) {
        switch (message.payload.widget.command) {
            case WIDGET_NOTIFY_DESELECT:
                switch (message.payload.widget.id) {
                    case TOWN_PORTAL_CANCEL:
                    case TOWN_PORTAL_CONFIRM:
                        choiceMessage.type = MESSAGE_WIDGET;
                        choiceMessage.payload.widget.id = TOWN_PORTAL_CHOICE_WIDGET;
                        choiceMessage.payload.widget.command = WIDGET_COMMAND_GET_SELECTION;
                        townPortalWin->BroadcastMessage(choiceMessage);
                        giTownPortalChoice = choiceMessage.payload.widget.data.value;
                        FINISH_DIALOG_MESSAGE(message);
                        return MESSAGE_DISPATCH_FORWARD;
                    default:
                        break;
                }
                break;
            default:
                break;
        }
    }

    return MESSAGE_DISPATCH_CONSUME;
}

void advManager::TownGate(SpellType spellId) {
    hero* targetHero;
    i32 dist;
    i32 townSlot;
    tag_message message;
    i32 i;
    i32 nearestDistance;

    nearestDistance = TOWN_PORTAL_DISTANCE_LIMIT;
    townSlot = INVALID_HERO;
    targetHero = gpGame->GetHero(gpCurPlayer->m_currentHero);

    if (gpCurPlayer->m_townCount == 0) {
        NormalDialog(
            localization::Tr("adventure.spell.town_gate.no_town"),
            OPTION_DIALOG_MESSAGE
        );
        return;
    }
    if (targetHero->IsEmbarked()) {
        NormalDialog(
            localization::Tr("adventure.spell.town_gate.land_only"),
            OPTION_DIALOG_MESSAGE
        );
        return;
    }

    if (spellId == SPELL_TOWN_PORTAL) {
        townPortalWin = new heroWindow(
            TOWN_PORTAL_WINDOW_X,
            TOWN_PORTAL_WINDOW_Y,
            "townport.bin"
        );
        sprintf(
            gText,
            localization::Tr("adventure.spell.town_portal.prompt")
        );
        SET_WIDGET_MESSAGE(message, WIDGET_COMMAND_SET_TEXT, TOWN_PORTAL_TITLE_WIDGET);
        message.payload.widget.data.text = gText;
        townPortalWin->BroadcastMessage(message);

        for (i = 0; i < gpCurPlayer->m_townCount; ++i) {
            sprintf(gText, gpGame->m_castleRecs[gpCurPlayer->m_townIds[i]].m_name);
            SET_WIDGET_MESSAGE(
                message,
                WIDGET_COMMAND_APPEND_ITEM,
                TOWN_PORTAL_CHOICE_WIDGET
            );
            message.payload.widget.data.text = gText;
            townPortalWin->BroadcastMessage(message);
        }
        message.payload.widget.command = WIDGET_COMMAND_SET_SELECTION;
        message.payload.widget.data.text = NULL;
        townPortalWin->BroadcastMessage(message);
        gpWindowManager->DoDialog(townPortalWin, TownPortalHandler, false);
        townSlot = giTownPortalChoice;
        delete townPortalWin;
        if (gpWindowManager->m_dialogResult == TOWN_PORTAL_CANCEL) {
            return;
        }
    } else {
        for (i = 0; i < gpCurPlayer->m_townCount; ++i) {
            dist = MANHATTAN_LENGTH(
                gpGame->m_castleRecs[gpCurPlayer->m_townIds[i]].m_x - targetHero->m_x,
                gpGame->m_castleRecs[gpCurPlayer->m_townIds[i]].m_y - targetHero->m_y
            );
            if (dist < nearestDistance) {
                nearestDistance = dist;
                townSlot = i;
            }
        }
    }

    if (gpGame->m_castleRecs[gpCurPlayer->m_townIds[townSlot]].m_occupyingHeroId
        != INVALID_HERO) {
        NormalDialog(
            localization::Tr("adventure.spell.town_gate.occupied"),
            OPTION_DIALOG_MESSAGE
        );
        return;
    }

    gpSoundManager->SwitchAmbientMusic(TRAVEL_MUSIC);
    TeleportTo(
        targetHero,
        gpGame->m_castleRecs[gpCurPlayer->m_townIds[townSlot]].m_x,
        gpGame->m_castleRecs[gpCurPlayer->m_townIds[townSlot]].m_y,
        false,
        false
    );
    targetHero->UseSpell(spellId);
    gpGame->m_castleRecs[gpCurPlayer->m_townIds[townSlot]].m_occupyingHeroId =
        targetHero->m_id;
    gpGame->m_castleRecs[gpCurPlayer->m_townIds[townSlot]].GiveSpells(NULL);
    targetHero->m_locationType = MAP_ACTION_TRIGGER(MAP_OBJECT_CASTLE);
    targetHero->m_locationMetadata = gpCurPlayer->m_townIds[townSlot];
    gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
}

void advManager::SummonBoat(void) {
    i32 placeX;
    hero* summonHero;
    mapCell* destinationCell;
    b32 foundWaterCell;
    i32 boatIndex;
    i32 iDirection;
    i32 placeY;
    b32 foundBoat;
    i32 heroSlot;
    boatRecord* boatRec;
    mapCell* fromCell [[maybe_unused]];
    i32 clipWidth;
    i32 clipX;
    i32 clipY;
    i32 clipHeight;

    summonHero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    foundWaterCell = false;
    foundBoat = false;
    destinationCell =
        GetCell(m_mapOriginX + VIEW_CENTER_CELL, m_mapOriginY + VIEW_CENTER_CELL);
    if (CELL_TERRAIN(destinationCell) == TERRAIN_WATER) {
        goto summon_done;
    }

    for (iDirection = 0; iDirection < H2EnumIndex(MAP_DIRECTION_COUNT); ++iDirection) {
        placeX = m_mapOriginX + VIEW_CENTER_CELL + normalDirTable[iDirection].x;
        placeY = m_mapOriginY + VIEW_CENTER_CELL + normalDirTable[iDirection].y;
        if (placeX < 0 || placeX >= MAP_WIDTH || placeY < 0
            || placeY >= MAP_HEIGHT) {
            continue;
        }

        destinationCell = GetCell(placeX, placeY);
        if (destinationCell->m_objectIndex == MAPCELL_SPRITE_NONE
            && destinationCell->m_triggerType == MAP_OBJECT_NONE
            && CELL_TERRAIN(destinationCell) == TERRAIN_WATER) {
            foundWaterCell = true;
            break;
        }
    }

    if (foundWaterCell) {
        heroSlot = gpCurPlayer->m_currentHero;
        for (boatIndex = 0; boatIndex < GAME_BOAT_COUNT; ++boatIndex) {
            if (gpGame->m_boatSlots[boatIndex] != -1
                && gpGame->m_boats[boatIndex].heroId
                       == (heroSlot | BOAT_VACATED_FLAG)) {
                foundBoat = true;
                break;
            }
        }

        if (!foundBoat) {
            for (boatIndex = 0; boatIndex < GAME_BOAT_COUNT; ++boatIndex) {
                if (gpGame->m_boatSlots[boatIndex] != -1
                    && (gpGame->m_boats[boatIndex].heroId & BOAT_VACATED_FLAG)
                    && gpGame->m_boats[boatIndex].owner == giCurPlayer
                    && MANHATTAN_LENGTH(
                           gpGame->m_boats[boatIndex].x - summonHero->m_x,
                           gpGame->m_boats[boatIndex].y - summonHero->m_y
                       ) > SUMMON_MIN_DISTANCE) {
                    foundBoat = true;
                    break;
                }
            }
        }

        if (foundBoat) {
            boatRec = &gpGame->m_boats[boatIndex];
            fromCell = GetCell(boatRec->x, boatRec->y);
            gpGame->RestoreCell(
                boatRec->x,
                boatRec->y,
                boatRec->savedTriggerType,
                boatRec->savedEventData,
                NULL,
                SUMMON_RESTORE_MODE
            );

            if (boatRec->x >= m_mapOriginX && boatRec->x < m_mapOriginX + VIEW_CELL_COUNT
                && boatRec->y >= m_mapOriginY && boatRec->y < m_mapOriginY + VIEW_CELL_COUNT) {
                clipX = (boatRec->x - m_mapOriginX) * CELL_PIXELS - SUMMON_FIZZLE_OFFSET;
                if (clipX < ADVENTURE_VIEW_BORDER) {
                    clipX = ADVENTURE_VIEW_BORDER;
                }
                clipY = (boatRec->y - m_mapOriginY) * CELL_PIXELS - SUMMON_FIZZLE_OFFSET;
                if (clipY < ADVENTURE_VIEW_BORDER) {
                    clipY = ADVENTURE_VIEW_BORDER;
                }

                clipWidth = SUMMON_FIZZLE_WIDTH;
                clipHeight = SUMMON_FIZZLE_HEIGHT;
                if (clipX + clipWidth >= ADVENTURE_VIEW_END) {
                    clipWidth = ADVENTURE_VIEW_END - clipX;
                }
                if (clipY + clipHeight >= ADVENTURE_VIEW_END) {
                    clipHeight = ADVENTURE_VIEW_END - clipY;
                }
                gpWindowManager
                    ->SaveFizzleSource(clipX, clipY, clipWidth, clipHeight);
                CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
                gpWindowManager->FizzleForward(
                    clipX,
                    clipY,
                    clipWidth,
                    clipHeight,
                    -1,
                    NULL,
                    NULL
                );
            }

            boatRec->x = static_cast<i8>(
                m_mapOriginX + VIEW_CENTER_CELL + normalDirTable[iDirection].x
            );
            boatRec->y = static_cast<i8>(
                m_mapOriginY + VIEW_CENTER_CELL + normalDirTable[iDirection].y
            );
            boatRec->savedTriggerType = destinationCell->m_triggerType;
            boatRec->savedEventData = static_cast<u8>(destinationCell->m_objectMetadata);
            destinationCell->m_triggerType = SUMMON_BOAT_TRIGGER;
            destinationCell->m_objectMetadata = boatIndex;

            gpWindowManager->SaveFizzleSource(
                SUMMON_TARGET_X,
                SUMMON_TARGET_Y,
                SUMMON_TARGET_WIDTH,
                SUMMON_TARGET_HEIGHT
            );
            CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
            gpWindowManager->FizzleForward(
                SUMMON_TARGET_X,
                SUMMON_TARGET_Y,
                SUMMON_TARGET_WIDTH,
                SUMMON_TARGET_HEIGHT,
                -1,
                NULL,
                NULL
            );
        }
    }

summon_done:
    UpdateScreen(false, false);
    Reseed(0, 0);
    if (!foundBoat) {
        NormalDialog(
            localization::Tr("adventure.spell.summon_boat.failed")
            ,
            OPTION_DIALOG_MESSAGE
        );
    }
}

void advManager::ShowRoute(b32 redraw, b32, b32 updateButton) {
    hero* hero;
    i32 nPath;
    b32 reachable;
    mapCell* nextTile;
    i32 frame;
    i32 cost;
    i32 fromDirection;
    i32 remain;
    i32 mapX;
    i32 index;
    i32 mapY;
    mapCell* thisTile;
    i32 direction;
    H2EnumStorage<TerrainType, i32> terr;
    BaseWidgetCommand buttonFrame;

    reachable = false;
    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }

    if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        HideRoute(redraw, false, true);
        return;
    }

    hero = gpGame->GetHero(gpCurPlayer->m_currentHero);
    if (hero->m_destinationX == HERO_DESTINATION_NONE) {
        HideRoute(redraw, true, true);
        return;
    }

    nPath = gpSearchArray->BuildPath(
        hero->m_x,
        hero->m_y,
        hero->m_destinationX,
        hero->m_destinationY,
        ROUTE_PATH_COST_LIMIT
    );
    if (gpSearchArray->m_pathLength > 0 && nPath > 0) {
        memset(m_routeMap, 0, MAP_WIDTH * MAP_HEIGHT * sizeof(*m_routeMap));
        m_routeShown = true;
        remain = hero->m_remainingMobility;
        mapX = hero->m_x;
        mapY = hero->m_y;

        for (index = gpSearchArray->m_pathLength - 1; index >= 0; --index) {
            direction = gpSearchArray->m_storage.directions[index];
            thisTile = GetCell(mapX, mapY);
            mapX += normalDirTable[direction].x;
            mapY += normalDirTable[direction].y;
            nextTile = GetCell(mapX, mapY);
            terr = CELL_TERRAIN(thisTile);
            cost = CalcTerrainCost(
                CELL_TERRAIN(nextTile),
                direction & 1,
                ROUTE_TERRAIN_COST_INFINITY,
                H2EnumIndex(hero->m_secondarySkills[H2EnumIndex(HERO_SKILL_PATHFINDING)]),
                thisTile->m_isRoad,
                nextTile->m_isRoad
            );
            remain -= CalcTerrainCost(
                terr,
                direction & 1,
                remain,
                H2EnumIndex(hero->m_secondarySkills[H2EnumIndex(HERO_SKILL_PATHFINDING)]),
                thisTile->m_isRoad,
                nextTile->m_isRoad
            );

            if (direction & 1) {
                if (cost == ROUTE_DIAGONAL_COST_0) {
                    frame = ROUTE_FRAME_COST_0;
                } else if (cost == ROUTE_DIAGONAL_COST_1) {
                    frame = ROUTE_FRAME_COST_1;
                } else if (cost == ROUTE_DIAGONAL_COST_2) {
                    frame = ROUTE_FRAME_COST_2;
                } else if (cost == ROUTE_DIAGONAL_COST_3) {
                    frame = ROUTE_FRAME_COST_3;
                } else if (cost == ROUTE_DIAGONAL_COST_4) {
                    frame = ROUTE_FRAME_COST_4;
                } else if (cost == ROUTE_DIAGONAL_COST_5) {
                    frame = ROUTE_FRAME_COST_5;
                } else {
                    frame = ROUTE_FRAME_COST_1;
                }
            } else {
                if (cost == ROUTE_STRAIGHT_COST_0) {
                    frame = ROUTE_FRAME_COST_0;
                } else if (cost == ROUTE_STRAIGHT_COST_1) {
                    frame = ROUTE_FRAME_COST_1;
                } else if (cost == ROUTE_STRAIGHT_COST_2) {
                    frame = ROUTE_FRAME_COST_2;
                } else if (cost == ROUTE_STRAIGHT_COST_3) {
                    frame = ROUTE_FRAME_COST_3;
                } else if (cost == ROUTE_STRAIGHT_COST_4) {
                    frame = ROUTE_FRAME_COST_4;
                } else if (cost == ROUTE_STRAIGHT_COST_5) {
                    frame = ROUTE_FRAME_COST_5;
                } else {
                    frame = ROUTE_FRAME_COST_1;
                }
            }

            if (index == 0) {
                m_routeMap[mapX + mapY * MAP_WIDTH] = 1;
            } else {
                fromDirection = gpSearchArray->m_storage.directions[index - 1];
                m_routeMap[mapX + mapY * MAP_WIDTH] = static_cast<u16>(
                    frame * ROUTE_ARROW_FRAME_STRIDE + gbArrow[fromDirection][direction]
                    + ROUTE_ARROW_FRAME_OFFSET
                );
            }

            if (remain < 0) {
                m_routeMap[mapX + mapY * MAP_WIDTH] += ROUTE_BEYOND_MOBILITY_FLAG;
            } else {
                reachable = true;
            }
        }

        if (updateButton) {
            buttonFrame = reachable ? WIDGET_COMMAND_CLEAR_FLAGS : WIDGET_COMMAND_SET_FLAGS;
            gpWindowManager->BroadcastMessage(
                MESSAGE_WIDGET,
                buttonFrame,
                PANEL_CONTINUE_ROUTE,
                H2EnumIndex(WIDGET_FLAG_UPDATE | WIDGET_FLAG_DIMMED)
            );
        }
    } else {
        HideRoute(redraw, true, true);
    }

    if (redraw) {
        CompleteDraw(false);
        UpdateScreen(false, false);
    }
}

void advManager::HideRoute(b32 redraw, b32 clearDestination, b32 updateButton) {
    hero* currentHero;

    if (!gbThisNetHumanPlayer[giCurPlayer] && (!giDebugLevel || !giShowComputerRoute)) {
        return;
    }

    if (updateButton) {
        gpWindowManager->BroadcastMessage(
            MESSAGE_WIDGET,
            WIDGET_COMMAND_SET_FLAGS,
            PANEL_CONTINUE_ROUTE,
            H2EnumIndex(WIDGET_FLAG_UPDATE | WIDGET_FLAG_DIMMED)
        );
    }

    if (clearDestination && gpCurPlayer->m_currentHero != INVALID_HERO) {
        currentHero = &gpGame->m_heroRecs[gpCurPlayer->m_currentHero];
        currentHero->m_destinationX = HERO_DESTINATION_NONE;
        currentHero->m_destinationY = HERO_DESTINATION_NONE;
    }

    if (!m_routeShown) {
        return;
    }

    m_routeShown = false;
    if (redraw) {
        CompleteDraw(false);
        UpdateScreen(false, false);
    }
}

void advManager::CheckDimHero(void) {
    if (!gbThisNetHumanPlayer[giCurPlayer] || gpCurPlayer->CurrentHero() == INVALID_HERO) {
        return;
    }
    if (!gpGame->IsMobile(gpCurPlayer->CurrentHero())) {
        ShowRoute(true, false, false);
        UpdateHeroLocators(true, true);
        gpAdvManager->CheckDimNextHeroBut();
    }
}

void advManager::CheckDimNextHeroBut(void) {
    BaseWidgetCommand frame;
    frame = gbThisNetHumanPlayer[giCurPlayer] && gpCurPlayer->HasMobileHero()
        ? WIDGET_COMMAND_CLEAR_FLAGS
        : WIDGET_COMMAND_SET_FLAGS;
    gpWindowManager->BroadcastMessage(
        MESSAGE_WIDGET,
        frame,
        PANEL_NEXT_HERO,
        H2EnumIndex(WIDGET_FLAG_UPDATE | WIDGET_FLAG_DIMMED)
    );
}

void advManager::SeedTo(i32 targetX, i32 targetY) {
    hero* currentHero;

    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }
    if (gpCurPlayer->m_currentHero == INVALID_HERO) {
        return;
    }

    currentHero = &gpGame->m_heroRecs[gpCurPlayer->m_currentHero];
    if (!giSeedingValid) {
        gpSearchArray->SeedPosition(
            currentHero->m_x,
            currentHero->m_y,
            m_cursorDirection,
            ROUTE_PATH_COST_LIMIT,
            m_cursorType == HERO_TYPE_BOAT,
            false,
            currentHero->m_remainingMobility,
            H2EnumIndex(currentHero->m_secondarySkills[H2EnumIndex(HERO_SKILL_PATHFINDING)]),
            targetX,
            targetY,
            false,
            true
        );
    } else if (!giFullySeeded) {
        gpSearchArray->SeedPosition(
            currentHero->m_x,
            currentHero->m_y,
            m_cursorDirection,
            ROUTE_PATH_COST_LIMIT,
            m_cursorType == HERO_TYPE_BOAT,
            false,
            currentHero->m_remainingMobility,
            H2EnumIndex(currentHero->m_secondarySkills[H2EnumIndex(HERO_SKILL_PATHFINDING)]),
            targetX,
            targetY,
            true,
            true
        );
    }
}

void advManager::ForceNewHover(void) {
    i32 x;
    i32 y;

    if (!gbThisNetHumanPlayer[giCurPlayer]) {
        return;
    }
    gpMouseManager->MouseCoords(x, y);
    m_hoverCellX = CURSOR_INVALID_POSITION;
    ProcessHover(x, y);
}

void advManager::ScreenScroll(MapDirection direction, b32 updatePointer) {
    i32 xOrigin;
    i32 yOrigin;

    xOrigin = m_mapOriginX;
    yOrigin = m_mapOriginY;
    gLastScrollTime = KBTickCount();

    switch (direction) {
        case MAP_DIRECTION_NORTH:
            --yOrigin;
            break;
        case MAP_DIRECTION_NORTH_EAST:
            ++xOrigin;
            --yOrigin;
            break;
        case MAP_DIRECTION_EAST:
            ++xOrigin;
            break;
        case MAP_DIRECTION_SOUTH_EAST:
            ++xOrigin;
            ++yOrigin;
            break;
        case MAP_DIRECTION_SOUTH:
            ++yOrigin;
            break;
        case MAP_DIRECTION_SOUTH_WEST:
            --xOrigin;
            ++yOrigin;
            break;
        case MAP_DIRECTION_WEST:
            --xOrigin;
            break;
        case MAP_DIRECTION_NORTH_WEST:
            --xOrigin;
            --yOrigin;
            break;
    }

    if (updatePointer) {
        gpMouseManager->SetPointer(H2EnumIndex(direction) + H2EnumIndex(ADVENTURE_POINTER_SCROLL_FIRST));
    }

    if (xOrigin < SCROLL_MIN_ORIGIN) {
        xOrigin = SCROLL_MIN_ORIGIN;
    }
    if (xOrigin > MAP_WIDTH - VIEW_EDGE_MARGIN) {
        xOrigin = MAP_WIDTH - VIEW_EDGE_MARGIN;
    }
    if (yOrigin < SCROLL_MIN_ORIGIN) {
        yOrigin = SCROLL_MIN_ORIGIN;
    }
    if (yOrigin > MAP_HEIGHT - VIEW_EDGE_MARGIN) {
        yOrigin = MAP_HEIGHT - VIEW_EDGE_MARGIN;
    }

    if (xOrigin != m_mapOriginX || yOrigin != m_mapOriginY) {
        DemobilizeCurrHero();
        m_mapOriginX = xOrigin;
        m_mapOriginY = yOrigin;
        UpdateRadar(1, false);
        CompleteDraw(false);
        UpdateScreen(false, false);
    }
}

void advManager::CheckScreenScroll(void) {
    i32 mouseX;
    i32 mouseY;
    i32 oldMapX;
    i32 oldMapY;

    if (KBTickCount() - gLastScrollTime > SCROLL_TICK_INTERVAL) {
        gLastScrollTime = KBTickCount();
        oldMapX = m_mapOriginX;
        oldMapY = m_mapOriginY;
        gpMouseManager->MouseCoords(mouseX, mouseY);

        if (mouseX >= 0 && mouseX < LOGICAL_SCREEN_WIDTH && mouseY >= 0 && mouseY < LOGICAL_SCREEN_HEIGHT) {
            if (mouseX < SCROLL_BORDER) {
                if (mouseY < SCROLL_BORDER) {
                    ScreenScroll(MAP_DIRECTION_NORTH_WEST, true);
                } else if (mouseY > H2EnumIndex(LOGICAL_SCREEN_HEIGHT) - SCROLL_BORDER) {
                    ScreenScroll(MAP_DIRECTION_SOUTH_WEST, true);
                } else {
                    ScreenScroll(MAP_DIRECTION_WEST, true);
                }
            } else if (mouseX > H2EnumIndex(LOGICAL_SCREEN_WIDTH) - SCROLL_BORDER - 1) {
                if (mouseY < SCROLL_BORDER) {
                    ScreenScroll(MAP_DIRECTION_NORTH_EAST, true);
                } else if (mouseY > H2EnumIndex(LOGICAL_SCREEN_HEIGHT) - SCROLL_BORDER) {
                    ScreenScroll(MAP_DIRECTION_SOUTH_EAST, true);
                } else {
                    ScreenScroll(MAP_DIRECTION_EAST, true);
                }
            } else if (mouseY < SCROLL_BORDER) {
                ScreenScroll(MAP_DIRECTION_NORTH, true);
            } else if (mouseY > H2EnumIndex(LOGICAL_SCREEN_HEIGHT) - SCROLL_BORDER) {
                ScreenScroll(MAP_DIRECTION_SOUTH, true);
            }
        }

        if (gpMouseManager->m_cursorFrame >= ADVENTURE_POINTER_SCROLL_FIRST
            && gpMouseManager->m_cursorFrame < ADVENTURE_POINTER_SCROLL_END
            && oldMapX == m_mapOriginX && oldMapY == m_mapOriginY) {
            gpMouseManager->SetPointer(ADVENTURE_POINTER_DEFAULT);
        }
    }
}

b32 advManager::MouseInScrollZone(void) {
    i32 x;
    i32 y;

    gpMouseManager->MouseCoords(x, y);
    if (x >= 0 && x < LOGICAL_SCREEN_WIDTH && y >= 0 && y < LOGICAL_SCREEN_HEIGHT) {
        if (x < SCROLL_BORDER || x > H2EnumIndex(LOGICAL_SCREEN_WIDTH) - SCROLL_BORDER - 1 || y < SCROLL_BORDER
            || y > H2EnumIndex(LOGICAL_SCREEN_HEIGHT) - SCROLL_BORDER) {
            return true;
        }
    }
    return false;
}

void advManager::SetInitialMapOrigin(void) {
    game* gameState [[maybe_unused]];
    town* currentTown;
    playerData* initialPlayer;
    hero* initialHero;
    town* initialTown;

    gpWindowManager->BroadcastMessage(
        MESSAGE_WIDGET,
        WIDGET_COMMAND_SET_FLAGS,
        PANEL_CONTINUE_ROUTE,
        H2EnumIndex(WIDGET_FLAG_UPDATE | WIDGET_FLAG_DIMMED)
    );
    m_hoverCellY = 0;
    m_hoverCellX = 0;
    m_cursorActive = false;
    gbHeroMoving = false;

    if (gbThisNetHumanPlayer[giCurPlayer] && gpCurPlayer->m_currentTown != TOWN_ID_NONE) {
        currentTown = &gpGame->m_castleRecs[gpCurPlayer->m_currentTown];
        m_mapOriginX = currentTown->m_x - VIEW_CENTER_CELL;
        m_mapOriginY = currentTown->m_y - VIEW_CENTER_CELL;
    } else if (gbThisNetHumanPlayer[giCurPlayer] && gpCurPlayer->m_currentHero != INVALID_HERO) {
        MobilizeCurrHero(false);
    } else {
        if (gbThisNetHumanPlayer[giCurPlayer]) {
            initialPlayer = gpCurPlayer;
        } else {
            initialPlayer = &gpGame->m_players[giThisGamePos];
        }

        if (initialPlayer->m_heroCount > 0) {
            initialHero = &gpGame->m_heroRecs[initialPlayer->m_heroIds[0]];
            m_mapOriginX = initialHero->m_x - VIEW_CENTER_CELL;
            m_mapOriginY = initialHero->m_y - VIEW_CENTER_CELL;
        } else if (initialPlayer->m_townCount > 0) {
            initialTown = &gpGame->m_castleRecs[initialPlayer->m_townIds[0]];
            m_mapOriginX = initialTown->m_x - VIEW_CENTER_CELL;
            m_mapOriginY = initialTown->m_y - VIEW_CENTER_CELL;
        } else {
            m_mapOriginX = 0;
            m_mapOriginY = 0;
        }
    }

    m_currentTerrain =
        CELL_TERRAIN(GetCell(m_mapOriginX + VIEW_CENTER_CELL, m_mapOriginY + VIEW_CENTER_CELL));
    gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
    SetEnvironmentOrigin(m_mapOriginX + VIEW_CENTER_CELL, m_mapOriginY + VIEW_CENTER_CELL, true);
    Reseed(0, 0);
    CheckDimNextHeroBut();
}

void advManager::LoadRemote(void) {
    if (gbThisNetHumanPlayer[giCurPlayer]) {
        gpMouseManager->SetPointer(
            "advmice.mse",
            ADVENTURE_POINTER_DEFAULT,
            MOUSE_AUTO_CURSOR_TYPE
        );
    }

    gpGame->LoadGame(gConfig.rmtRCName, false, true);
    if ((gpGame->m_day != 1 || (gpGame->m_week == 1 && gpGame->m_month == 1)) && gbRemoteOn
        && gbThisNetHumanPlayer[giCurPlayer]) {
        gbSoundEnabled = 1;
        gpSoundManager->SwitchAmbientMusic(WAIT_AMBIENT_MUSIC);
        gbSoundEnabled = 0;
        giForceSwitchMusic = KBTickCount();
    }

    if (gpGame->m_playerDead[giCurPlayer]) {
        ComputeAdvNetControl();
    }

    if (gbThisNetHumanPlayer[giCurPlayer]) {
        gpGame->CancelComputerScreen();
        gbThisNetGotAdventureControl = true;
        gbSoundEnabled = 0;
    }

    gpGame->DoNewTurn();
    UpdateHeroLocators(true, true);
    UpdateTownLocators(true, true);
    UpdateRadar(1, false);
    UpdBottomView(true, true, true);
    gpAdvManager->ForceNewHover();
    SendMapChange(MAP_CHANGE_MY_TURN, 0, 0, 0, MAP_CHANGE_CURRENT_PLAYER, 0, 0);
    gbSoundEnabled = 1;

    if (gpGame->m_cheated) {
        static b32 cheatWarned = false;
        if (!cheatWarned) {
            cheatWarned = true;
            sprintf(
                gText,
                localization::Tr("game.cheats_in_use")
            );
            NormalDialog(gText, NORMAL_DIALOG_INFO);
        }
    }
    if (giDebugLevel > 0) {
        static b32 debugWarned = false;
        if (!debugWarned) {
            debugWarned = true;
            sprintf(
                gText,
                "Someone has their debug level set!\n"
            );
            NormalDialog(gText, NORMAL_DIALOG_INFO);
        }
    }
}

char* advManager::CheckHandleNet(void) {
    RemoteMessage* receivedPacket;
    b32 remotePlayerExited;
    SPlayerExit exitInfo;

    receivedPacket = reinterpret_cast<RemoteMessage*>(GetRemoteData(ADVMGR_REMOTE_DATA_REQUEST));
    if (receivedPacket
        && (receivedPacket->type == REMOTE_MESSAGE_RELIABLE
            || receivedPacket->type == REMOTE_MESSAGE_UNRELIABLE)) {
        switch (receivedPacket->command) {
            case REMOTE_COMMAND_SAVE_GAME:
                remotePlayerExited = ADVMGR_REMOTE_PAYLOAD(receivedPacket)->save.playerExited;
                if (!gpGame->ReceiveSaveGame(
                        ADVMGR_REMOTE_PAYLOAD(receivedPacket)->save.dataSize,
                        ADVMGR_REMOTE_PAYLOAD(receivedPacket)->save.crc,
                        ADVMGR_REMOTE_PAYLOAD(receivedPacket)->save.wireCrc,
                        receivedPacket->sender
                    )) {
                    ShutDown(NULL);
                }
                if (remotePlayerExited) {
                    exitInfo.netPosition = receivedPacket->sender;
                    exitInfo.gamePosition = static_cast<i8>(NetPosToGamePos(receivedPacket->sender));
                    exitInfo.updateNetworkControl = false;
                    exitInfo.eliminated = true;
                    exitInfo.hostReported = true;
                    exitInfo.timedOut = true;
                    ReceiveRemotePlayerExit(exitInfo);
                }
                LoadRemote();
                break;

            case REMOTE_COMMAND_POP_NET_BOX:
                PopNetBox(ADVMGR_REMOTE_PAYLOAD(receivedPacket)->bytes, receivedPacket->sender);
                break;

            case REMOTE_COMMAND_COMBAT:
                if (gbInCombat) {
                    return reinterpret_cast<char*>(receivedPacket);
                } else {
                    DoNetCombat(reinterpret_cast<char*>(receivedPacket));
                }
                break;

            case REMOTE_COMMAND_PLAYER_EXIT:
                LogStr("Receive Remote Player Exit");
                ReceiveRemotePlayerExit(ADVMGR_REMOTE_PAYLOAD(receivedPacket)->playerExit);
                break;

            case REMOTE_COMMAND_HOST_PLAYER_EXIT:
                LogStr("Host Reports Player Exit");
                ReceiveHostReportsPlayerExit(
                    receivedPacket->sender,
                    ADVMGR_REMOTE_PAYLOAD(receivedPacket)->playerExit,
                    false
                );
                break;

            case REMOTE_COMMAND_GROUP_MAP_CHANGE:
                ProcessIncomingGroupMapChange(ADVMGR_REMOTE_PAYLOAD(receivedPacket)->bytes);
                break;

            default:
                return reinterpret_cast<char*>(receivedPacket);
        }
    }
    return NULL;
}

MessageDispatchResult
advManager::CheckHandleNetPlayerWait(struct tag_message& message, b32 doMain) {
    if (message.type == MESSAGE_MOUSE_MOVE) {
        gpMouseManager->Main(message);
    }

    CheckDoMain(true, doMain);
    if (message.type == MESSAGE_KEY_DOWN) {
        switch (message.payload.keyboard.keyCode) {
            case H2EnumIndex(INPUT_SCAN_F2):
                PopNetBox(NULL, -1);
                break;

            case H2EnumIndex(INPUT_SCAN_Q):
                if ((H2EnumIndex((message.payload.keyboard.modifiers) & (MESSAGE_MODIFIER_CONTROL_KEYS)))) {
                    message.type = MESSAGE_EXECUTIVE;
                    message.payload.executive.command = EXECUTIVE_COMMAND_TERMINATE_LOOP;
                    return MESSAGE_DISPATCH_FORWARD;
                }


            default:
                break;
        }
    }

    UpdBottomView(false, true, true);
    return MESSAGE_DISPATCH_CONTINUE;
}

void advManager::TrimLoopingSounds(i32 maxSamples) {
    if (giHighMemBuffer > 0) {
        maxSamples += giHighMemBuffer / HIGH_MEMORY_BUFFER_DIVISOR;
    }

    if (MAP_WIDTH != MAP_DIMENSION_XLARGE) {
        ++maxSamples;
    }

    if (maxSamples >= H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT)) {
        return;
    }

    i32 loaded = 0;
    char keep[H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT)];
    memset(keep, 0, sizeof(keep));

    i32 i;
    for (i = 0; i < ADVMGR_ACTIVE_SOUND_COUNT; ++i) {
        if (m_activeSounds[i].soundId >= ADVMGR_SOUND_BUOY
            && m_activeSounds[i].soundId < ADVMGR_ENVIRONMENT_SOUND_COUNT) {
            ++keep[H2EnumIndex(m_activeSounds[i].soundId)];
        }
    }

    for (i = 0; i < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++i) {
        if (keep[i] != 0) {
            ++loaded;
        }
    }

    if (loaded < maxSamples) {
        for (i = 0; i < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++i) {
            if (keep[i] == 0 && m_loopingSamples[i] != NULL) {
                ++keep[i];
                ++loaded;
                if (loaded >= maxSamples)
                    goto disposeSamples;
            }
        }
    }

disposeSamples:
    for (i = 0; i < H2EnumIndex(ADVMGR_ENVIRONMENT_SOUND_COUNT); ++i) {
        if (m_loopingSamples[i] != NULL && keep[i] == 0) {
            gpResourceManager->Dispose(m_loopingSamples[i]);
            m_loopingSamples[i] = NULL;
        }
    }
}

void advManager::DisableButtons(void) {
    if (gpAdvManager->m_active != true) {
        return;
    }
    tag_message message;
    SET_ADVENTURE_BUTTON_FLAGS(message, m_adventureWindow, WIDGET_COMMAND_CLEAR_FLAGS);
}

void advManager::EnableButtons(void) {
    if (gpAdvManager->m_active != true) {
        return;
    }
    tag_message message;
    SET_ADVENTURE_BUTTON_FLAGS(message, m_adventureWindow, WIDGET_COMMAND_SET_FLAGS);
}

void advManager::SaveAdventureBorder(void) {

    if (m_adventureBorder != NULL) {
        return;
    }

    m_adventureBorder = static_cast<u8*>(H2_ALLOC(BORDER_BUFFER_SIZE));
    u8* savedPixels = m_adventureBorder;
    u8* screen = gpWindowManager->m_screen->m_pixels;
    i32 row;
    for (row = 0; row < BORDER_EDGE_SIZE; ++row) {
        memcpy(savedPixels, screen, ADVENTURE_VIEWPORT_EXTENT);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += ADVENTURE_VIEWPORT_EXTENT;
    }
    for (row = BORDER_EDGE_SIZE; row < BORDER_MIDDLE_END; ++row) {
        memcpy(savedPixels, screen, BORDER_SIDE_BYTES);
        memcpy(savedPixels + BORDER_SIDE_BYTES, screen + BORDER_MIDDLE_END, BORDER_SIDE_BYTES);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += BORDER_SAVED_SIDE_BYTES;
    }
    for (row = BORDER_MIDDLE_END; row < LOGICAL_SCREEN_HEIGHT; ++row) {
        memcpy(savedPixels, screen, ADVENTURE_VIEWPORT_EXTENT);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += ADVENTURE_VIEWPORT_EXTENT;
    }
}

void advManager::DrawAdventureBorder(void) {
    u8* savedPixels;
    u8* screen;
    i32 row;

    if (m_adventureBorder == NULL) {
        return;
    }
    if (gbNoBorder != false) {
        return;
    }


    screen = gpWindowManager->m_screen->m_pixels;
    savedPixels = m_adventureBorder;
    for (row = 0; row < BORDER_EDGE_SIZE; ++row) {
        memcpy(screen, savedPixels, ADVENTURE_VIEWPORT_EXTENT);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += ADVENTURE_VIEWPORT_EXTENT;
    }
    for (row = BORDER_EDGE_SIZE; row < BORDER_MIDDLE_END; ++row) {
        memcpy(screen, savedPixels, BORDER_SIDE_BYTES);
        memcpy(screen + BORDER_MIDDLE_END, savedPixels + BORDER_SIDE_BYTES, BORDER_SIDE_BYTES);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += BORDER_SAVED_SIDE_BYTES;
    }
    for (row = BORDER_MIDDLE_END; row < LOGICAL_SCREEN_HEIGHT; ++row) {
        memcpy(screen, savedPixels, ADVENTURE_VIEWPORT_EXTENT);
        screen += LOGICAL_SCREEN_WIDTH;
        savedPixels += ADVENTURE_VIEWPORT_EXTENT;
    }
}

b32 advManager::FindAdjacentMonster(
    i32 originX,
    i32 originY,
    i32* monsterX,
    i32* monsterY,
    i32 excludedX,
    i32 excludedY
) {
    s_adjacentMonsterEndX = originX + ADJACENT_MONSTER_END_OFFSET;
    s_adjacentMonsterEndY = originY + ADJACENT_MONSTER_END_OFFSET;

    if (originX > 0 && originY > 0 && originX < MAP_WIDTH - 1 && originY < MAP_HEIGHT - 1) {
        for (s_adjacentMonsterX = originX - ADJACENT_MONSTER_RADIUS;
             s_adjacentMonsterX < s_adjacentMonsterEndX;
             ++s_adjacentMonsterX) {
            for (s_adjacentMonsterY = originY - ADJACENT_MONSTER_RADIUS;
                 s_adjacentMonsterY < s_adjacentMonsterEndY;
                 ++s_adjacentMonsterY) {
                if (m_mapData->GetCell(s_adjacentMonsterX, s_adjacentMonsterY)->m_triggerType
                    == (MAP_ACTION_TRIGGER(MAP_OBJECT_MONSTER))) {
                    if (s_adjacentMonsterY < originY) {
                        if ((GetCell(originX, originY)->m_objectIndex == MAPCELL_SPRITE_NONE
                             || GetCell(originX, originY)->m_objectTileset == TILESET_DUMMY
                             || (GetCell(originX, originY)->m_flags
                                 & H2EnumIndex(MAP_CELL_OBJECT_SHADOW_ONLY)))
                            && (s_adjacentMonsterX != excludedX
                                || s_adjacentMonsterY != excludedY)) {
                            goto foundAdjacentMonster;
                        }
                    } else if (s_adjacentMonsterX != excludedX || s_adjacentMonsterY != excludedY) {
                        goto foundAdjacentMonster;
                    }
                }
            }
        }
    } else {
        if (originX == MAP_WIDTH - 1) {
            s_adjacentMonsterEndX = originX + 1;
        }
        if (originY == MAP_HEIGHT - 1) {
            s_adjacentMonsterEndY = originY + 1;
        }
        if (originX == 0) {
            s_adjacentMonsterMinX = 0;
        } else {
            s_adjacentMonsterMinX = originX - ADJACENT_MONSTER_RADIUS;
        }
        if (originY == 0) {
            s_adjacentMonsterMinY = 0;
        } else {
            s_adjacentMonsterMinY = originY - ADJACENT_MONSTER_RADIUS;
        }

        for (s_adjacentMonsterX = s_adjacentMonsterMinX; s_adjacentMonsterX < s_adjacentMonsterEndX;
             ++s_adjacentMonsterX) {
            for (s_adjacentMonsterY = s_adjacentMonsterMinY;
                 s_adjacentMonsterY < s_adjacentMonsterEndY;
                 ++s_adjacentMonsterY) {
                if (m_mapData->GetCell(s_adjacentMonsterX, s_adjacentMonsterY)->m_triggerType
                    == (MAP_ACTION_TRIGGER(MAP_OBJECT_MONSTER))) {
                    if (s_adjacentMonsterY < originY) {
                        if ((GetCell(originX, originY)->m_objectIndex == MAPCELL_SPRITE_NONE
                             || GetCell(originX, originY)->m_objectTileset == TILESET_DUMMY
                             || (GetCell(originX, originY)->m_flags
                                 & H2EnumIndex(MAP_CELL_OBJECT_SHADOW_ONLY)))
                            && (s_adjacentMonsterX != excludedX
                                || s_adjacentMonsterY != excludedY)) {
                            goto foundAdjacentMonster;
                        }
                    } else if (s_adjacentMonsterX != excludedX || s_adjacentMonsterY != excludedY) {
                        goto foundAdjacentMonster;
                    }
                }
            }
        }
    }
    return false;

foundAdjacentMonster:
    *monsterX = s_adjacentMonsterX;
    *monsterY = s_adjacentMonsterY;
    return true;
}

void ComputeAdvNetControl(void) {
    if (!gbRemoteOn) {
        gbThisNetGotAdventureControl = true;
        return;
    }
    {
        i32 selected = -1;
        i32 player;
        i32 myPlayer [[maybe_unused]];
        if (gpGame->m_playerDead[giCurPlayer]) {
            player = (giCurPlayer + 1) % GAME_PLAYER_COUNT;


            while (player != giCurPlayer) {
                if (!gpGame->m_playerDead[player] && gbHumanPlayer[player]) {
                    gbThisNetGotAdventureControl = gbThisNetHumanPlayer[player];
                    return;
                }
#if HOMM2_FIX_BUGS
                player = (player + 1) % GAME_PLAYER_COUNT;
#endif
            }
        }

        player = (giCurPlayer + 1) % GAME_PLAYER_COUNT;
        while (player != giCurPlayer) {
            player = (player + 1) % GAME_PLAYER_COUNT;
            if (!gpGame->m_playerDead[player] && gbHumanPlayer[player]) {
                selected = player;
            }
        }
        gbThisNetGotAdventureControl = gbThisNetHumanPlayer[selected];
    }
}

b32 MapExtraPosAndAdjacentsSet(i32 x, i32 y, u8 mask) {
    if (MAP_EXTRA_AT_WFIRST(x, y) & mask) {
        return true;
    }
    for (i32 checkX = x - 1; checkX <= x + 1; ++checkX) {
        if (checkX < 0 || checkX >= MAP_WIDTH) {
            continue;
        }
        for (i32 checkY = y - 1; checkY <= y + 1; ++checkY) {
            if (checkY < 0 || checkY >= MAP_HEIGHT) {
                continue;
            }
            if (MAP_EXTRA_AT_WFIRST(checkX, checkY) & mask) {
                return true;
            }
        }
    }
    return false;
}

void advManager::ViewPuzzle(void) {
    i32 puzzleX;
    i32 puzzleY;
    i32 i;
    i32 visibleCount;
    icon* puzzleIcn;
    heroWindow* pWin;

    gpGame->SetupPuzzlePieces(giCurPlayer, false);
    u8 order[PUZZLE_PIECE_COUNT] = {23, 7,  44, 5,  24, 47, 1,  39, 16, 36, 11, 45,
                                    31, 2,  30, 38, 43, 4,  3,  14, 40, 37, 34, 0,
                                    12, 17, 35, 42, 15, 8,  26, 41, 28, 46, 10, 22,
                                    21, 6,  32, 18, 19, 29, 13, 27, 9,  20, 33, 25};
    visibleCount = 0;

    gpSoundManager->SwitchAmbientMusic(PUZZLE_MUSIC);
    gpMouseManager->SetPointer(
        "advmice.mse",
        ADVENTURE_POINTER_DEFAULT,
        MOUSE_AUTO_CURSOR_TYPE
    );
    puzzleIcn = gpResourceManager->GetIcon("puzzle.icn");
    i32 j;
    for (j = 0; j < PUZZLE_PIECE_COUNT; ++j) {
        puzzleIcn->DrawToBuffer(0, 0, j, ICON_DRAW_NORMAL);
    }

    gpWindowManager->UpdateScreenRegion(
        ADVENTURE_VIEW_BORDER,
        ADVENTURE_VIEW_BORDER,
        ADVENTURE_VIEW_SIZE,
        ADVENTURE_VIEW_SIZE
    );
    gpWindowManager->SaveFizzleSource(
        ADVENTURE_VIEW_BORDER,
        ADVENTURE_VIEW_BORDER,
        ADVENTURE_VIEW_SIZE,
        ADVENTURE_VIEW_SIZE
    );
    pWin = new heroWindow(
        PUZZLE_WINDOW_X,
        PUZZLE_WINDOW_Y,
        "viewpuzl.bin"
    );
    if (pWin == NULL) {
        MemError();
    }
    gpWindowManager->AddWindow(pWin, -1, 1);

    puzzleX = gpGame->m_ultimateArtifactX - PUZZLE_COORDINATE_OFFSET;
    puzzleY = gpGame->m_ultimateArtifactY - PUZZLE_COORDINATE_OFFSET;
    i32 xOff = 0;
    i32 yOff = 0;
    xOff =
        (gpGame->m_ultimateArtifactX + gpGame->m_ultimateArtifactY) % PUZZLE_ALIGNMENT_DIVISOR - 1;
    yOff = (gpGame->m_ultimateArtifactX * PUZZLE_Y_ADJUST_X_FACTOR
            + gpGame->m_ultimateArtifactY * PUZZLE_Y_ADJUST_Y_FACTOR)
               % PUZZLE_ALIGNMENT_DIVISOR
           - 1;
    if ((gpGame->m_ultimateArtifactX + gpGame->m_ultimateArtifactY) % PUZZLE_ALIGNMENT_DIVISOR
        == 1) {
        if (xOff > 0) {
            ++xOff;
        } else if (xOff < 0) {
            --xOff;
        }
    } else if ((gpGame->m_ultimateArtifactX + gpGame->m_ultimateArtifactY) % PUZZLE_PARITY_DIVISOR
               == 1) {
        if (yOff > 0) {
            ++yOff;
        } else if (yOff < 0) {
            --yOff;
        }
    }

    puzzleX += xOff;
    puzzleY += yOff;
    PuzzleDraw(puzzleX, puzzleY, gpGame->m_ultimateArtifactX, gpGame->m_ultimateArtifactY);

    u8* pixelPointer;
    u8* end;
    for (i = ADVENTURE_VIEW_BORDER; i < ADVENTURE_VIEW_END; ++i) {
        pixelPointer =
            gpWindowManager->m_screen->m_pixels + i * LOGICAL_SCREEN_WIDTH + ADVENTURE_VIEW_BORDER;
        end = pixelPointer + ADVENTURE_VIEW_SIZE;
        for (; pixelPointer < end; ++pixelPointer) {
            *pixelPointer = gColorTableTan[*pixelPointer];
        }
    }

    for (j = 0; j < PUZZLE_PIECE_COUNT; ++j) {
        if (!H2BitTest(puzzlePiecesRemoved, j)) {
            puzzleIcn->DrawToBuffer(0, 0, order[j], ICON_DRAW_NORMAL);
            ++visibleCount;
        }
    }
    if (visibleCount != PUZZLE_PIECE_COUNT) {
        gpWindowManager->FizzleForward(
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_BORDER,
            ADVENTURE_VIEW_SIZE,
            ADVENTURE_VIEW_SIZE,
            PUZZLE_FIZZLE_TIME,
            NULL,
            NULL
        );
    } else {
        gpWindowManager->ReleaseFizzleSource();
    }

    gpWindowManager->DoDialog(pWin, EventWindowHandler, false);
    delete pWin;
    CompleteDraw(m_mapOriginX, m_mapOriginY, false, true);
    UpdateScreen(false, false);
    UpdateRadar(1, false);
    gpSoundManager->SwitchAmbientMusic(giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]);
}

void advManager::PuzzleDraw(i32 originX, i32 originY, i32 ultimateArtifactX, i32 ultimateArtifactY) {
    i32 unusedPuzzle [[maybe_unused]];
    i32 unusedValue1 [[maybe_unused]];
    i32 unusedValue2 [[maybe_unused]];
    i32 unusedValue3 [[maybe_unused]];
    i32 unusedValue4 [[maybe_unused]];
    i32 unusedValue5 [[maybe_unused]];

    gbDrawingPuzzle = true;
    CompleteDraw(originX, originY, false, false);
    gbDrawingPuzzle = false;
    DRAW_ADVENTURE_ICON(
        m_objectIcons[H2EnumIndex(TILESET_ROUTE)],
        (ultimateArtifactX - originX) * PUZZLE_TILE_SIZE - PUZZLE_X_TRIM,
        (ultimateArtifactY - originY) * PUZZLE_TILE_SIZE,
        0,
        ICON_DRAW_CLIP
    );
}

void advManager::AdvPanel(void) {
    heroWindow* adventurePanel;
    {
        TrimLoopingSounds(ADVMGR_ACTIVE_SOUND_COUNT);
        gpMouseManager->SetPointer(
            "advmice.mse",
            ADVENTURE_POINTER_DEFAULT,
            MOUSE_AUTO_CURSOR_TYPE
        );
        b32 heroWasMobilized = m_heroMobilized;
        tag_message message;
        DemobilizeCurrHero();

        adventurePanel = new heroWindow(
            PANEL_WINDOW_X,
            PANEL_WINDOW_Y,
            "apanel.bin"
        );
        if (adventurePanel == NULL) {
            MemError();
        }
        if (gpCurPlayer->m_currentHero == INVALID_HERO) {
            message.type = MESSAGE_WIDGET;
            message.payload.widget.id = PANEL_SEARCH;
            message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED);
            adventurePanel->BroadcastMessage(message);
            message.payload.widget.id = PANEL_SEARCH;
            message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
            message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAGS_ARGUMENT_DIMMED);
            adventurePanel->BroadcastMessage(message);
        }

        gpWindowManager->DoDialog(adventurePanel, APanelHandler, false);
        delete adventurePanel;
        switch (gpWindowManager->m_dialogResult) {
            case PANEL_SCENARIO_INFO:
                if (gbInCampaign) {
                    SetEnvironmentOrigin(ENVIRONMENT_ORIGIN_NONE, ENVIRONMENT_ORIGIN_NONE, true);
                    gpGame->ShowCampaignInfo(true, 0);
                    SetEnvironmentOrigin(
                        m_mapOriginX + VIEW_CENTER_CELL,
                        m_mapOriginY + VIEW_CENTER_CELL,
                        true
                    );
                    RedrawAdvScreen(1, false);
                    gpSoundManager->SwitchAmbientMusic(
                        giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]
                    );
                } else if (xIsPlayingExpansionCampaign) {
                    SetEnvironmentOrigin(ENVIRONMENT_ORIGIN_NONE, ENVIRONMENT_ORIGIN_NONE, true);
                    xCampaign.ShowInfo(true, 0);
                    SetEnvironmentOrigin(
                        m_mapOriginX + VIEW_CENTER_CELL,
                        m_mapOriginY + VIEW_CENTER_CELL,
                        true
                    );
                    RedrawAdvScreen(1, false);
                    gpSoundManager->SwitchAmbientMusic(
                        giTerrainToMusicTrack[H2EnumIndex(m_currentTerrain)]
                    );
                } else {
                    gpGame->ShowScenInfo();
                }
                break;
            case PANEL_SEARCH:
                ProcessSearch(CURSOR_INVALID_POSITION, CURSOR_INVALID_POSITION);
                break;
            case PANEL_VIEW_WORLD:
                ViewWorld(SPELL_VIEW_ALL, false, false);
                break;
            case PANEL_VIEW_PUZZLE:
                ViewPuzzle();
                break;
        }

        if (heroWasMobilized) {
            MobilizeCurrHero(false);
        }
    }
}

MessageDispatchResult APanelHandler(tag_message& message) {
    b32 handled = false;
    if (message.type == MESSAGE_WIDGET) {
        if ((H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
            if (IS_WIDGET_SELECTION_NOTIFICATION(message.payload.widget.command)) {
                i32 helpIndex = PANEL_NO_HELP;
                switch (message.payload.widget.id) {
                    case PANEL_VIEW_WORLD:
                        helpIndex = PANEL_VIEW_WORLD_HELP;
                        break;
                    case PANEL_VIEW_PUZZLE:
                        helpIndex = PANEL_VIEW_PUZZLE_HELP;
                        break;
                    case PANEL_SCENARIO_INFO:
                        helpIndex = PANEL_SCENARIO_INFO_HELP;
                        break;
                    case PANEL_SEARCH:
                        helpIndex = PANEL_SEARCH_HELP;
                        break;
                    case PANEL_CLOSE_WIDGET:
                        helpIndex = PANEL_CLOSE_HELP;
                        break;
                }
                if (helpIndex >= 0) {
                    NormalDialog(gAPanelHelp[helpIndex], NORMAL_DIALOG_QUICK_VIEW);
                }
            }
        } else {
            switch (message.payload.widget.command) {
                case WIDGET_NOTIFY_DESELECT:
                    switch (message.payload.widget.id) {
                        case PANEL_VIEW_WORLD:
                        case PANEL_VIEW_PUZZLE:
                        case PANEL_SCENARIO_INFO:
                        case PANEL_SEARCH:
                        case PANEL_CLOSE_WIDGET:
                            handled = true;
                            break;
                    }
                    break;
                default:
                    break;
            }
        }
    }

    if (handled) {
        FINISH_DIALOG_MESSAGE(message);
        return MESSAGE_DISPATCH_FORWARD;
    }
    return MESSAGE_DISPATCH_CONSUME;
}

b32 advManager::ControlPanel(void) {
    tag_message message;

    TrimLoopingSounds(ADVMGR_ACTIVE_SOUND_COUNT);
    i32 selectedCommand = PANEL_NO_HELP;
    gpMouseManager->SetPointer(
        "advmice.mse",
        ADVENTURE_POINTER_DEFAULT,
        MOUSE_AUTO_CURSOR_TYPE
    );
    b32 heroWasMobilized = m_heroMobilized;
    DemobilizeCurrHero();

    heroWindow* panel = new heroWindow(
        PANEL_WINDOW_X,
        PANEL_WINDOW_Y,
        "cpanel.bin"
    );
    if (panel == NULL) {
        MemError();
    }
    if (gbRemoteOn) {
        message.type = MESSAGE_WIDGET;
        message.payload.widget.id = CONTROL_RESTART;
        message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAGS_ARGUMENT_DIMMED);
        panel->BroadcastMessage(message);
        message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED);
        panel->BroadcastMessage(message);
        message.payload.widget.id = CONTROL_NEW_GAME;
        message.payload.widget.command = WIDGET_COMMAND_SET_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAGS_ARGUMENT_DIMMED);
        panel->BroadcastMessage(message);
        message.payload.widget.command = WIDGET_COMMAND_CLEAR_FLAGS;
        message.payload.widget.data.value = H2EnumIndex(WIDGET_FLAG_ENABLED);
        panel->BroadcastMessage(message);
    }

    gpWindowManager->DoDialog(panel, CPanelHandler, false);
    delete panel;
    switch (gpWindowManager->m_dialogResult) {
        case CONTROL_RESTART:
        case CONTROL_NEW_GAME:
        case CONTROL_MAIN_MENU:
            selectedCommand = gpWindowManager->m_dialogResult;
            break;
        case CONTROL_SAVE_GAME:
            SaveGame();
            break;
    }
    if (heroWasMobilized) {
        MobilizeCurrHero(false);
    }
    if (selectedCommand != PANEL_NO_HELP) {
        gGameCommand = selectedCommand;
        return true;
    }
    return false;
}

MessageDispatchResult CPanelHandler(tag_message& message) {
    b32 handled = false;
    char question[CONTROL_CONFIRMATION_SIZE];
    i32 helpIndex;

    if (message.type == MESSAGE_WIDGET) {
        if ((H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
            if (IS_WIDGET_SELECTION_NOTIFICATION(message.payload.widget.command)) {
                helpIndex = PANEL_NO_HELP;
                switch (message.payload.widget.id) {
                    case CONTROL_RESTART:
                        helpIndex = CONTROL_RESTART_HELP;
                        break;
                    case CONTROL_NEW_GAME:
                        helpIndex = CONTROL_NEW_GAME_HELP;
                        break;
                    case CONTROL_SAVE_GAME:
                        helpIndex = CONTROL_SAVE_GAME_HELP;
                        break;
                    case CONTROL_MAIN_MENU:
                        helpIndex = CONTROL_MAIN_MENU_HELP;
                        break;
                    case PANEL_CLOSE_WIDGET:
                        helpIndex = CONTROL_CLOSE_HELP;
                        break;
                }
                if (helpIndex >= 0) {
                    NormalDialog(gCPanelHelp[helpIndex], NORMAL_DIALOG_QUICK_VIEW);
                }
            }
        } else {
            switch (message.payload.widget.command) {
                case WIDGET_NOTIFY_DESELECT:
                    switch (message.payload.widget.id) {
                        case CONTROL_RESTART:
                            strcpy(
                                question,
                                localization::Tr("adventure.confirm.restart")

                            );
                            goto confirm_reset;
                        case CONTROL_NEW_GAME:
                            strcpy(
                                question,
                                localization::Tr("adventure.confirm.load_new_game")

                            );
                            goto confirm_reset;
                        case CONTROL_MAIN_MENU:
                            strcpy(
                                question,
                                localization::Tr("adventure.confirm.quit")

                            );
                        confirm_reset:
                            handled = true;
                            if (!bFreshSave) {
                                NormalDialog(question, NORMAL_DIALOG_CONFIRM);
                                if (gpWindowManager->m_dialogResult == ADVENTURE_CONFIRM_NO) {
                                    handled = false;
                                }
                            }
                            break;
                        case CONTROL_SAVE_GAME:
                        case PANEL_CLOSE_WIDGET:
                            handled = true;
                            break;
                        default:
                            break;
                    }
                    break;
            }
        }
    }

    if (handled) {
        FINISH_DIALOG_MESSAGE(message);
        return MESSAGE_DISPATCH_FORWARD;
    }
    return MESSAGE_DISPATCH_CONSUME;
}

void advManager::SystemOptions(void) {
    tag_message message [[maybe_unused]];
    i32 oldInterfaceMode;
    ConfigWalkSpeed prevWalkSpeed;
    b32 heroMobile;
    i32 sampleIndex;

    TrimLoopingSounds(ADVMGR_ACTIVE_SOUND_COUNT);
    gpMouseManager->SetPointer(
        "advmice.mse",
        ADVENTURE_POINTER_DEFAULT,
        MOUSE_AUTO_CURSOR_TYPE
    );
    prevWalkSpeed = gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)];
    oldInterfaceMode = gConfig.evilInterfaceUsage;
    heroMobile = m_heroMobilized;
    bPrefsChanged = false;
    DemobilizeCurrHero();

    cPanel = new heroWindow(
        ADVMGR_SYSTEM_OPTIONS_WINDOW_X,
        ADVMGR_SYSTEM_OPTIONS_WINDOW_Y,
        "spanel.bin"
    );
    if (cPanel == NULL) {
        MemError();
    }
    SetWinText(cPanel, ADVMGR_SYSTEM_OPTIONS_TITLE);
    UpdateSystemOptions(true);
    gpWindowManager->DoDialog(cPanel, SystemOptionsHandler, false);
    delete cPanel;

    if (gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)] != prevWalkSpeed) {
        for (sampleIndex = 0; sampleIndex < ADVMGR_CURSOR_SAMPLE_COUNT; ++sampleIndex) {
            gpResourceManager->Dispose(m_cursorSamples[sampleIndex]);
        }
        GetCursorSampleSet(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)]);
    }
    if (bPrefsChanged) {
        WritePrefs();
    }
    if (oldInterfaceMode != gConfig.evilInterfaceUsage) {
        CheckSetEvilInterface(true, -1);
    }
    if (heroMobile) {
        MobilizeCurrHero(false);
    }
}

void UpdateSystemOptions(b32 initialDraw) {
    AdventureMusicQuality musicQuality;
    tag_message message;
    message.type = MESSAGE_WIDGET;
    message.payload.widget.command = WIDGET_COMMAND_SET_FRAME;

    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_MUSIC_VOLUME);
    message.payload.widget.data.value = gConfig.musicVolume != CONFIG_VOLUME_MUTED;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_SOUND_VOLUME);
    message.payload.widget.data.value = static_cast<i32>(gConfig.soundVolume != CONFIG_VOLUME_MUTED)
                                    + ADVMGR_SYSTEM_OPTIONS_SOUND_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_HERO_SPEED);
    message.payload.widget.data.value =
        H2EnumIndex(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)]) + ADVMGR_SYSTEM_OPTIONS_SPEED_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_MUSIC_SOURCE);
    if (gConfig.musicSource == CONFIG_MUSIC_SOURCE_MIDI) {
        musicQuality = MUSIC_QUALITY_MIDI;
    } else if (gConfig.useOpera == CONFIG_OPERA_DISABLED) {
        musicQuality = MUSIC_QUALITY_CD_STEREO;
    } else {
        musicQuality = MUSIC_QUALITY_CD_OPERA;
    }
    message.payload.widget.data.value =
        H2EnumIndex(musicQuality) + ADVMGR_SYSTEM_OPTIONS_MUSIC_SOURCE_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_SHOW_ROUTE);
    message.payload.widget.data.value =
        static_cast<i32>(gConfig.showRoute == 0) + ADVMGR_SYSTEM_OPTIONS_ROUTE_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_COMPUTER_SPEED);
    if (gConfig.blackoutComputer != false) {
        message.payload.widget.data.value = ADVMGR_SYSTEM_OPTIONS_COMPUTER_HIDDEN_FRAME;
    } else {
        message.payload.widget.data.value =
            H2EnumIndex(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_COMPUTER)]) + ADVMGR_SYSTEM_OPTIONS_SPEED_FRAME_BASE;
    }
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_INTERFACE);
    message.payload.widget.data.value =
        gConfig.evilInterfaceUsage + ADVMGR_SYSTEM_OPTIONS_INTERFACE_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_VIDEO);
    message.payload.widget.data.value =
        static_cast<i32>(gConfig.slowVideo != 0) + ADVMGR_SYSTEM_OPTIONS_VIDEO_FRAME_BASE;
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_COLOR_CURSOR);
    message.payload.widget.data.value = gConfig.gfx[H2EnumIndex(CONFIG_EXECUTABLE_GAME)].colorMouseCursor
                                        + ADVMGR_SYSTEM_OPTIONS_CURSOR_FRAME_BASE;
    cPanel->BroadcastMessage(message);

    message.payload.widget.command = WIDGET_COMMAND_SET_TEXT;
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_MUSIC_VOLUME) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = onOffText[H2EnumIndex(gConfig.musicVolume)];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_SOUND_VOLUME) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = onOffText[H2EnumIndex(gConfig.soundVolume)];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_HERO_SPEED) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = walkSpeedText[H2EnumIndex(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)])];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_MUSIC_SOURCE) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = musicQualityText[H2EnumIndex(musicQuality)];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_SHOW_ROUTE) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = onOffText[gConfig.showRoute];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_COMPUTER_SPEED) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    if (gConfig.blackoutComputer != false) {
        message.payload.widget.data.text = localization::Tr("system.options.do_not_show");
    } else {
        message.payload.widget.data.text = walkSpeedText[H2EnumIndex(gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_COMPUTER)])];
    }
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_INTERFACE) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = gInterfaceTypeText[gConfig.evilInterfaceUsage];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id = H2EnumIndex(SYSTEM_OPTION_VIDEO) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text = cSlowVideoLevelText[gConfig.slowVideo != 0];
    cPanel->BroadcastMessage(message);
    message.payload.widget.id =
        H2EnumIndex(SYSTEM_OPTION_COLOR_CURSOR) + ADVMGR_SYSTEM_OPTIONS_TEXT_ID_OFFSET;
    message.payload.widget.data.text =
        cBWMouseText[gConfig.gfx[H2EnumIndex(CONFIG_EXECUTABLE_GAME)].colorMouseCursor];
    cPanel->BroadcastMessage(message);

    if (initialDraw == false) {
        cPanel->DrawWindow(WINDOW_DRAW_UPDATE_SCREEN, 0, WINDOW_DRAW_ID_LIMIT);
    }
}


static inline bool RedbookMusicPresent(void) {
    return true;
}

static inline bool MidiMusicPresent(void) {
    return true;
}

MessageDispatchResult SystemOptionsHandler(struct tag_message& message) {
    b32 preferencesChanged = false;
    b32 accepted = false;

    if (message.type == MESSAGE_WIDGET) {
        if ((H2EnumIndex((message.payload.widget.modifiers) & (MESSAGE_MODIFIER_RIGHT_BUTTON)))) {
            if (message.payload.widget.command == WIDGET_NOTIFY_SELECT
                || message.payload.widget.command == WIDGET_NOTIFY_RIGHT_CLICK) {
                i32 helpIndex = OPTION_DIALOG_NONE;

                switch (message.payload.widget.id) {
                    case H2EnumIndex(SYSTEM_OPTIONS_DIALOG_ACCEPT):
                        helpIndex = SYSTEM_OPTIONS_HELP_ACCEPT;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_MUSIC_VOLUME):
                        helpIndex = SYSTEM_OPTIONS_HELP_MUSIC_VOLUME;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_SOUND_VOLUME):
                        helpIndex = SYSTEM_OPTIONS_HELP_SOUND_VOLUME;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_HERO_SPEED):
                        helpIndex = SYSTEM_OPTIONS_HELP_HERO_SPEED;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_MUSIC_SOURCE):
                        helpIndex = SYSTEM_OPTIONS_HELP_MUSIC_SOURCE;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_SHOW_ROUTE):
                        helpIndex = SYSTEM_OPTIONS_HELP_SHOW_ROUTE;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_COMPUTER_SPEED):
                        helpIndex = SYSTEM_OPTIONS_HELP_COMPUTER_SPEED;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_INTERFACE):
                        helpIndex = SYSTEM_OPTIONS_HELP_INTERFACE;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_VIDEO):
                        helpIndex = SYSTEM_OPTIONS_HELP_VIDEO;
                        break;
                    case H2EnumIndex(SYSTEM_OPTION_COLOR_CURSOR):
                        helpIndex = SYSTEM_OPTIONS_HELP_COLOR_CURSOR;
                        break;
                }

                if (helpIndex >= 0) {
                    NormalDialog(gSPanelHelp[helpIndex], OPTION_DIALOG_HELP);
                }
            }
        } else {
            switch (message.payload.widget.command) {
                case WIDGET_NOTIFY_DESELECT:
                    switch (
                        message.payload.widget.id
                    ) {
                        case H2EnumIndex(SYSTEM_OPTIONS_DIALOG_ACCEPT):
                            accepted = true;
                            break;
                    }
                    break;

                case WIDGET_NOTIFY_SELECT: {
                    switch (
                        message.payload.widget.id
                    ) {
                        case H2EnumIndex(SYSTEM_OPTION_MUSIC_VOLUME):
                            if (gConfig.musicVolume == CONFIG_VOLUME_MUTED
                                && !RedbookMusicPresent() && !MidiMusicPresent()) {
                                NormalDialog(
                                    localization::Tr("system.audio.midi_unavailable")

                                    ,
                                    OPTION_DIALOG_MESSAGE
                                );
                                break;
                            }
                            gConfig.musicVolume =
                                (gConfig.musicVolume + 1) % CONFIG_VOLUME_LEVEL_COUNT;
                            gpSoundManager->AdjustMusicVolumes();
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_SOUND_VOLUME):
                            if (gConfig.soundVolume == CONFIG_VOLUME_MUTED


                                && static_cast<bool>(IsAudiereBackend(gpSoundManager)
                                                     || IsMilesBackend(gpSoundManager))
                                       == false) {
                                NormalDialog(
                                    localization::Tr("system.audio.digital_sound_unavailable")
                                    ,
                                    OPTION_DIALOG_MESSAGE
                                );
                                break;
                            }
                            gConfig.soundVolume =
                                (gConfig.soundVolume + 1) % CONFIG_VOLUME_LEVEL_COUNT;
                            gpSoundManager->AdjustSoundVolumes();
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_HERO_SPEED):
                            ++gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)];
                            gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_HUMAN)] %= CONFIG_WALK_SPEED_COUNT;
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_COMPUTER_SPEED):
                            if (gConfig.blackoutComputer) {
                                gConfig.blackoutComputer = false;
                                gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_COMPUTER)] = CONFIG_WALK_SPEED_NORMAL;
                            } else if (gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_COMPUTER)] < CONFIG_WALK_SPEED_INSTANT) {
                                ++gConfig.walkSpeeds[H2EnumIndex(CONFIG_WALK_SPEED_COMPUTER)];
                            } else {
                                gConfig.blackoutComputer = true;
                            }
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_MUSIC_SOURCE):
                            if (gConfig.musicSource == CONFIG_MUSIC_SOURCE_MIDI) {
                                if (!gpSoundManager->CDStartup()) {
                                    NormalDialog(
                                        localization::Tr("system.audio.cd_playback_unavailable")

                                        ,
                                        OPTION_DIALOG_MESSAGE
                                    );
                                    break;
                                }
                                gpSoundManager->SetMusicQuality(H2EnumIndex(CONFIG_MUSIC_SOURCE_CD));
                                gConfig.useOpera = CONFIG_OPERA_DISABLED;
                            } else if (gConfig.useOpera == CONFIG_OPERA_DISABLED) {
                                gConfig.useOpera = CONFIG_OPERA_ENABLED;
                            } else {
                                if (!MidiUnavailable()) {
                                    gpSoundManager->StartupMilesBackend();
                                }
                                if (MidiReady() == 0) {
                                    gConfig.useOpera =
                                        static_cast<ConfigOperaMode>(1 - H2EnumIndex(gConfig.useOpera));
                                } else {
                                    gpSoundManager->SetMusicQuality(H2EnumIndex(CONFIG_MUSIC_SOURCE_MIDI));
                                }
                            }
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_SHOW_ROUTE):
                            gConfig.showRoute = 1 - gConfig.showRoute;
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_INTERFACE):
                            gConfig.evilInterfaceUsage =
                                (gConfig.evilInterfaceUsage + 1) % OPTION_INTERFACE_COUNT;
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_VIDEO):
                            gConfig.slowVideo = gConfig.slowVideo == 0;
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            break;

                        case H2EnumIndex(SYSTEM_OPTION_COLOR_CURSOR):
                            gConfig.gfx[H2EnumIndex(CONFIG_EXECUTABLE_GAME)].colorMouseCursor =
                                1 - gConfig.gfx[H2EnumIndex(CONFIG_EXECUTABLE_GAME)].colorMouseCursor;
                            preferencesChanged = true;
                            bPrefsChanged = true;
                            gpMouseManager->SetColorMice(
                                gConfig.gfx[H2EnumIndex(CONFIG_EXECUTABLE_GAME)].colorMouseCursor
                            );
                            break;
                        case H2EnumIndex(SYSTEM_OPTION_COUNT):
                            break;
                    }
                    break;
                }
            }
        }
    }

    if (preferencesChanged) {
        UpdateSystemOptions(false);
    }
    if (accepted) {
        FINISH_DIALOG_MESSAGE(message);
        return MESSAGE_DISPATCH_FORWARD;
    }
    return MESSAGE_DISPATCH_CONSUME;
}

i32 GetMobilityFrame(i32 mobility) {
    i32 frame = mobility * MOBILITY_SCALE / MOBILITY_DIVISOR;
    if (frame < 0) {
        frame = 0;
    }
    if (frame > MOBILITY_TOP_THRESHOLD) {
        frame = FRAME_TOP;
    } else if (frame > MOBILITY_HIGH_THRESHOLD) {
        frame = FRAME_HIGH;
    } else if (frame > MOBILITY_MID_THRESHOLD) {
        frame = FRAME_MID;
    }
    return frame;
}

i32 GetManaFrame(i32 mana) {
    i32 frame = mana / MANA_DIVISOR;
    if (frame == 0 && mana >= MANA_MIN_VISIBLE) {
        frame = 1;
    }
    if (frame > MANA_TOP_THRESHOLD) {
        frame = FRAME_TOP;
    } else if (frame > MANA_HIGH_THRESHOLD) {
        frame = FRAME_HIGH;
    } else if (frame > MANA_MID_THRESHOLD) {
        frame = FRAME_MID;
    }
    return frame;
}

b32 advManager::DoVisions(hero* visionHero) {
    CreatureType type;
    mapCell* spot;
    i32 tryX;
    i32 tryY;
    i32 dist;
    i32 bestY;
    i32 bestX;
    i32 count;
    float fRatio;
    i32 isForced;
    char message[VISIONS_MESSAGE_BUFFER_SIZE];
    i32 nearDist;
    i32 joinNum;
    i32 joinFee;

    nearDist = VISIONS_NO_MONSTER_DISTANCE;
    bestY = -1;
    bestX = bestY;
    for (tryX = visionHero->m_x - VISIONS_RADIUS;
         tryX <= visionHero->m_x + VISIONS_RADIUS;
         ++tryX) {
        for (tryY = visionHero->m_y - VISIONS_RADIUS;
             tryY <= visionHero->m_y + VISIONS_RADIUS;
             ++tryY) {
            spot = GetCell(tryX, tryY);
            if (spot->m_triggerType == (MAP_ACTION_TRIGGER(MAP_OBJECT_MONSTER))) {
                if ((dist = MANHATTAN_LENGTH(visionHero->m_x - tryX, visionHero->m_y - tryY))
                    < nearDist) {
                    nearDist = dist;
                    bestX = tryX;
                    bestY = tryY;
                }
            }
        }
    }

    if (nearDist == VISIONS_NO_MONSTER_DISTANCE) {
        NormalDialog(
            localization::Tr("adventure.spell.visions.no_monster")

            ,
            1
        );
        return false;
    }

    spot = GetCell(bestX, bestY);
    type = static_cast<CreatureType>(spot->m_objectIndex);
    isForced = spot->m_objectMetadata & H2EnumIndex(MAP_MONSTER_FORCE_JOIN);
    count = spot->m_objectMetadata & H2EnumIndex(MAP_MONSTER_COUNT_MASK);
    sprintf(
        gText,
        "{%d %s}\n\n",
        count,
        gArmyNamesPlural[H2EnumIndex(type)]
    );
    fRatio = static_cast<double>(gpPhilAI->FightValueOfStack(&visionHero->m_army, visionHero, 0))
             / static_cast<double>(count * gMonsterDatabase[H2EnumIndex(type)].fightValue);

    if (visionHero->m_army.CanJoin(type) && fRatio > MONSTER_STRENGTH_JOIN
        && !visionHero->HasArtifact(ARTIFACT_HIDEOUS_MASK) && type != CREATURE_GHOST
        && !IS_ELEMENTAL_CREATURE(type)) {
        if (isForced) {
            sprintf(
                message,
                localization::Tr("adventure.spell.visions.forced_join")

            );
            strcat(gText, message);
            goto showVision;
        } else if (visionHero->m_secondarySkills[H2EnumIndex(HERO_SKILL_DIPLOMACY)]
                   != HERO_SKILL_LEVEL_NONE) {
            if (visionHero->m_secondarySkills[H2EnumIndex(HERO_SKILL_DIPLOMACY)]
                == HERO_SKILL_LEVEL_EXPERT) {
                joinNum = count;
            } else if (visionHero->m_secondarySkills[H2EnumIndex(HERO_SKILL_DIPLOMACY)]
                       == HERO_SKILL_LEVEL_ADVANCED) {
                joinNum = count / MONSTER_DIPLOMACY_ADVANCED_JOIN_DIVISOR;
            } else {
                joinNum = count / MONSTER_DIPLOMACY_BASIC_JOIN_DIVISOR;
            }
            if (joinNum == 0) {
                joinNum = 1;
            }

            joinFee = gMonsterDatabase[H2EnumIndex(type)].cost * count;
            if (joinFee
                > gpGame->m_players[H2EnumIndex(visionHero->m_owner)].m_resources[H2EnumIndex(RES_GOLD)]) {
                if (fRatio > MONSTER_STRENGTH_FLEE) {
                    goto creaturesFlee;
                } else {
                    goto creaturesFight;
                }
            }

            if (joinNum == count) {
                sprintf(
                    message,
                    localization::Tr("adventure.spell.visions.all_join_fee")

,
                    joinFee
                );
            } else {
                sprintf(
                    message,
                    localization::Tr("adventure.spell.visions.some_join_fee")

,
                    count,
                    joinFee
                );
            }
            strcat(gText, message);
            goto showVision;
        }
    }

    if (fRatio > MONSTER_STRENGTH_FLEE) {
    creaturesFlee:
        sprintf(
            message,
            localization::Tr("adventure.spell.visions.flee")

        );
        strcat(gText, message);
        goto showVision;
    }
creaturesFight:
    sprintf(
        message,
        localization::Tr("adventure.spell.visions.fight")

    );
    strcat(gText, message);
    goto showVision;

showVision:
    NormalDialog(gText, NORMAL_DIALOG_INFO);
    return true;
}

b32 advManager::IsCrystalBallInEffect(i32 x, i32 y, i32 radius) {
    i32 i;
    hero* crystalHero;
    i32 distance;
    for (i = 0; i < gpCurPlayer->m_heroCount; ++i) {
        crystalHero = &gpGame->m_heroRecs[gpCurPlayer->m_heroIds[i]];
        if (crystalHero->HasArtifact(ARTIFACT_CRYSTAL_BALL)) {
            distance = static_cast<i32>(sqrt(
                static_cast<double>(
                    (crystalHero->m_x - x) * (crystalHero->m_x - x)
                    + (crystalHero->m_y - y) * (crystalHero->m_y - y)
                )
            ));
            if (distance <= radius) {
                return true;
            }
        }
    }
    return false;
}

u8 StopOnTrigger(class mapCell* cell) {
    MapObjectType type = cell->m_triggerType & MAP_TRIGGER_TYPE_MASK;
    if (type != MAP_OBJECT_EXPANSION_OBJECT) {
        return bStopOnTrigger[H2EnumIndex(type)];
    }

    i32 special = cell->m_objectMetadata;
    special &= GENERIC_SITE_TYPE_MASK;
    switch (special) {
        case H2EnumIndex(GENERIC_SITE_MERMAID):
        case H2EnumIndex(GENERIC_SITE_SIRENS):
            return 1;
    }
    return 0;
}

i32 giLimitUpdMinX = -1;
i32 gLastScrollTime = 0;
i32 iSandAnim = 0;
i32 giLastHourGlassUpdateTime = 0;
i32 TrigX = 0;
i32 TrigY = 0;
BottomViewMode iCurBottomView = BOTTOM_VIEW_NONE;
i32 iCurBottomViewEnemy = -1;
i32 iCurHourGlassPhase = 0;
i32 iLastHourGlassPhase = 1;
b32 gbForceUpdate = false;
i32 giCheatSeq = 0;
i32 iQWE = 0;
u8 monAnimDrawFrame[ADVMGR_MONSTER_ANIMATION_TABLE_SIZE] =
    {0, 0, 0, 1, 2, 2, 1, 0, 0, 0, 3, 4, 5, 5, 4, 3, 0, 0};
i32 iLastSandAnimTime = 0;
i32 iLastNewSandAnimTime = 0;
i32 giFrameCount = 0;
