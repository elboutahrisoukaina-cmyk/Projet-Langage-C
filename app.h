#ifndef PROJECT1_APP_H
#define PROJECT1_APP_H

#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <commdlg.h>
#include <richedit.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <process.h>

#ifndef MF_RADIOCHECK
#define MF_RADIOCHECK 0x00000200L
#endif

#define ID_EDITOR       101
#define ID_OUTPUT       102
#define ID_GUTTER       103
#define ID_NEW          201
#define ID_OPEN         202
#define ID_SAVE         203
#define ID_COMPILE      204
#define ID_RUN          205
#define ID_THEME        206
#define ID_CLEAR        207
#define ID_AI_ANALYZE   208
#define ID_AI_APPLY     209
#define ID_AI_LOGIN     210
#define ID_LANGUAGE     211
#define ID_THEME_BASE   300
#define WM_COPILOT_DONE (WM_APP + 1)

#define MAX_TEXT 200000
#define MAX_PATH_LEN 1024
#define LANGUAGE_COUNT 4
#define THEME_COUNT 9
#define COPILOT_RESPONSE_SIZE (512 * 1024)
#define COPILOT_TIMEOUT_MS 180000

typedef enum {
    LANG_C,
    LANG_CPP,
    LANG_PYTHON,
    LANG_JAVA
} Language;

typedef struct {
    const char *name;
    COLORREF editorBg, outputBg, windowBg, text, outputText;
    COLORREF keyword, comment, stringColor, numberColor, preproc;
    COLORREF functionColor, buttonBg, buttonText;
} Theme;

extern HINSTANCE g_instance;
extern HMODULE g_richedit;
extern HWND g_main, g_editor, g_output, g_status, g_gutter;
extern HWND g_editorLabel, g_outputLabel, g_aiLabel, g_aiQuestion, g_aiAnswer;
extern HWND g_languageCombo;
extern WNDPROC g_oldGutterProc;
extern HWND b_new, b_open, b_save, b_compile, b_run, b_theme, b_clear;
extern HWND b_ai, b_aiApply, b_aiLogin;
extern char g_filename[MAX_PATH_LEN];
extern char g_exe[MAX_PATH_LEN];
extern char g_buildDir[MAX_PATH_LEN];
extern char g_javaMainClass[MAX_PATH_LEN];
extern Language g_language, g_compiledLanguage;
extern int g_theme;
extern HFONT g_font, g_uiFont, g_statusFont;
extern HBRUSH g_editorBrush, g_outputBrush, g_windowBrush;
extern COLORREF g_textColor, g_outputTextColor;
extern COLORREF g_editorBg, g_outputBg, g_windowBg;
extern COLORREF g_buttonBg, g_buttonText, g_gutterBg, g_gutterText;
extern int g_captureCompiler;
extern char g_compilerLog[65536];
extern size_t g_compilerLogLength;
extern int g_compiledSuccessfully;
extern int g_copilotConsent, g_copilotRunning, g_copilotProposalStale;
extern DWORD g_editorRevision;
extern const Theme g_themes[THEME_COUNT];

void SetStatus(const char *text);
void ApplyTheme(void);
void ChooseTheme(void);
void AppendOutput(const char *text);
void ClearOutput(void);
void PrintSimpleDiagnostic(const char *compilerText);
void HighlightSyntax(void);
LRESULT CALLBACK GutterProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

const char *LanguageName(Language language);
const char *LanguageExtension(Language language);
Language LanguageFromPath(const char *path);
int PathMatchesLanguage(const char *path, Language language);
void GetSourceDirectory(char *directory, size_t size);
void GetJavaMainClass(char *name, size_t size);
void SetLanguage(Language language);
int SaveFile(void);
void NewFile(void);
void OpenSourceFile(void);

void CompileProgram(void);
void RunProgram(void);

void AskCopilot(void);
void ApplyCopilotCode(void);
void StartCopilotLogin(void);

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

#endif
