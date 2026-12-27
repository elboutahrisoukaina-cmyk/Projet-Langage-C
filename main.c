#include "app.h"

/* Build all C files together and link the Win32 libraries. */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrev, LPSTR cmdLine, int nCmdShow) {
    WNDCLASSA wc;
    MSG msg;
    (void)hPrev; (void)cmdLine;

    g_instance = hInstance;
    g_richedit = LoadLibraryA("Riched20.dll");
    if (!g_richedit) {
        MessageBoxA(NULL, "Impossible de charger le composant RichEdit de Windows.", "MiniIDE_Pro", MB_ICONERROR);
        return 0;
    }
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "MiniIDE_C_Window";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    if (!RegisterClassA(&wc)) return 0;

    g_main = CreateWindowA("MiniIDE_C_Window", "MiniIDE - Sans titre",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1400, 820,
        NULL, NULL, hInstance, NULL);
    if (!g_main) return 0;

    ShowWindow(g_main, nCmdShow);
    UpdateWindow(g_main);

    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
