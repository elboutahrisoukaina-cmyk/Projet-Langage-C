#include "app.h"

static void ColorRange(LONG start, LONG end, COLORREF color, int bold) {
    CHARRANGE range;
    CHARFORMAT2A fmt;
    if (end <= start) return;
    range.cpMin = start;
    range.cpMax = end;
    SendMessageA(g_editor, EM_EXSETSEL, 0, (LPARAM)&range);
    ZeroMemory(&fmt, sizeof(fmt));
    fmt.cbSize = sizeof(fmt);
    fmt.dwMask = CFM_COLOR | CFM_BOLD;
    fmt.crTextColor = color;
    fmt.dwEffects = bold ? CFE_BOLD : 0;
    SendMessageA(g_editor, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&fmt);
}

static int IsWordChar(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

static int IsKeyword(const char *word) {
    static const char *cWords[] = {
        "auto","break","case","char","const","continue","default",
        "do","double","else","enum","extern","float","for","goto",
        "if","int","long","register","return","short","signed",
        "sizeof","static","struct","switch","typedef","union","unsigned",
        "void","volatile","while","_Bool","_Complex","_Imaginary",
        "NULL","printf","scanf","FILE","malloc","free","main"
    };
    static const char *cppWords[] = {
        "alignas","alignof","and","asm","auto","bool","break","case","catch",
        "char","class","const","constexpr","continue","decltype","default",
        "delete","do","double","else","enum","explicit","export","extern",
        "false","float","for","friend","goto","if","inline","int","long",
        "namespace","new","noexcept","nullptr","operator","private","protected",
        "public","register","return","short","signed","sizeof","static","struct",
        "switch","template","this","throw","true","try","typedef","typename",
        "union","unsigned","using","virtual","void","volatile","while"
    };
    static const char *pythonWords[] = {
        "and","as","assert","async","await","break","class","continue","def",
        "del","elif","else","except","False","finally","for","from","global",
        "if","import","in","is","lambda","nonlocal","not","or","pass","raise",
        "return","True","try","while","with","yield","None"
    };
    static const char *javaWords[] = {
        "abstract","assert","boolean","break","byte","case","catch","char",
        "class","const","continue","default","do","double","else","enum",
        "extends","final","finally","float","for","if","implements","import",
        "instanceof","int","interface","long","native","new","package","private",
        "protected","public","return","short","static","super","switch","this",
        "throw","throws","try","void","volatile","while","true","false","null"
    };
    const char *const *words = cWords;
    size_t count = sizeof(cWords) / sizeof(cWords[0]);
    unsigned int i;
    if (g_language == LANG_CPP) {
        words = cppWords;
        count = sizeof(cppWords) / sizeof(cppWords[0]);
    } else if (g_language == LANG_PYTHON) {
        words = pythonWords;
        count = sizeof(pythonWords) / sizeof(pythonWords[0]);
    } else if (g_language == LANG_JAVA) {
        words = javaWords;
        count = sizeof(javaWords) / sizeof(javaWords[0]);
    }
    for (i = 0; i < count; ++i)
        if (strcmp(word, words[i]) == 0) return 1;
    return 0;
}

static int IsFunctionWord(const char *word) {
    return strcmp(word, "main") == 0 || strcmp(word, "printf") == 0 ||
           strcmp(word, "scanf") == 0 || strcmp(word, "malloc") == 0 ||
           strcmp(word, "free") == 0;
}

void HighlightSyntax(void) {
    int length, i, start;
    char *src;
    CHARRANGE saved;
    COLORREF normal, keyword, comment, stringColor, numberColor, preproc;
    if (!g_editor) return;
    length = GetWindowTextLengthA(g_editor);
    if (length < 0 || length > MAX_TEXT) return;
    src = (char*)malloc((size_t)length + 1);
    if (!src) return;
    GetWindowTextA(g_editor, src, length + 1);
    SendMessageA(g_editor, EM_EXGETSEL, 0, (LPARAM)&saved);

    normal = g_textColor;
    keyword = g_themes[g_theme].keyword;
    comment = g_themes[g_theme].comment;
    stringColor = g_themes[g_theme].stringColor;
    numberColor = g_themes[g_theme].numberColor;
    preproc = g_themes[g_theme].preproc;

    /* Reinitialise explicitement le format de tout le texte avant
       d'appliquer les couleurs token par token. Cela evite que le format
       d'une ancienne saisie reste applique apres une modification. */
    {
        CHARFORMAT2A baseFmt;
        ZeroMemory(&baseFmt, sizeof(baseFmt));
        baseFmt.cbSize = sizeof(baseFmt);
        baseFmt.dwMask = CFM_COLOR | CFM_BOLD;
        baseFmt.crTextColor = normal;
        baseFmt.dwEffects = 0;
        SendMessageA(g_editor, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&baseFmt);
    }

    i = 0;
    while (i < length) {
        if (g_language == LANG_PYTHON && src[i] == '#') {
            start = i++;
            while (i < length && src[i] != '\n') ++i;
            ColorRange(start, i, comment, 0);
        } else if (src[i] == '/' && i + 1 < length && src[i+1] == '/') {
            start = i; i += 2;
            while (i < length && src[i] != '\n') ++i;
            ColorRange(start, i, comment, 0);
        } else if (src[i] == '/' && i + 1 < length && src[i+1] == '*') {
            start = i; i += 2;
            while (i + 1 < length && !(src[i] == '*' && src[i+1] == '/')) ++i;
            if (i + 1 < length) i += 2; else i = length;
            ColorRange(start, i, comment, 0);
        } else if (src[i] == '"' || src[i] == '\'') {
            char quote = src[i];
            start = i++;
            while (i < length) {
                if (src[i] == '\\' && i + 1 < length) { i += 2; continue; }
                if (src[i++] == quote) break;
            }
            ColorRange(start, i, stringColor, 0);
        } else if (src[i] == '#' && (i == 0 || src[i-1] == '\n')) {
            start = i++;
            while (i < length && src[i] != '\n') ++i;
            ColorRange(start, i, preproc, 1);
        } else if (src[i] >= '0' && src[i] <= '9') {
            start = i++;
            while (i < length && (IsWordChar(src[i]) || src[i] == '.')) ++i;
            ColorRange(start, i, numberColor, 0);
        } else if ((src[i] >= 'a' && src[i] <= 'z') ||
                   (src[i] >= 'A' && src[i] <= 'Z') || src[i] == '_') {
            char word[128];
            start = i++;
            while (i < length && IsWordChar(src[i])) ++i;
            if (i - start < (int)sizeof(word)) {
                memcpy(word, src + start, (size_t)(i-start));
                word[i-start] = '\0';
                if (IsFunctionWord(word)) ColorRange(start, i, g_themes[g_theme].functionColor, 1);
                else if (IsKeyword(word)) ColorRange(start, i, keyword, 1);
            }
        } else ++i;
    }
    SendMessageA(g_editor, EM_EXSETSEL, 0, (LPARAM)&saved);
    free(src);
}

LRESULT CALLBACK GutterProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        int first, total, i;
        char number[16];
        HBRUSH brush = CreateSolidBrush(g_gutterBg);
        FillRect(hdc, &ps.rcPaint, brush);
        DeleteObject(brush);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, g_gutterText);
        SelectObject(hdc, g_font);
        GetClientRect(hwnd, &rc);
        first = (int)SendMessageA(g_editor, EM_GETFIRSTVISIBLELINE, 0, 0);
        total = (int)SendMessageA(g_editor, EM_GETLINECOUNT, 0, 0);

        /* Position reelle du debut de chaque ligne dans le controle RichEdit. */
        for (i = first; i < total; ++i) {
            LONG charIndex = (LONG)SendMessageA(g_editor, EM_LINEINDEX, i, 0);
            POINTL point;
            RECT lineRect;
            if (charIndex < 0) continue;
            SendMessageA(g_editor, EM_POSFROMCHAR, (WPARAM)&point, (LPARAM)charIndex);
            if (point.y >= rc.bottom) break;
            if (point.y < 0) continue;
            wsprintfA(number, "%d", i + 1);
            lineRect.left = 0;
            lineRect.right = rc.right - 5;
            lineRect.top = point.y;
            lineRect.bottom = point.y + 22;
            DrawTextA(hdc, number, -1, &lineRect, DT_RIGHT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    return CallWindowProcA(g_oldGutterProc, hwnd, msg, wParam, lParam);
}
