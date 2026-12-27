#include "app.h"

static int FindGcc(char *path, size_t pathSize);

static int FindTool(const char *name, char *path, size_t pathSize) {
    char executable[MAX_PATH_LEN];
    if (_snprintf(executable, sizeof(executable)-1, "%s.exe", name) < 0) return 0;
    executable[sizeof(executable)-1] = '\0';
    return SearchPathA(NULL, executable, NULL, (DWORD)pathSize, path, NULL) != 0;
}

static int FindPython(char *path, size_t pathSize) {
    char localAppData[MAX_PATH_LEN];
    DWORD length;
    length = GetEnvironmentVariableA("LOCALAPPDATA", localAppData, sizeof(localAppData));
    if (!length || length >= sizeof(localAppData)) return 0;
    if (_snprintf(path, pathSize, "%s\\Programs\\Python\\Python314\\python.exe", localAppData) >= 0 &&
        GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return 1;
    if (_snprintf(path, pathSize, "%s\\Programs\\Python\\Python313\\python.exe", localAppData) >= 0 &&
        GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return 1;
    return FindTool("python", path, pathSize);
}

static int FindGpp(char *path, size_t pathSize) {
    char gccPath[MAX_PATH_LEN];
    char localAppData[MAX_PATH_LEN];
    char *name;
    DWORD length;
    if (FindTool("clang++", path, pathSize)) return 1;
    length = GetEnvironmentVariableA("LOCALAPPDATA", localAppData, sizeof(localAppData));
    if (length && length < sizeof(localAppData) &&
        _snprintf(path, pathSize,
            "%s\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT.LLVM_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\clang++.exe",
            localAppData) >= 0 &&
        GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return 1;
    if (FindTool("g++", path, pathSize)) return 1;
    if (!FindGcc(gccPath, sizeof(gccPath))) return 0;
    lstrcpynA(path, gccPath, (int)pathSize);
    name = strrchr(path, '\\');
    if (!name) name = strrchr(path, '/');
    if (!name) return 0;
    lstrcpyA(name + 1, "g++.exe");
    return GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES;
}

static int FindJavaTool(const char *name, char *path, size_t pathSize) {
    static const char *knownBins[] = {
        "C:\\Program Files\\Microsoft\\jdk-21.0.13.103-hotspot\\bin",
        "C:\\Program Files\\Java\\jdk-21\\bin"
    };
    char executable[MAX_PATH_LEN];
    size_t i;
    if (FindTool(name, path, pathSize)) return 1;
    if (_snprintf(executable, sizeof(executable)-1, "%s.exe", name) < 0) return 0;
    executable[sizeof(executable)-1] = '\0';
    for (i = 0; i < sizeof(knownBins) / sizeof(knownBins[0]); ++i) {
        if (_snprintf(path, pathSize, "%s\\%s", knownBins[i], executable) >= 0 &&
            GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) return 1;
    }
    return 0;
}

static int PrepareBuildDirectory(const char *language) {
    char tempPath[MAX_PATH_LEN];
    char root[MAX_PATH_LEN];
    DWORD length = GetTempPathA(sizeof(tempPath), tempPath);
    if (length == 0 || length >= sizeof(tempPath)) return 0;
    if (_snprintf(root, sizeof(root)-1, "%sMiniIDE_%lu", tempPath,
                  (unsigned long)GetCurrentProcessId()) < 0) return 0;
    root[sizeof(root)-1] = '\0';
    CreateDirectoryA(root, NULL);
    if (_snprintf(g_buildDir, sizeof(g_buildDir)-1, "%s\\%s", root, language) < 0) return 0;
    g_buildDir[sizeof(g_buildDir)-1] = '\0';
    if (!CreateDirectoryA(g_buildDir, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return 0;
    return 1;
}

static void MakeExeName(void) {
    char *dot;
    lstrcpynA(g_exe, g_filename, MAX_PATH_LEN);
    dot = strrchr(g_exe, '.');
    if (dot) *dot = '\0';
    lstrcatA(g_exe, ".exe");
}

static DWORD RunCommand(const char *command, int showWindow) {
    SECURITY_ATTRIBUTES sa;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    HANDLE readPipe = NULL, writePipe = NULL;
    char buffer[2048];
    DWORD bytesRead, exitCode = 1;
    BOOL ok;

    ZeroMemory(&sa, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    if (!CreatePipe(&readPipe, &writePipe, &sa, 0)) {
        AppendOutput("Erreur : impossible de creer le canal de sortie.\r\n");
        return 1;
    }
    SetHandleInformation(readPipe, HANDLE_FLAG_INHERIT, 0);

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = showWindow ? SW_SHOW : SW_HIDE;
    si.hStdOutput = writePipe;
    si.hStdError = writePipe;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    ZeroMemory(&pi, sizeof(pi));
    {
        char cmdline[2 * MAX_PATH_LEN + 256];
        lstrcpynA(cmdline, command, sizeof(cmdline));
        ok = CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                            NULL, NULL, &si, &pi);
    }
    CloseHandle(writePipe);
    if (!ok) {
        AppendOutput("Impossible de lancer la commande. GCC est-il installe et dans le PATH ?\r\n");
        CloseHandle(readPipe);
        return 1;
    }

    while (ReadFile(readPipe, buffer, sizeof(buffer)-1, &bytesRead, NULL) && bytesRead > 0) {
        buffer[bytesRead] = '\0';
        AppendOutput(buffer);
    }
    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(readPipe);
    return exitCode;
}

static int FindGcc(char *path, size_t pathSize) {
    char found[MAX_PATH_LEN];
    static const char *knownPaths[] = {
        "C:\\Users\\ELBOUTAHRISoukaina\\AppData\\Local\\Microsoft\\WinGet\\Packages\\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\\mingw64\\bin\\gcc.exe",
        "C:\\msys64\\ucrt64\\bin\\gcc.exe",
        "C:\\msys64\\mingw64\\bin\\gcc.exe",
        "C:\\TDM-GCC-64\\bin\\gcc.exe",
        "C:\\MinGW\\bin\\gcc.exe"
    };
    size_t i;

    if (SearchPathA(NULL, "gcc.exe", NULL, sizeof(found), found, NULL)) {
        lstrcpynA(path, found, (int)pathSize);
        return 1;
    }

    for (i = 0; i < sizeof(knownPaths) / sizeof(knownPaths[0]); ++i) {
        DWORD attrs = GetFileAttributesA(knownPaths[i]);
        if (attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
            lstrcpynA(path, knownPaths[i], (int)pathSize);
            return 1;
        }
    }
    return 0;
}

void CompileProgram(void) {
    char command[2 * MAX_PATH_LEN + 256];
    char compilerPath[MAX_PATH_LEN];
    DWORD result;
    if (!SaveFile()) {
        SetStatus("Compilation annulee : enregistrez d'abord le fichier.");
        return;
    }
    ClearOutput();
    g_compiledSuccessfully = 0;

    if (g_language == LANG_C || g_language == LANG_CPP) {
        int found = g_language == LANG_C
            ? FindGcc(compilerPath, sizeof(compilerPath))
            : FindGpp(compilerPath, sizeof(compilerPath));
        const char *compilerOptions = "-Wall -Wextra -fmax-errors=1 -fno-diagnostics-show-caret";
        if (!found) {
            AppendOutput(g_language == LANG_C
                ? "[ERREUR] GCC introuvable. Installez MinGW/WinLibs.\r\n"
                : "[ERREUR] G++ introuvable. Installez MinGW/WinLibs.\r\n");
            SetStatus("Compilateur C/C++ introuvable.");
            return;
        }
        MakeExeName();
        if (g_language == LANG_CPP) {
            const char *compilerName = strrchr(compilerPath, '\\');
            if (!compilerName) compilerName = strrchr(compilerPath, '/');
            compilerName = compilerName ? compilerName + 1 : compilerPath;
            compilerOptions = _stricmp(compilerName, "clang++.exe") == 0
                ? "-std=c++17 -Wall -Wextra -ferror-limit=1 -fno-caret-diagnostics -static -pthread"
                : "-std=c++17 -Wall -Wextra -fmax-errors=1 -fno-diagnostics-show-caret -static -pthread";
        }
        _snprintf(command, sizeof(command)-1, "\"%s\" %s \"%s\" -o \"%s\"",
                  compilerPath, compilerOptions, g_filename, g_exe);
    } else if (g_language == LANG_PYTHON) {
        if (!FindPython(compilerPath, sizeof(compilerPath))) {
            AppendOutput("[ERREUR] Python introuvable. Installez Python 3 et redemarrez l'IDE.\r\n");
            SetStatus("Python introuvable.");
            return;
        }
        _snprintf(command, sizeof(command)-1, "\"%s\" -m py_compile \"%s\"",
                  compilerPath, g_filename);
    } else if (g_language == LANG_JAVA) {
        if (!FindJavaTool("javac", compilerPath, sizeof(compilerPath))) {
            AppendOutput("[ERREUR] JDK Java introuvable. Installez un JDK et redemarrez l'IDE.\r\n");
            SetStatus("JDK Java introuvable.");
            return;
        }
        if (!PrepareBuildDirectory("java")) {
            AppendOutput("[ERREUR] Impossible de preparer le dossier temporaire Java.\r\n");
            SetStatus("Preparation Java echouee.");
            return;
        }
        GetJavaMainClass(g_javaMainClass, sizeof(g_javaMainClass));
        _snprintf(command, sizeof(command)-1,
            "\"%s\" -encoding UTF-8 -d \"%s\" \"%s\"",
            compilerPath, g_buildDir, g_filename);
    }
    command[sizeof(command)-1] = '\0';
    SetStatus("Compilation en cours...");
    {
        char status[96];
        wsprintfA(status, "Compilation %s en cours...", LanguageName(g_language));
        SetStatus(status);
    }
    g_compilerLogLength = 0;
    g_compilerLog[0] = '\0';
    g_captureCompiler = 1;
    result = RunCommand(command, 0);
    g_captureCompiler = 0;
    if (result == 0) {
        g_compiledSuccessfully = 1;
        g_compiledLanguage = g_language;
        AppendOutput("[OK] COMPILATION REUSSIE\r\nCliquez sur Executer pour lancer le programme.\r\n");
        {
            char status[96];
            wsprintfA(status, "Compilation %s reussie.", LanguageName(g_language));
            SetStatus(status);
        }
    } else {
        AppendOutput("[ECHEC] COMPILATION ECHOUEE\r\n");
        if (g_language == LANG_C || g_language == LANG_CPP)
            PrintSimpleDiagnostic(g_compilerLog);
        else if (g_compilerLogLength)
            AppendOutput(g_compilerLog);
        else
            AppendOutput("Le compilateur n'a fourni aucun detail.\r\n");
        SetStatus("Compilation echouee : consultez le diagnostic.");
    }
}

void RunProgram(void) {
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    char command[3 * MAX_PATH_LEN + 512];
    char workDir[MAX_PATH_LEN];
    char application[MAX_PATH_LEN];
    char arguments[2 * MAX_PATH_LEN + 128] = "";

    if (g_filename[0] == '\0') {
        MessageBoxA(g_main, "Enregistrez d'abord le fichier source.", "Execution", MB_ICONINFORMATION);
        return;
    }
    if (!g_compiledSuccessfully || g_compiledLanguage != g_language) {
        MessageBoxA(g_main, "La compilation n'a pas reussi. Cliquez d'abord sur Compiler.",
                    "Execution", MB_ICONINFORMATION);
        return;
    }
    GetSourceDirectory(workDir, sizeof(workDir));
    if (g_language == LANG_C || g_language == LANG_CPP) {
        MakeExeName();
        if (GetFileAttributesA(g_exe) == INVALID_FILE_ATTRIBUTES) {
            MessageBoxA(g_main, "Executable introuvable. Recompilez le programme.",
                        "Execution", MB_ICONWARNING);
            g_compiledSuccessfully = 0;
            return;
        }
        lstrcpynA(application, g_exe, (int)sizeof(application));
    } else if (g_language == LANG_PYTHON) {
        if (!FindPython(application, sizeof(application))) {
            MessageBoxA(g_main, "Python est introuvable. Installez Python puis recompilez.",
                        "Execution", MB_ICONERROR);
            return;
        }
        _snprintf(arguments, sizeof(arguments)-1, "-u \"%s\"", g_filename);
    } else if (g_language == LANG_JAVA) {
        if (!FindJavaTool("java", application, sizeof(application))) {
            MessageBoxA(g_main, "Java est introuvable. Installez un JDK puis recompilez.",
                        "Execution", MB_ICONERROR);
            return;
        }
        _snprintf(arguments, sizeof(arguments)-1, "-cp \"%s\" %s",
                  g_buildDir, g_javaMainClass);
    }
    arguments[sizeof(arguments)-1] = '\0';
    if (arguments[0])
        _snprintf(command, sizeof(command)-1, "cmd.exe /D /Q /K \"\"%s\" %s\"", application, arguments);
    else
        _snprintf(command, sizeof(command)-1, "cmd.exe /D /Q /K \"\"%s\"\"", application);
    command[sizeof(command)-1] = '\0';
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessA(NULL, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE,
                        NULL, workDir, &si, &pi)) {
        AppendOutput("[ERREUR] Impossible d'ouvrir le terminal d'execution.\r\n");
        SetStatus("Echec de l'execution.");
        return;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    AppendOutput("[OK] Programme lance dans un terminal. Entrez les valeurs demandees.\r\n");
    {
        char status[96];
        wsprintfA(status, "Programme %s lance dans un terminal.", LanguageName(g_language));
        SetStatus(status);
    }
}
