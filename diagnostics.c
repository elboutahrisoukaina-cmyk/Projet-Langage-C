#include "app.h"

void AppendOutput(const char *text) {
    if (g_captureCompiler) {
        size_t n = strlen(text);
        size_t available = sizeof(g_compilerLog) - g_compilerLogLength - 1;
        if (n > available) n = available;
        if (n > 0) {
            memcpy(g_compilerLog + g_compilerLogLength, text, n);
            g_compilerLogLength += n;
            g_compilerLog[g_compilerLogLength] = '\0';
        }
        return;
    }
    {
        int n = GetWindowTextLengthA(g_output);
        SendMessageA(g_output, EM_SETSEL, (WPARAM)n, (LPARAM)n);
        SendMessageA(g_output, EM_REPLACESEL, FALSE, (LPARAM)text);
        SendMessageA(g_output, EM_SCROLLCARET, 0, 0);
    }
}

void ClearOutput(void) {
    SetWindowTextA(g_output, "");
}

void PrintSimpleDiagnostic(const char *compilerText) {
    const char *line = compilerText;
    if (!compilerText || !*compilerText) {
        AppendOutput("[ERREUR] GCC n'a fourni aucun detail.\r\n");
        return;
    }

    /* On ne montre que la premiere vraie erreur : les suivantes sont
       souvent des consequences de la premiere (ex. point-virgule oublie). */
    while (*line) {
        const char *end = strchr(line, '\n');
        const char *kind = strstr(line, ": error: ");
        if (kind && (!end || kind < end)) {
            const char *location = strstr(line, ".c:");
            int sourceLine = 0;
            char output[1200];
            const char *message = kind + 9;

            if (location && location < kind) {
                const char *digits = location + 3;
                if (*digits >= '0' && *digits <= '9') sourceLine = atoi(digits);
            }

            if (sourceLine > 0) {
                /* GCC signale souvent le mot suivant (par ex. return) et non
                   l'instruction qui a oublie le point-virgule. On remonte donc
                   a la ligne precedente pour ce diagnostic precis. */
                if (strstr(message, "expected ';' before 'return'") ||
                    strstr(message, "expected ';' before '}'")) {
                    if (sourceLine > 1) sourceLine--;
                    wsprintfA(output, "[ERREUR] Ligne %d : point-virgule manquant ';' a la fin de l'instruction.\r\n", sourceLine);
                } else if (strstr(message, "expected ';'")) {
                    wsprintfA(output, "[ERREUR] Ligne %d : point-virgule manquant ';'.\r\n", sourceLine);
                } else {
                    _snprintf(output, sizeof(output)-1, "[ERREUR] Ligne %d : %.1000s\r\n", sourceLine, message);
                }
            } else {
                _snprintf(output, sizeof(output)-1, "[ERREUR] %.1050s\r\n", message);
            }
            output[sizeof(output)-1] = '\0';
            AppendOutput(output);
            return;
        }
        if (!end) break;
        line = end + 1;
    }

    if (strstr(compilerText, "undefined reference"))
        AppendOutput("[ERREUR] Probleme de fonction ou d'edition des liens.\r\n");
    else if (strstr(compilerText, "No such file or directory"))
        AppendOutput("[ERREUR] Fichier introuvable : verifiez le nom et le chemin.\r\n");
    else
        AppendOutput("[ERREUR] Echec de compilation. Verifiez le code source et GCC.\r\n");
}
