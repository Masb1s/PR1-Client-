#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "ws2_32.lib")

HWND hName, hIP, hPort, hBtnConnect, hLog, hMsg, hBtnSend, hClock;
SOCKET clientSocket = INVALID_SOCKET;
bool connected = false;

void AddLog(const char* text) {
    int len = GetWindowTextLengthA(hLog);
    SendMessageA(hLog, EM_SETSEL, len, len);
    SendMessageA(hLog, EM_REPLACESEL, FALSE, (LPARAM)text);
}

DWORD WINAPI ClockThread(LPVOID) {
    char t[16];
    while (true) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        sprintf_s(t, "%02d:%02d:%02d", st.wHour, st.wMinute, st.wSecond);
        SetWindowTextA(hClock, t);
        Sleep(1000);
    }
}

DWORD WINAPI ReceiveThread(LPVOID) {
    char buf[1024];

    while (connected) {
        int bytes = recv(clientSocket, buf, sizeof(buf) - 1, 0);
        if (bytes <= 0) break;

        buf[bytes] = 0;

        AddLog("Server: ");
        AddLog(buf);
        AddLog("\n");
    }

    AddLog("Disconnected\n");
    connected = false;
    closesocket(clientSocket);
    return 0;
}

void ConnectToServer() {
    if (connected) {
        AddLog("Already connected\n");
        return;
    }

    char ip[64], portStr[16], name[64];
    GetWindowTextA(hIP, ip, 64);
    GetWindowTextA(hPort, portStr, 16);
    GetWindowTextA(hName, name, 64);

    int port = atoi(portStr);

    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(port);
    inet_pton(AF_INET, ip, &server.sin_addr);

    if (connect(clientSocket, (sockaddr*)&server, sizeof(server)) == 0) {
        connected = true;
        AddLog("Connected\n");

        send(clientSocket, name, strlen(name), 0);

        CreateThread(NULL, 0, ReceiveThread, 0, 0, 0);
    }
    else {
        AddLog("Connection failed\n");
    }
}

void SendMessageToServer() {
    if (!connected) {
        AddLog("Not connected\n");
        return;
    }

    char msg[512];
    GetWindowTextA(hMsg, msg, 512);

    if (strlen(msg) == 0) return;

    send(clientSocket, msg, strlen(msg), 0);

    AddLog("You: ");
    AddLog(msg);
    AddLog("\n");

    SetWindowTextA(hMsg, "");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE:
        hName = CreateWindowA("edit", "User", WS_CHILD | WS_VISIBLE | WS_BORDER,
            20, 20, 120, 20, hwnd, 0, 0, 0);

        hIP = CreateWindowA("edit", "127.0.0.1", WS_CHILD | WS_VISIBLE | WS_BORDER,
            20, 50, 120, 20, hwnd, 0, 0, 0);

        hPort = CreateWindowA("edit", "9000", WS_CHILD | WS_VISIBLE | WS_BORDER,
            20, 80, 120, 20, hwnd, 0, 0, 0);

        hBtnConnect = CreateWindowA("button", "Connect", WS_CHILD | WS_VISIBLE,
            20, 110, 120, 30, hwnd, (HMENU)1, 0, 0);

        hLog = CreateWindowA("edit", "", WS_CHILD | WS_VISIBLE | WS_BORDER |
            ES_MULTILINE | WS_VSCROLL,
            20, 150, 300, 300, hwnd, 0, 0, 0);

        hMsg = CreateWindowA("edit", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
            20, 460, 240, 25, hwnd, 0, 0, 0);

        hBtnSend = CreateWindowA("button", "Send", WS_CHILD | WS_VISIBLE,
            270, 460, 50, 25, hwnd, (HMENU)2, 0, 0);

        hClock = CreateWindowA("static", "00:00:00", WS_CHILD | WS_VISIBLE,
            350, 20, 120, 30, hwnd, 0, 0, 0);

        CreateThread(NULL, 0, ClockThread, 0, 0, 0);
        break;

    case WM_COMMAND:
        if (LOWORD(w) == 1) ConnectToServer();
        if (LOWORD(w) == 2) SendMessageToServer();
        break;

    case WM_DESTROY:
        connected = false;
        closesocket(clientSocket);
        PostQuitMessage(0);
        break;
    }
    return DefWindowProcA(hwnd, msg, w, l);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    WNDCLASSA wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "ClientWindow";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA(
        "ClientWindow",
        "Client",
        WS_OVERLAPPEDWINDOW,
        200, 200, 600, 550,
        NULL, NULL, hInstance, NULL
    );

    ShowWindow(hwnd, SW_SHOW);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    return 0;
}