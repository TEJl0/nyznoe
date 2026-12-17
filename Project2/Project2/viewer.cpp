// viewer.cpp — C++17, Windows, MSVC/MinGW
// Полноэкранный просмотрщик. Картинка вшита в exe как RCDATA.
// Выход: F10. Alt+F4 и WM_CLOSE игнорируются.
// MSVC: cl /EHsc /DUNICODE /D_UNICODE viewer.cpp viewer.res user32.lib gdiplus.lib ole32.lib /link /SUBSYSTEM:WINDOWS
// MinGW: g++ -O2 -municode -mwindows -o viewer.exe viewer.cpp viewer.res -lgdiplus -luser32 -lole32

#include <windows.h>
#include <gdiplus.h>
#include <objbase.h>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "ole32.lib")

using namespace Gdiplus;

#define IDR_IMAGE 101

static Bitmap*  g_bitmap = nullptr;
static IStream* g_stream = nullptr;

static bool load_image_from_resource() {
    HRSRC hRes = FindResourceW(nullptr, MAKEINTRESOURCEW(IDR_IMAGE), RT_RCDATA);
    if (!hRes) return false;

    HGLOBAL hMem = LoadResource(nullptr, hRes);
    if (!hMem) return false;

    DWORD size = SizeofResource(nullptr, hRes);
    void* data = LockResource(hMem);
    if (!data || size == 0) return false;

    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &g_stream)))
        return false;

    ULONG written = 0;
    if (FAILED(g_stream->Write(data, size, &written)) || written != size)
        return false;

    LARGE_INTEGER zero = {};
    g_stream->Seek(zero, STREAM_SEEK_SET, nullptr);

    g_bitmap = Bitmap::FromStream(g_stream, FALSE);
    return g_bitmap && g_bitmap->GetLastStatus() == Ok;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wParam == VK_F10) {
            PostQuitMessage(0);
            return 0;
        }
        break;

    case WM_SYSCOMMAND:
        if ((wParam & 0xFFF0) == SC_CLOSE)
            return 0; // Alt+F4 / закрытие системы
        break;

    case WM_CLOSE:
        return 0; // крестик и Alt+F4 не закрывают

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        if (g_bitmap) {
            Graphics graphics(hdc);
            graphics.DrawImage(g_bitmap, 0, 0,
                GetSystemMetrics(SM_CXSCREEN),
                GetSystemMetrics(SM_CYSCREEN));
        }
        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);

    if (!load_image_from_resource()) {
        MessageBoxW(nullptr, L"Не удалось загрузить изображение из ресурса.", L"Ошибка", MB_OK | MB_ICONERROR);
        if (g_stream) g_stream->Release();
        GdiplusShutdown(gdiplusToken);
        return 1;
    }

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"FullScreenViewer";
    RegisterClassW(&wc);

    HWND hWnd = CreateWindowExW(
        WS_EX_TOPMOST,
        L"FullScreenViewer",
        L"Viewer",
        WS_POPUP | WS_VISIBLE,
        0, 0,
        GetSystemMetrics(SM_CXSCREEN),
        GetSystemMetrics(SM_CYSCREEN),
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hWnd) {
        delete g_bitmap;
        if (g_stream) g_stream->Release();
        GdiplusShutdown(gdiplusToken);
        return 1;
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    delete g_bitmap;
    if (g_stream) g_stream->Release();
    GdiplusShutdown(gdiplusToken);
    return 0;
}