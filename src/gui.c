// Copyright (c) 2025 Aleksandr Bocharov
// SPDX-License-Identifier: MIT
// 2026-12-11
// https://github.com/Aleksandr3Bocharov/refalabbrainfuck

//====================================================================
// Модуль "gui" (GUI raygui raylib версия)
//====================================================================

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "raylib.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui/raygui.h"
#undef RAYGUI_IMPLEMENTATION

#define GUI_WINDOW_FILE_DIALOG_IMPLEMENTATION
#include "raygui/gui_window_file_dialog.h"

#include "gui.h"
#include "embedded.h"

static const int screenWidth = 1024;
static const int screenHeight = 360;

static int errorsViewScrollIndex = 0;

static Font cyrillicFont;

static GuiWindowFileDialogState fileDialogState;

static void set_Style(void)
{
    GuiSetFont(cyrillicFont);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 20);
    GuiSetStyle(LISTVIEW, TEXT_ALIGNMENT, TEXT_ALIGN_LEFT);
}

// The font DejaVu Sans and the texts of the licenses are embedded in the program (embedded.h is made by fonts/embed_font.c),
// so the program needs no files at run time. The font is built from the embedded table of the glyphs and the embedded atlas
// (PNG in Base64) in the same way as raylib builds a font from a .fnt file.
static Font load_CyrillicFont(void)
{
    int pngSize = 0;
    unsigned char *const png = DecodeDataBase64((const unsigned char *)embeddedFontAtlas, &pngSize);
    const Image atlas = LoadImageFromMemory(".png", png, pngSize);
    MemFree(png);
    if (atlas.data == NULL)
        return GetFontDefault();
    Font font = {0};
    font.baseSize = embeddedFontBaseSize;
    font.glyphCount = embeddedFontGlyphCount;
    font.glyphPadding = 0;
    font.texture = LoadTextureFromImage(atlas);
    font.recs = (Rectangle *)MemAlloc((unsigned int)embeddedFontGlyphCount * (unsigned int)sizeof(Rectangle));
    font.glyphs = (GlyphInfo *)MemAlloc((unsigned int)embeddedFontGlyphCount * (unsigned int)sizeof(GlyphInfo));
    for (int i = 0; i < embeddedFontGlyphCount; i++)
    {
        const T_EMBEDDED_GLYPH *const glyph = &embeddedFontGlyphs[i];
        font.recs[i] = (Rectangle){(float)glyph->x, (float)glyph->y, (float)glyph->width, (float)glyph->height};
        font.glyphs[i].value = glyph->value;
        font.glyphs[i].offsetX = glyph->offsetX;
        font.glyphs[i].offsetY = glyph->offsetY;
        font.glyphs[i].advanceX = glyph->advanceX;
        font.glyphs[i].image = ImageFromImage(atlas, font.recs[i]);
    }
    UnloadImage(atlas);
    return font;
}

// The texts of the licenses, as lines: the license of the program, the thanks to raylib and raygui and the license of the font.
static char *licenseText = NULL;
static const char **licenseLines = NULL;
static int licenseLineCount = 0;

static void license_Prepare(void)
{
    if (licenseText != NULL)
        return;
    const char *const programHeader = "Программа RefalABBrainfuck распространяется по лицензии MIT:\n\n";
    const char *const thanks = "\nВ программе используются raylib и raygui (лицензия zlib/libpng, Ramon Santamaria).\n";
    const char *const fontHeader = "\nШрифт DejaVu Sans встроен в программу. Лицензия шрифта:\n\n";
    const size_t size = strlen(programHeader) + strlen(embeddedLicenseProgram) + strlen(thanks) + strlen(fontHeader) + strlen(embeddedLicenseFont) + 1;
    licenseText = (char *)MemAlloc((unsigned int)size);
    snprintf(licenseText, size, "%s%s%s%s%s", programHeader, embeddedLicenseProgram, thanks, fontHeader, embeddedLicenseFont);
    licenseLineCount = 1;
    for (const char *c = licenseText; *c != '\0'; c++)
        if (*c == '\n')
            licenseLineCount++;
    licenseLines = (const char **)MemAlloc((unsigned int)licenseLineCount * (unsigned int)sizeof(const char *));
    int line = 0;
    licenseLines[line++] = licenseText;
    for (char *c = licenseText; *c != '\0'; c++)
        if (*c == '\n')
        {
            *c = '\0';
            licenseLines[line++] = c + 1;
        }
}

// The screen of the licenses (F1 on any screen of the program). The keys Up, Down, PageUp, PageDown and the wheel of
// the mouse scroll the text, F1, Esc and Enter close it. A low window is made higher while the licenses are shown.
static void license_Show(void)
{
    license_Prepare();
    const int windowHeight = GetScreenHeight();
    const int height = windowHeight < 600 ? 600 : windowHeight;
    if (height != windowHeight)
        SetWindowSize(screenWidth, height);
    const float fontSize = (float)cyrillicFont.baseSize + 1.0f;
    const float lineHeight = fontSize + 5.0f;
    const int visibleLines = (int)(((float)height - 70.0f) / lineHeight);
    const int lastFirstLine = licenseLineCount > visibleLines ? licenseLineCount - visibleLines : 0;
    int firstLine = 0;
    bool ready = false; // the key F1 that has opened the screen is still pressed in the first frame
    bool exitWindow = false;
    while (!exitWindow && !WindowShouldClose())
    {
        if (ready && (IsKeyPressed(KEY_F1) || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER)))
            exitWindow = true;
        if (IsKeyPressed(KEY_DOWN) || IsKeyPressedRepeat(KEY_DOWN))
            firstLine++;
        if (IsKeyPressed(KEY_UP) || IsKeyPressedRepeat(KEY_UP))
            firstLine--;
        if (IsKeyPressed(KEY_PAGE_DOWN) || IsKeyPressedRepeat(KEY_PAGE_DOWN))
            firstLine += visibleLines - 1;
        if (IsKeyPressed(KEY_PAGE_UP) || IsKeyPressedRepeat(KEY_PAGE_UP))
            firstLine -= visibleLines - 1;
        firstLine -= (int)(GetMouseWheelMove() * 3.0f);
        if (firstLine < 0)
            firstLine = 0;
        if (firstLine > lastFirstLine)
            firstLine = lastFirstLine;
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        for (int i = 0; i < visibleLines && firstLine + i < licenseLineCount; i++)
            DrawTextEx(cyrillicFont, licenseLines[firstLine + i], (Vector2){10.0f, 10.0f + lineHeight * (float)i}, fontSize, 1.0f, DARKGRAY);
        if (GuiButton((Rectangle){(float)screenWidth / 2.0f - 20.0f, (float)height - 50.0f, 40.0f, 30.0f}, "ОК"))
            exitWindow = true;
        EndDrawing();
        ready = true;
    }
    if (height != windowHeight)
        SetWindowSize(screenWidth, windowHeight);
}

// The first thing in the loop of every screen: F1 shows the licenses.
static void license_Check(void)
{
    if (IsKeyPressed(KEY_F1))
        license_Show();
}

// The hint in the right bottom corner of the main screens.
static void license_Hint(void)
{
    const char *const text = "F1 - лицензии";
    const float fontSize = (float)cyrillicFont.baseSize + 1.0f;
    const Vector2 size = MeasureTextEx(cyrillicFont, text, fontSize, 1.0f);
    DrawTextEx(cyrillicFont, text, (Vector2){(float)screenWidth - size.x - 10.0f, (float)screenHeight - size.y - 6.0f}, fontSize, 1.0f, GRAY);
}

void gui_Init(void)
{
    InitWindow(screenWidth, screenHeight, "Интерпретатор языка программирования Brainfuck на РефалАБ");
    SetExitKey(0);
    cyrillicFont = load_CyrillicFont();
    fileDialogState = InitGuiWindowFileDialog(GetWorkingDirectory());
    SetTargetFPS(60);
    set_Style();
}

void gui_Close(void)
{
    UnloadFont(cyrillicFont);
    MemFree(licenseLines);
    MemFree(licenseText);
    CloseWindow();
}

bool dialog_FileName(char *fileName, const char *open_Error, T_FILE_STATUS *file_Status)
{
    bool ok = false;
    bool exitWindow = false;
    const float sizeCyrillicFont = (float)cyrillicFont.baseSize + 1.0f;
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        if (fileDialogState.SelectFilePressed)
        {
            if (fileDialogState.fileNameText[0] != '\0')
            {
                strncpy(fileName, TextFormat("%s" PATH_SEPERATOR "%s", fileDialogState.dirPathText, fileDialogState.fileNameText), 256);
                *file_Status = OK;
            }
            fileDialogState.SelectFilePressed = false;
        }
        const bool cntrl_o = IsKeyPressed(KEY_O) && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL));
        const bool can_open = cntrl_o && !fileDialogState.windowActive;
        const bool cntrl_r = IsKeyPressed(KEY_R) && (IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL));
        const bool can_run = cntrl_r && !fileDialogState.windowActive;
        const bool enter = IsKeyPressed(KEY_ENTER);
        const bool can_select = enter && fileDialogState.windowActive;
        const bool escape = IsKeyPressed(KEY_ESCAPE);
        const bool can_cancel = escape && fileDialogState.windowActive;
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        DrawTextEx(cyrillicFont, "Программа ''RefalABBrainfuck'' интерпретирует код", (Vector2){10.0f, 20.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "на  языке программирования Brainfuck из исходного файла.", (Vector2){10.0f, 60.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        if (*file_Status == OK)
            DrawTextEx(cyrillicFont, "Открытие исходного файла", (Vector2){10.0f, 150.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        else
            DrawTextEx(cyrillicFont, "Исходный файл", (Vector2){10.0f, 150.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, TextFormat("''%s''", fileName), (Vector2){10.0f, 190.0f}, sizeCyrillicFont, 1.0f, GRAY);
        if (*file_Status == OK)
            DrawTextEx(cyrillicFont, "с кодом на языке программирования Brainfuck.", (Vector2){10.0f, 230.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        else if (*file_Status == NOT_EXIST)
            DrawTextEx(cyrillicFont, "не существует.", (Vector2){10.0f, 230.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        else
            DrawTextEx(cyrillicFont, TextFormat("не открыт. %s", open_Error), (Vector2){10.0f, 230.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        DrawTextEx(cyrillicFont, "Запуск интерпретатора кода на языке программирования Brainfuck.", (Vector2){10.0f, 320.0f}, sizeCyrillicFont, 1.0f, DARKGRAY);
        if (fileDialogState.windowActive)
            GuiLock();
        if (GuiButton((Rectangle){screenWidth / 2 - 250, 100, 500, 30}, GuiIconText(ICON_FILE_OPEN, "Открыть файл с исходником Brainfuck (Cntrl+O)")) || can_open)
            fileDialogState.windowActive = true;
        if (GuiButton((Rectangle){screenWidth / 2 - 230, 270, 460, 30}, "Запустить интерпретатор Brainfuck (Cntrl+R)") || can_run)
            if (*fileName != '\0' && *file_Status == OK)
            {
                ok = true;
                exitWindow = true;
            }
        GuiUnlock();
        GuiSetFont(GetFontDefault());
        GuiLoadStyleDefault();
        if (can_select)
        {
            fileDialogState.SelectFilePressed = true;
            fileDialogState.windowActive = false;
        }
        if (can_cancel)
            fileDialogState.windowActive = false;
        GuiWindowFileDialog(&fileDialogState);
        set_Style();
        license_Hint();
        EndDrawing();
    }
    return ok;
}

void view_Errors_Clear(void)
{
    errorsViewScrollIndex = 0;
}

bool view_Errors_Show(const char *errors)
{
    bool exitWindow = false;
    bool ok = false;
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        const bool enter = IsKeyPressed(KEY_ENTER);
        if (IsKeyPressed(KEY_DOWN))
            errorsViewScrollIndex++;
        if (IsKeyPressed(KEY_UP))
            errorsViewScrollIndex--;
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        GuiListView((Rectangle){10, 20, screenWidth - 20, screenHeight - 90}, errors, &errorsViewScrollIndex, NULL);
        if (GuiButton((Rectangle){screenWidth / 2 - 20, screenHeight - 50, 40, 30}, "ОК") || enter)
        {
            ok = true;
            exitWindow = true;
        }
        license_Hint();
        EndDrawing();
    }
    return ok;
}

bool dialog_Is_Exit(void)
{
    bool isExit = true;
    bool exitWindow = false;
    while (!exitWindow)
    {
        license_Check();
        exitWindow = WindowShouldClose();
        const bool enter = IsKeyPressed(KEY_ENTER);
        const bool escape = IsKeyPressed(KEY_ESCAPE);
        BeginDrawing();
        ClearBackground(GetColor((unsigned int)GuiGetStyle(DEFAULT, BACKGROUND_COLOR)));
        DrawRectangle(0, 0, screenWidth, screenHeight, Fade(RAYWHITE, 0.8f));
        int result = GuiMessageBox((Rectangle){screenWidth / 2 - 180, screenHeight / 2 - 50, 360, 100}, GuiIconText(ICON_EXIT, "Выход"), "Вы действительно хотите выйти?", "Да;Нет");
        if (result == 0 || result == 1 || result == 2 || enter || escape)
        {
            exitWindow = true;
            if (result == 0 || result == 2 || escape)
                isExit = false;
        }
        EndDrawing();
    }
    return isExit;
}
