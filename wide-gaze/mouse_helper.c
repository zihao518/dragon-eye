// Dragon Eye mouse helper: serves cursor position at http://127.0.0.1:8765/mouse
// No console window, registers itself for autostart (HKCU Run), single instance.
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>
#pragma comment(lib, "ws2_32.lib")

static void autostart(void) {
    char path[MAX_PATH];
    if (!GetModuleFileNameA(NULL, path, MAX_PATH)) return;
    HKEY key;
    if (RegOpenKeyExA(HKEY_CURRENT_USER,
        "Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
        char cmd[MAX_PATH + 4];
        snprintf(cmd, sizeof(cmd), "\"%s\"", path);
        RegSetValueExA(key, "DragonEyeMouseHelper", 0, REG_SZ,
                       (const BYTE*)cmd, (DWORD)strlen(cmd) + 1);
        RegCloseKey(key);
    }
}

int WINAPI WinMain(HINSTANCE h, HINSTANCE p, LPSTR cmd, int show) {
    (void)h; (void)p; (void)cmd; (void)show;
    CreateMutexA(NULL, TRUE, "DragonEyeMouseHelperMutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    autostart();
    WSADATA wsa; WSAStartup(MAKEWORD(2,2), &wsa);
    SOCKET srv = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(8765);
    int yes = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (char*)&yes, sizeof(yes));
    if (bind(srv, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) return 1;
    listen(srv, 16);
    for (;;) {
        SOCKET c = accept(srv, NULL, NULL);
        if (c == INVALID_SOCKET) continue;
        char buf[1024]; recv(c, buf, sizeof(buf) - 1, 0);
        POINT pt; GetCursorPos(&pt);
        int w = GetSystemMetrics(SM_CXSCREEN), ht = GetSystemMetrics(SM_CYSCREEN);
        char body[160];
        int jsonp = strstr(buf, "/mouse.js") != NULL;
        int blen = jsonp
            ? snprintf(body, sizeof(body), "__dragonMouse({\"x\":%.4f,\"y\":%.4f})",
                       w ? (double)pt.x / w : 0.5, ht ? (double)pt.y / ht : 0.5)
            : snprintf(body, sizeof(body), "{\"x\":%.4f,\"y\":%.4f}",
                       w ? (double)pt.x / w : 0.5, ht ? (double)pt.y / ht : 0.5);
        char resp[512];
        int rlen = snprintf(resp, sizeof(resp),
            "HTTP/1.1 200 OK\r\nContent-Type: %s\r\n"
            "Access-Control-Allow-Origin: *\r\nCache-Control: no-store\r\n"
            "Content-Length: %d\r\nConnection: close\r\n\r\n%s",
            jsonp ? "application/javascript" : "application/json", blen, body);
        send(c, resp, rlen, 0);
        closesocket(c);
    }
}
