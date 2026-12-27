#include "app.h"

const char *LanguageName(Language language) {
    static const char *names[LANGUAGE_COUNT] = {"C", "C++", "Python", "Java"};
    return language >= LANG_C && language < LANGUAGE_COUNT ? names[language] : "C";
}

const char *LanguageExtension(Language language) {
    static const char *extensions[LANGUAGE_COUNT] = {".c", ".cpp", ".py", ".java"};
    return language >= LANG_C && language < LANGUAGE_COUNT ? extensions[language] : ".c";
}

Language LanguageFromPath(const char *path) {
    const char *dot = strrchr(path, '.');
    if (!dot) return LANG_C;
    if (_stricmp(dot, ".cpp") == 0 || _stricmp(dot, ".cc") == 0 ||
        _stricmp(dot, ".cxx") == 0 || _stricmp(dot, ".hpp") == 0) return LANG_CPP;
    if (_stricmp(dot, ".py") == 0) return LANG_PYTHON;
    if (_stricmp(dot, ".java") == 0) return LANG_JAVA;
    return LANG_C;
}

int PathMatchesLanguage(const char *path, Language language) {
    const char *dot = strrchr(path, '.');
    if (!dot) return 0;
    if (language == LANG_C) return _stricmp(dot, ".c") == 0 || _stricmp(dot, ".h") == 0;
    if (language == LANG_CPP)
        return _stricmp(dot, ".cpp") == 0 || _stricmp(dot, ".cc") == 0 ||
               _stricmp(dot, ".cxx") == 0 || _stricmp(dot, ".hpp") == 0;
    return _stricmp(dot, LanguageExtension(language)) == 0;
}

void SetLanguage(Language language) {
    char label[96];
    if (language < LANG_C || language >= LANGUAGE_COUNT) language = LANG_C;
    g_language = language;
    g_compiledSuccessfully = 0;
    if (g_languageCombo) SendMessageA(g_languageCombo, CB_SETCURSEL, (WPARAM)language, 0);
    if (g_editorLabel) {
        wsprintfA(label, "  EDITEUR %s", LanguageName(language));
        SetWindowTextA(g_editorLabel, label);
    }
    if (g_editor) HighlightSyntax();
    if (g_filename[0] && !PathMatchesLanguage(g_filename, language)) {
        char status[160];
        wsprintfA(status, "%s selectionne - utilisez Enregistrer pour choisir une extension %s.",
                  LanguageName(language), LanguageExtension(language));
        SetStatus(status);
    } else {
        char status[80];
        wsprintfA(status, "Langage : %s", LanguageName(language));
        SetStatus(status);
    }
}

void GetSourceDirectory(char *directory, size_t size) {
    char *slash1, *slash2, *slash;
    lstrcpynA(directory, g_filename, (int)size);
    slash1 = strrchr(directory, '\\');
    slash2 = strrchr(directory, '/');
    slash = slash1;
    if (slash2 && (!slash1 || slash2 > slash1)) slash = slash2;
    if (slash) *slash = '\0';
    else lstrcpyA(directory, ".");
}

void GetJavaMainClass(char *name, size_t size) {
    const char *base1 = strrchr(g_filename, '\\');
    const char *base2 = strrchr(g_filename, '/');
    const char *base = base1;
    char *dot;
    if (base2 && (!base1 || base2 > base1)) base = base2;
    base = base ? base + 1 : g_filename;
    lstrcpynA(name, base, (int)size);
    dot = strrchr(name, '.');
    if (dot) *dot = '\0';
}

int SaveFile(void) {
    char path[MAX_PATH_LEN];
    OPENFILENAMEA ofn;
    DWORD len;
    if (g_filename[0] == '\0' || !PathMatchesLanguage(g_filename, g_language)) {
        ZeroMemory(&ofn, sizeof(ofn));
        ZeroMemory(path, sizeof(path));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = g_main;
        ofn.lpstrFilter =
            "Sources prises en charge (*.c;*.h;*.cpp;*.hpp;*.py;*.java)\0*.c;*.h;*.cpp;*.cc;*.cxx;*.hpp;*.py;*.java\0"
            "Tous les fichiers (*.*)\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = sizeof(path);
        ofn.lpstrDefExt = LanguageExtension(g_language) + 1;
        ofn.lpstrTitle = "Enregistrer le fichier source";
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        if (!GetSaveFileNameA(&ofn)) return 0;
        if (!PathMatchesLanguage(path, g_language)) {
            MessageBoxA(g_main, "L'extension choisie ne correspond pas au langage selectionne.",
                        "Extension incorrecte", MB_ICONWARNING);
            return 0;
        }
        lstrcpynA(g_filename, path, MAX_PATH_LEN);
    }

    len = (DWORD)GetWindowTextLengthA(g_editor);
    {
        char *buffer = (char*)malloc(len + 2);
        FILE *f;
        if (!buffer) return 0;
        GetWindowTextA(g_editor, buffer, len + 1);
        f = fopen(g_filename, "wb");
        if (!f) {
            MessageBoxA(g_main, "Impossible d'enregistrer ce fichier.", "Erreur", MB_ICONERROR);
            free(buffer);
            return 0;
        }
        fwrite(buffer, 1, len, f);
        fclose(f);
        free(buffer);
    }
    SetStatus("Fichier enregistre.");
    return 1;
}

void NewFile(void) {
    if (GetWindowTextLengthA(g_editor) > 0) {
        int answer = MessageBoxA(g_main, "Creer un nouveau fichier ? Pensez a enregistrer votre travail.",
                                 "Nouveau fichier", MB_YESNO | MB_ICONQUESTION);
        if (answer != IDYES) return;
    }
    SetWindowTextA(g_editor, "");
    g_filename[0] = '\0';
    {
        char title[128];
        wsprintfA(title, "MiniIDE - Nouveau fichier (%s)", LanguageName(g_language));
        SetWindowTextA(g_main, title);
    }
    ClearOutput();
    SetStatus("Nouveau fichier.");
}

void OpenSourceFile(void) {
    OPENFILENAMEA ofn;
    char path[MAX_PATH_LEN] = "";
    FILE *f;
    long size;
    char *buffer;

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_main;
    ofn.lpstrFilter =
        "Sources prises en charge (*.c;*.h;*.cpp;*.hpp;*.py;*.java)\0*.c;*.h;*.cpp;*.cc;*.cxx;*.hpp;*.py;*.java\0"
        "Tous les fichiers (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = sizeof(path);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (!GetOpenFileNameA(&ofn)) return;

    f = fopen(path, "rb");
    if (!f) {
        MessageBoxA(g_main, "Impossible d'ouvrir ce fichier.", "Erreur", MB_ICONERROR);
        return;
    }
    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    if (size < 0 || size > MAX_TEXT) {
        fclose(f);
        MessageBoxA(g_main, "Fichier trop volumineux pour cette version.", "Erreur", MB_ICONWARNING);
        return;
    }
    buffer = (char*)malloc((size_t)size + 1);
    if (!buffer) { fclose(f); return; }
    fread(buffer, 1, (size_t)size, f);
    buffer[size] = '\0';
    fclose(f);

    lstrcpynA(g_filename, path, MAX_PATH_LEN);
    SetLanguage(LanguageFromPath(path));
    SetWindowTextA(g_editor, buffer);
    free(buffer);
    SetWindowTextA(g_main, path);
    SetStatus("Fichier ouvert.");
}
