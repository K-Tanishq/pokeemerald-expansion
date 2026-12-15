#include "global.h"
#include "dna_samples_menu.h"
#include "dna_samples.h"
#include "story_systems.h"
#include "palette.h"
#include "main.h"
#include "gpu_regs.h"
#include "scanline_effect.h"
#include "task.h"
#include "bg.h"
#include "window.h"
#include "string_util.h"
#include "text.h"
#include "menu.h"
#include "list_menu.h"
#include "overworld.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "sprite.h"
#include "sound.h"
#include "constants/characters.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// Three standard windows on BG0: header, the four-class list and a footer line. Their
// frames share the border rows, so the screen reads as one panel.
enum
{
    WINDOW_HEADER,
    WINDOW_LIST,
    WINDOW_FOOTER,
    WINDOW_COUNT
};

// Text colours inside the standard window palette: background, foreground, shadow.
#define TEXT_COLOR_BG      1
#define TEXT_COLOR_FG      2
#define TEXT_COLOR_SHADOW  3

#define CLASS_COUNT_X      120
#define CLASS_COUNT_WIDTH  12

#define SPECIES_ROWS_VISIBLE 4
#define SPECIES_DEX_X        176
#define SPECIES_NAME_WIDTH   150
#define FOOTER_MESSAGE_FRAMES 120

#define DETAIL_ICON_X        24
#define DETAIL_ICON_Y        72
#define DETAIL_ICON_PERSONALITY 0xFE
#define DETAIL_TEXT_X        64

enum
{
    SCREEN_CLASSES,
    SCREEN_SPECIES,
    SCREEN_DETAILS,
};

#define tMenuTaskId         data[0]
#define tScreen             data[1]
#define tSelectedClass      data[2]
#define tFooterMessageTimer data[3]
#define tSpeciesScroll      data[4]
#define tSpeciesRow         data[5]
#define tDetailMember       data[6]
#define tIconSpriteId       data[7]

static void VBlankCB(void);
static void MainCB2(void);
static void Task_DnaSamplesFadeIn(u8 taskId);
static void Task_DnaSamplesMenu(u8 taskId);
static void Task_DnaSamplesFadeOut(u8 taskId);
static void BeginFadeOut(u8 taskId);
static void OpenSpeciesList(u8 taskId, u8 renownClass);
static void ReturnToClassList(u8 taskId);
static void OpenDetails(u8 taskId, u8 memberIndex);
static void ReturnToSpeciesList(u8 taskId);
static void DestroyDetailsIcon(u8 taskId);
static void CreateDetailsIcon(u8 taskId, u16 species);
static void PrintHeader(void);
static void PrintSpeciesHeader(u8 renownClass);
static void PrintDetailsHeader(u16 species);
static void PrintDetailsBody(u16 species);
static void PrintDetailsFooter(void);
static void PrintFooterHint(void);
static void ShowNoSampleMessage(u8 taskId);
static bool32 IsClassMemberDiscovered(u8 renownClass, s16 memberIndex);
static u8 InitClassList(u8 selectedClass);
static u8 InitSpeciesList(u8 renownClass, u16 scrollOffset, u16 selectedRow);
static void BuildClassCount(u8 renownClass);
static void FormatRenown(u8 *dst, u32 value);
static void PrintLine(u8 windowId, const u8 *text, u8 x, u8 y);
static void PrintClassCounts(u8 windowId, u32 itemId, u8 y);
static void PrintSpeciesDexNum(u8 windowId, u32 itemId, u8 y);

static const struct BgTemplate sBgTemplates[] =
{
    {
        .bg = 0,
        .charBaseIndex = 1,
        .mapBaseIndex = 31,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0,
    },
};

// Header rows 1..6, list rows 8..15 and footer rows 17..18. The frames share rows 7 and
// 16. The base blocks are consecutive and end at tile 448, below the frame tiles at 0x200.
static const struct WindowTemplate sWindowTemplates[] =
{
    [WINDOW_HEADER] =
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 1,
        .width = 28,
        .height = 6,
        .paletteNum = 15,
        .baseBlock = 1,
    },
    [WINDOW_LIST] =
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 8,
        .width = 28,
        .height = 8,
        .paletteNum = 15,
        .baseBlock = 1 + 28 * 6,
    },
    [WINDOW_FOOTER] =
    {
        .bg = 0,
        .tilemapLeft = 1,
        .tilemapTop = 17,
        .width = 28,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 1 + 28 * 6 + 28 * 8,
    },
    DUMMY_WIN_TEMPLATE,
};

static const u8 *const sClassNames[DNA_SAMPLE_RENOWN_CLASS_COUNT] =
{
    [DNA_SAMPLE_RENOWN_COMMON]         = COMPOUND_STRING("COMMON"),
    [DNA_SAMPLE_RENOWN_RARE]           = COMPOUND_STRING("RARE"),
    [DNA_SAMPLE_RENOWN_EXTREMELY_RARE] = COMPOUND_STRING("EXTREMELY RARE"),
    [DNA_SAMPLE_RENOWN_ARCEUS]         = COMPOUND_STRING("ARCEUS"),
};

EWRAM_DATA static struct ListMenuItem sListItems[DNA_SAMPLE_RENOWN_CLASS_COUNT];
EWRAM_DATA static u8 sClassCounts[DNA_SAMPLE_RENOWN_CLASS_COUNT][CLASS_COUNT_WIDTH];
EWRAM_DATA static struct ListMenuItem sSpeciesListItems[DNA_SAMPLE_COUNT];
EWRAM_DATA static u8 sSpeciesListClass;

static const u8 sHiddenSpeciesName[] = _("??????????");

static void VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void MainCB2(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

void CB2_DnaSamplesMenu(void)
{
    u8 taskId;

    SetVBlankCallback(NULL);
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    DmaFill16(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill16(3, 0, PLTT, PLTT_SIZE);
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();

    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    ShowBg(0);

    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    LoadMessageBoxAndBorderGfx();
    DrawStdWindowFrame(WINDOW_HEADER, FALSE);
    DrawStdWindowFrame(WINDOW_LIST, FALSE);
    DrawStdWindowFrame(WINDOW_FOOTER, FALSE);

    // The accessors call DnaSamples_EnsureInit, and Renown_Get does the same, so an old
    // save is validated before any value is read.
    PrintHeader();
    PrintFooterHint();
    CopyWindowToVram(WINDOW_HEADER, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);

    taskId = CreateTask(Task_DnaSamplesFadeIn, 0);
    gTasks[taskId].tScreen = SCREEN_CLASSES;
    gTasks[taskId].tSelectedClass = 0;
    gTasks[taskId].tFooterMessageTimer = 0;
    gTasks[taskId].tSpeciesScroll = 0;
    gTasks[taskId].tSpeciesRow = 0;
    gTasks[taskId].tDetailMember = 0;
    gTasks[taskId].tIconSpriteId = SPRITE_NONE;
    gTasks[taskId].tMenuTaskId = InitClassList(0);

    BlendPalettes(PALETTES_ALL, 16, RGB_BLACK);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    EnableInterrupts(1);
    SetVBlankCallback(VBlankCB);
    SetMainCallback2(MainCB2);
}

static void Task_DnaSamplesFadeIn(u8 taskId)
{
    if (!gPaletteFade.active)
        gTasks[taskId].func = Task_DnaSamplesMenu;
}

static void Task_DnaSamplesMenu(u8 taskId)
{
    s32 input;

    if (JOY_NEW(START_BUTTON))
    {
        PlaySE(SE_SELECT);
        BeginFadeOut(taskId);
        return;
    }

    if (gTasks[taskId].tScreen == SCREEN_DETAILS)
    {
        if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            ReturnToSpeciesList(taskId);
        }
        return;
    }

    input = ListMenu_ProcessInput(gTasks[taskId].tMenuTaskId);

    if (input == LIST_CANCEL)
    {
        PlaySE(SE_SELECT);
        if (gTasks[taskId].tScreen == SCREEN_SPECIES)
            ReturnToClassList(taskId);
        else
            BeginFadeOut(taskId);
    }
    else if (input >= 0)
    {
        PlaySE(SE_SELECT);
        if (gTasks[taskId].tScreen == SCREEN_CLASSES)
            OpenSpeciesList(taskId, (u8)input);
        else if (IsClassMemberDiscovered(gTasks[taskId].tSelectedClass, (s16)input))
            OpenDetails(taskId, (u8)input);
        else
            ShowNoSampleMessage(taskId);
    }

    if (gTasks[taskId].tFooterMessageTimer > 0)
    {
        gTasks[taskId].tFooterMessageTimer--;
        if (gTasks[taskId].tFooterMessageTimer == 0)
        {
            PrintFooterHint();
            CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
        }
    }
}

static void BeginFadeOut(u8 taskId)
{
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    gTasks[taskId].func = Task_DnaSamplesFadeOut;
}

static void OpenSpeciesList(u8 taskId, u8 renownClass)
{
    DestroyListMenuTask(gTasks[taskId].tMenuTaskId, NULL, NULL);
    gTasks[taskId].tScreen = SCREEN_SPECIES;
    gTasks[taskId].tSelectedClass = renownClass;
    gTasks[taskId].tFooterMessageTimer = 0;
    PrintSpeciesHeader(renownClass);
    PrintFooterHint();
    CopyWindowToVram(WINDOW_HEADER, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
    gTasks[taskId].tMenuTaskId = InitSpeciesList(renownClass, 0, 0);
}

static void ReturnToClassList(u8 taskId)
{
    DestroyListMenuTask(gTasks[taskId].tMenuTaskId, NULL, NULL);
    gTasks[taskId].tScreen = SCREEN_CLASSES;
    gTasks[taskId].tFooterMessageTimer = 0;
    PrintHeader();
    PrintFooterHint();
    CopyWindowToVram(WINDOW_HEADER, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
    gTasks[taskId].tMenuTaskId = InitClassList(gTasks[taskId].tSelectedClass);
}

static void OpenDetails(u8 taskId, u8 memberIndex)
{
    u16 scrollOffset;
    u16 selectedRow;
    u16 species;
    s16 index;

    species = DnaSamples_GetClassMember(gTasks[taskId].tSelectedClass, (s16)memberIndex);
    index = DnaSamples_GetIndex(species);
    if (species == SPECIES_NONE || index < 0 || !DnaSamples_IsDiscovered((u8)index))
        return;

    ListMenuGetScrollAndRow(gTasks[taskId].tMenuTaskId, &scrollOffset, &selectedRow);
    DestroyListMenuTask(gTasks[taskId].tMenuTaskId, NULL, NULL);
    gTasks[taskId].tMenuTaskId = TASK_NONE;
    gTasks[taskId].tSpeciesScroll = scrollOffset;
    gTasks[taskId].tSpeciesRow = selectedRow;
    gTasks[taskId].tDetailMember = memberIndex;
    gTasks[taskId].tScreen = SCREEN_DETAILS;
    gTasks[taskId].tFooterMessageTimer = 0;

    PrintDetailsHeader(species);
    PrintDetailsBody(species);
    PrintDetailsFooter();
    CopyWindowToVram(WINDOW_HEADER, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_LIST, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
    CreateDetailsIcon(taskId, species);
}

static void ReturnToSpeciesList(u8 taskId)
{
    DestroyDetailsIcon(taskId);
    gTasks[taskId].tScreen = SCREEN_SPECIES;
    gTasks[taskId].tFooterMessageTimer = 0;
    PrintSpeciesHeader(gTasks[taskId].tSelectedClass);
    PrintFooterHint();
    CopyWindowToVram(WINDOW_HEADER, COPYWIN_FULL);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
    gTasks[taskId].tMenuTaskId = InitSpeciesList(gTasks[taskId].tSelectedClass,
                                                gTasks[taskId].tSpeciesScroll,
                                                gTasks[taskId].tSpeciesRow);
}

static void CreateDetailsIcon(u8 taskId, u16 species)
{
    gTasks[taskId].tIconSpriteId = SPRITE_NONE;
    LoadMonIconPalettePersonality(species, DETAIL_ICON_PERSONALITY);
    gTasks[taskId].tIconSpriteId = CreateMonIcon(species, SpriteCB_MonIcon,
                                                DETAIL_ICON_X, DETAIL_ICON_Y, 0,
                                                DETAIL_ICON_PERSONALITY);
    if (gTasks[taskId].tIconSpriteId != SPRITE_NONE)
        gSprites[gTasks[taskId].tIconSpriteId].oam.priority = 0;
}

static void DestroyDetailsIcon(u8 taskId)
{
    if (gTasks[taskId].tIconSpriteId != SPRITE_NONE)
    {
        FreeAndDestroyMonIconSprite(&gSprites[gTasks[taskId].tIconSpriteId]);
        gTasks[taskId].tIconSpriteId = SPRITE_NONE;
    }
    FreeMonIconPalettes();
}

static void Task_DnaSamplesFadeOut(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        DestroyDetailsIcon(taskId);
        if (gTasks[taskId].tMenuTaskId != TASK_NONE)
            DestroyListMenuTask(gTasks[taskId].tMenuTaskId, NULL, NULL);
        FreeAllWindowBuffers();
        DestroyTask(taskId);
        SetMainCallback2(CB2_ReturnToFieldFadeFromBlack);
    }
}

static void PrintHeader(void)
{
    FillWindowPixelBuffer(WINDOW_HEADER, PIXEL_FILL(TEXT_COLOR_BG));
    PrintLine(WINDOW_HEADER, COMPOUND_STRING("DNA SAMPLES"), 64, 0);

    StringCopy(gStringVar1, COMPOUND_STRING("DISCOVERED  "));
    ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetDiscoveredCount(), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    StringAppend(gStringVar1, COMPOUND_STRING(" / "));
    ConvertIntToDecimalStringN(gStringVar2, DNA_SAMPLE_COUNT, STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    PrintLine(WINDOW_HEADER, gStringVar1, 8, 16);

    StringCopy(gStringVar1, COMPOUND_STRING("RENOWN  "));
    FormatRenown(gStringVar2, Renown_Get());
    StringAppend(gStringVar1, gStringVar2);
    PrintLine(WINDOW_HEADER, gStringVar1, 8, 32);
}

static void PrintSpeciesHeader(u8 renownClass)
{
    FillWindowPixelBuffer(WINDOW_HEADER, PIXEL_FILL(TEXT_COLOR_BG));

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return;

    PrintLine(WINDOW_HEADER, sClassNames[renownClass], 8, 0);

    StringCopy(gStringVar1, COMPOUND_STRING("DISCOVERED  "));
    ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetClassDiscoveredCount(renownClass), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    StringAppend(gStringVar1, COMPOUND_STRING(" / "));
    ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetClassCount(renownClass), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    PrintLine(WINDOW_HEADER, gStringVar1, 8, 16);
}

static void PrintDetailsHeader(u16 species)
{
    s16 index = DnaSamples_GetIndex(species);

    FillWindowPixelBuffer(WINDOW_HEADER, PIXEL_FILL(TEXT_COLOR_BG));
    PrintLine(WINDOW_HEADER, GetSpeciesName(species), 8, 0);

    if (index >= 0)
    {
        StringCopy(gStringVar1, COMPOUND_STRING("No. "));
        ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetEntry((u8)index)->dexNum,
                                   STR_CONV_MODE_LEADING_ZEROS, 4);
        StringAppend(gStringVar1, gStringVar2);
        PrintLine(WINDOW_HEADER, gStringVar1, 8, 16);
    }
}

static void PrintDetailsBody(u16 species)
{
    s16 index = DnaSamples_GetIndex(species);
    u8 renownClass;

    FillWindowPixelBuffer(WINDOW_LIST, PIXEL_FILL(TEXT_COLOR_BG));

    if (index < 0 || !DnaSamples_IsDiscovered((u8)index))
        return;

    renownClass = DnaSamples_GetRenownClass((u8)index);
    StringCopy(gStringVar1, COMPOUND_STRING("CLASS: "));
    if (renownClass < DNA_SAMPLE_RENOWN_CLASS_COUNT)
        StringAppend(gStringVar1, sClassNames[renownClass]);
    PrintLine(WINDOW_LIST, gStringVar1, DETAIL_TEXT_X, 8);

    StringCopy(gStringVar1, COMPOUND_STRING("FIRST REWARD: "));
    FormatRenown(gStringVar2, DnaSamples_GetRenownReward((u8)index));
    StringAppend(gStringVar1, gStringVar2);
    PrintLine(WINDOW_LIST, gStringVar1, DETAIL_TEXT_X, 24);

    StringCopy(gStringVar1, COMPOUND_STRING("STATUS: "));
    if (DnaSamples_IsDefeated((u8)index))
        StringAppend(gStringVar1, COMPOUND_STRING("DEFEATED"));
    else
        StringAppend(gStringVar1, COMPOUND_STRING("DISCOVERED"));
    PrintLine(WINDOW_LIST, gStringVar1, DETAIL_TEXT_X, 40);
}

static void PrintDetailsFooter(void)
{
    FillWindowPixelBuffer(WINDOW_FOOTER, PIXEL_FILL(TEXT_COLOR_BG));
    PrintLine(WINDOW_FOOTER, COMPOUND_STRING("B: BACK"), 8, 0);
}

static void PrintFooterHint(void)
{
    FillWindowPixelBuffer(WINDOW_FOOTER, PIXEL_FILL(TEXT_COLOR_BG));
    PrintLine(WINDOW_FOOTER, COMPOUND_STRING("A: SELECT    B: BACK"), 8, 0);
}

static void ShowNoSampleMessage(u8 taskId)
{
    FillWindowPixelBuffer(WINDOW_FOOTER, PIXEL_FILL(TEXT_COLOR_BG));
    PrintLine(WINDOW_FOOTER, COMPOUND_STRING("NO SAMPLE YET."), 8, 0);
    CopyWindowToVram(WINDOW_FOOTER, COPYWIN_FULL);
    gTasks[taskId].tFooterMessageTimer = FOOTER_MESSAGE_FRAMES;
}

static bool32 IsClassMemberDiscovered(u8 renownClass, s16 memberIndex)
{
    u16 species = DnaSamples_GetClassMember(renownClass, memberIndex);
    s16 index;

    if (species == SPECIES_NONE)
        return FALSE;

    index = DnaSamples_GetIndex(species);
    return (index >= 0) && DnaSamples_IsDiscovered((u8)index);
}

static u8 InitClassList(u8 selectedClass)
{
    struct ListMenuTemplate template = {0};
    u8 i;

    for (i = 0; i < DNA_SAMPLE_RENOWN_CLASS_COUNT; i++)
    {
        sListItems[i].name = sClassNames[i];
        sListItems[i].id = i;
        BuildClassCount(i);
    }

    template.items = sListItems;
    template.moveCursorFunc = ListMenuDefaultCursorMoveFunc;
    template.itemPrintFunc = PrintClassCounts;
    template.totalItems = DNA_SAMPLE_RENOWN_CLASS_COUNT;
    template.maxShowed = DNA_SAMPLE_RENOWN_CLASS_COUNT;
    template.windowId = WINDOW_LIST;
    template.header_X = 0;
    template.item_X = 8;
    template.cursor_X = 0;
    template.upText_Y = 0;
    template.cursorPal = TEXT_COLOR_FG;
    template.fillValue = TEXT_COLOR_BG;
    template.cursorShadowPal = TEXT_COLOR_SHADOW;
    template.lettersSpacing = 1;
    template.itemVerticalPadding = 0;
    template.scrollMultiple = LIST_NO_MULTIPLE_SCROLL;
    template.fontId = FONT_NORMAL;
    template.cursorKind = CURSOR_BLACK_ARROW;

    return ListMenuInit(&template, 0, selectedClass);
}

static u8 InitSpeciesList(u8 renownClass, u16 scrollOffset, u16 selectedRow)
{
    struct ListMenuTemplate template = {0};
    u16 count = DnaSamples_GetClassCount(renownClass);
    u16 i;

    if (count > DNA_SAMPLE_COUNT)
        count = DNA_SAMPLE_COUNT;

    sSpeciesListClass = renownClass;

    for (i = 0; i < count; i++)
    {
        u16 species = DnaSamples_GetClassMember(renownClass, (s16)i);

        sSpeciesListItems[i].name = IsClassMemberDiscovered(renownClass, (s16)i)
                                ? GetSpeciesName(species)
                                : sHiddenSpeciesName;
        sSpeciesListItems[i].id = i;
    }

    template.items = sSpeciesListItems;
    template.moveCursorFunc = ListMenuDefaultCursorMoveFunc;
    template.itemPrintFunc = PrintSpeciesDexNum;
    template.totalItems = count;
    template.maxShowed = SPECIES_ROWS_VISIBLE;
    template.windowId = WINDOW_LIST;
    template.header_X = 0;
    template.item_X = 8;
    template.cursor_X = 0;
    template.upText_Y = 0;
    template.cursorPal = TEXT_COLOR_FG;
    template.fillValue = TEXT_COLOR_BG;
    template.cursorShadowPal = TEXT_COLOR_SHADOW;
    template.lettersSpacing = 1;
    template.itemVerticalPadding = 0;
    template.scrollMultiple = LIST_NO_MULTIPLE_SCROLL;
    template.fontId = FONT_NORMAL;
    template.cursorKind = CURSOR_BLACK_ARROW;
    template.textNarrowWidth = SPECIES_NAME_WIDTH;

    return ListMenuInit(&template, scrollOffset, selectedRow);
}

static void BuildClassCount(u8 renownClass)
{
    gStringVar1[0] = EOS;
    ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetClassDiscoveredCount(renownClass), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    StringAppend(gStringVar1, COMPOUND_STRING(" / "));
    ConvertIntToDecimalStringN(gStringVar2, DnaSamples_GetClassCount(renownClass), STR_CONV_MODE_LEFT_ALIGN, 3);
    StringAppend(gStringVar1, gStringVar2);
    StringCopy(sClassCounts[renownClass], gStringVar1);
}

// Renown is a 24-bit value, so at most eight digits and two commas.
static void FormatRenown(u8 *dst, u32 value)
{
    u8 digits[8];
    u8 count = 0;
    u8 i;
    u8 out = 0;

    if (value == 0)
    {
        dst[0] = CHAR_0;
        dst[1] = EOS;
        return;
    }

    while (value != 0)
    {
        digits[count++] = CHAR_0 + (value % 10);
        value /= 10;
    }

    for (i = count; i > 0; i--)
    {
        dst[out++] = digits[i - 1];
        if (i > 1 && (i - 1) % 3 == 0)
            dst[out++] = CHAR_COMMA;
    }

    dst[out] = EOS;
}

static void PrintLine(u8 windowId, const u8 *text, u8 x, u8 y)
{
    u8 color[3] = {TEXT_COLOR_BG, TEXT_COLOR_FG, TEXT_COLOR_SHADOW};

    AddTextPrinterParameterized4(windowId, FONT_NORMAL, x, y, 1, 0, color, TEXT_SKIP_DRAW, text);
}

static void PrintClassCounts(u8 windowId, u32 itemId, u8 y)
{
    u8 color[3] = {TEXT_COLOR_BG, TEXT_COLOR_FG, TEXT_COLOR_SHADOW};

    if (itemId >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return;

    AddTextPrinterParameterized4(windowId, FONT_NORMAL, CLASS_COUNT_X, y, 1, 0, color, TEXT_SKIP_DRAW, sClassCounts[itemId]);
}

static void PrintSpeciesDexNum(u8 windowId, u32 itemId, u8 y)
{
    u8 color[3] = {TEXT_COLOR_BG, TEXT_COLOR_FG, TEXT_COLOR_SHADOW};
    const u8 *text = COMPOUND_STRING("----");
    u8 buffer[8];

    if (itemId >= DnaSamples_GetClassCount(sSpeciesListClass))
        return;

    if (IsClassMemberDiscovered(sSpeciesListClass, (s16)itemId))
    {
        u16 species = DnaSamples_GetClassMember(sSpeciesListClass, (s16)itemId);
        s16 index = DnaSamples_GetIndex(species);

        if (index >= 0)
        {
            ConvertIntToDecimalStringN(buffer, DnaSamples_GetEntry((u8)index)->dexNum, STR_CONV_MODE_LEADING_ZEROS, 4);
            text = buffer;
        }
    }

    AddTextPrinterParameterized4(windowId, FONT_NORMAL, SPECIES_DEX_X, y, 1, 0, color, TEXT_SKIP_DRAW, text);
}
