#include "app.h"

const Theme g_themes[THEME_COUNT] = {
    {"Midnight", RGB(30,30,38), RGB(18,18,24), RGB(39,39,49), RGB(232,232,240), RGB(150,195,245), RGB(86,156,214), RGB(106,153,85), RGB(206,145,120), RGB(181,206,168), RGB(197,134,192), RGB(220,180,255), RGB(55,55,70), RGB(245,245,250)},
    {"Light",    RGB(255,255,255), RGB(246,247,250), RGB(232,235,240), RGB(35,39,46), RGB(25,75,130), RGB(0,92,170), RGB(35,125,70), RGB(160,65,35), RGB(130,80,160), RGB(145,55,145), RGB(130,60,170), RGB(215,220,230), RGB(30,35,45)},
    {"Ocean",    RGB(18,32,54), RGB(10,22,40), RGB(24,45,72), RGB(220,235,250), RGB(120,190,255), RGB(90,170,245), RGB(100,190,150), RGB(245,170,125), RGB(220,205,125), RGB(195,145,235), RGB(130,210,255), RGB(35,75,110), RGB(235,245,255)},
    {"Dracula",  RGB(40,42,54), RGB(32,34,44), RGB(52,55,70), RGB(248,248,242), RGB(189,190,220), RGB(189,147,249), RGB(80,220,160), RGB(255,121,198), RGB(241,250,140), RGB(139,233,253), RGB(255,184,108), RGB(68,71,90), RGB(248,248,242)},
    {"Nord",     RGB(46,52,64), RGB(39,44,55), RGB(59,66,82), RGB(236,239,244), RGB(136,192,208), RGB(129,161,193), RGB(163,190,140), RGB(208,135,112), RGB(235,203,139), RGB(180,142,173), RGB(143,188,187), RGB(67,76,94), RGB(236,239,244)},
    {"Forest",   RGB(24,39,32), RGB(15,28,22), RGB(34,54,43), RGB(225,240,226), RGB(155,210,165), RGB(130,190,120), RGB(125,175,115), RGB(225,170,115), RGB(220,205,130), RGB(190,150,205), RGB(180,220,150), RGB(45,70,55), RGB(235,245,230)},
    {"Sunset",   RGB(48,30,38), RGB(34,20,28), RGB(65,39,48), RGB(255,232,225), RGB(255,180,165), RGB(255,160,110), RGB(150,190,125), RGB(255,190,140), RGB(245,210,130), RGB(220,145,195), RGB(255,205,145), RGB(85,48,60), RGB(255,240,235)},
    {"Monokai",  RGB(39,40,34), RGB(29,30,26), RGB(52,53,45), RGB(248,248,242), RGB(166,226,46), RGB(249,38,114), RGB(117,113,94), RGB(230,219,116), RGB(174,129,255), RGB(102,217,239), RGB(166,226,46), RGB(65,66,55), RGB(248,248,242)},
    {"Purple",   RGB(35,24,48), RGB(25,17,36), RGB(49,34,65), RGB(244,235,255), RGB(210,180,255), RGB(190,145,255), RGB(130,190,150), RGB(255,155,195), RGB(255,215,130), RGB(120,210,245), RGB(225,175,255), RGB(76,48,100), RGB(250,240,255)}
};

void ApplyTheme(void) {
    const Theme *t = &g_themes[g_theme];
    if (g_editorBrush) DeleteObject(g_editorBrush);
    if (g_outputBrush) DeleteObject(g_outputBrush);
    if (g_windowBrush) DeleteObject(g_windowBrush);

    g_editorBg = t->editorBg;
    g_outputBg = t->outputBg;
    g_windowBg = t->windowBg;
    g_textColor = t->text;
    g_outputTextColor = t->outputText;
    g_buttonBg = t->buttonBg;
    g_buttonText = t->buttonText;
    g_gutterBg = t->windowBg;
    g_gutterText = t->outputText;
    g_editorBrush = CreateSolidBrush(g_editorBg);
    g_outputBrush = CreateSolidBrush(g_outputBg);
    g_windowBrush = CreateSolidBrush(g_windowBg);

    if (b_theme) {
        char label[80];
        wsprintfA(label, "Theme: %s", t->name);
        SetWindowTextA(b_theme, label);
    }
    if (g_main) InvalidateRect(g_main, NULL, TRUE);
    if (g_gutter) InvalidateRect(g_gutter, NULL, TRUE);
    if (g_editor) {
        SendMessageA(g_editor, EM_SETBKGNDCOLOR, 0, (LPARAM)g_editorBg);
        InvalidateRect(g_editor, NULL, TRUE);
    }
    if (g_output) InvalidateRect(g_output, NULL, TRUE);
    if (g_aiQuestion) InvalidateRect(g_aiQuestion, NULL, TRUE);
    if (g_aiAnswer) InvalidateRect(g_aiAnswer, NULL, TRUE);
    if (g_aiLabel) InvalidateRect(g_aiLabel, NULL, TRUE);
    if (g_status) InvalidateRect(g_status, NULL, TRUE);
    if (g_editorLabel) InvalidateRect(g_editorLabel, NULL, TRUE);
    if (g_outputLabel) InvalidateRect(g_outputLabel, NULL, TRUE);
    if (b_new) InvalidateRect(b_new, NULL, TRUE);
    if (b_open) InvalidateRect(b_open, NULL, TRUE);
    if (b_save) InvalidateRect(b_save, NULL, TRUE);
    if (b_compile) InvalidateRect(b_compile, NULL, TRUE);
    if (b_run) InvalidateRect(b_run, NULL, TRUE);
    if (b_theme) InvalidateRect(b_theme, NULL, TRUE);
    if (b_clear) InvalidateRect(b_clear, NULL, TRUE);
    if (b_ai) InvalidateRect(b_ai, NULL, TRUE);
    if (b_aiApply) InvalidateRect(b_aiApply, NULL, TRUE);
    if (b_aiLogin) InvalidateRect(b_aiLogin, NULL, TRUE);
    if (g_editor) HighlightSyntax();
}

void ChooseTheme(void) {
    HMENU menu = CreatePopupMenu();
    POINT pt;
    int i;
    if (!menu) return;
    for (i = 0; i < THEME_COUNT; ++i) {
        UINT flags = MF_STRING | (i == g_theme ? (MF_CHECKED | MF_RADIOCHECK) : 0);
        AppendMenuA(menu, flags, ID_THEME_BASE + i, g_themes[i].name);
    }
    GetCursorPos(&pt);
    TrackPopupMenu(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RIGHTBUTTON,
                   pt.x, pt.y, 0, g_main, NULL);
    DestroyMenu(menu);
}
