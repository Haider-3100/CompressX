// The CompressX window. The window and OpenGL setup follow ImGui's own
// example (examples/example_win32_opengl3). It only needs libraries that
// come with Windows.

// These have to come before "using namespace std" (see Screens.cpp)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <GL/gl.h>

#include <filesystem>

#include "App.h"
#include "Screens.h"
#include "SelfTest.h"
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_win32.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static App* app = nullptr;
static HWND window = nullptr;
static HDC deviceContext = nullptr;
static HGLRC glContext = nullptr;
static int width = 0, height = 0;
static bool drawing = false;       // true while a frame is being made
static bool closeWanted = false;

// Windows uses wide text, the rest of CompressX uses UTF-8
static string toUtf8(const wstring& text) {
    if (text.empty()) {
        return "";
    }
    int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0,
                                   nullptr, nullptr);
    string result(size, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), int(text.size()), &result[0], size,
                        nullptr, nullptr);
    return result;
}

// ---------- "Choose a file" boxes ----------

// Opens the Windows box and returns what the user picked (nothing = cancelled)
static vector<string> chooseFiles(Dialog kind) {
    vector<string> result;
    bool save = kind == Dialog::SaveArchive;
    bool folder = kind == Dialog::AddFolder || kind == Dialog::OutputFolder;
    IFileDialog* box = nullptr;
    if (FAILED(CoCreateInstance(save ? CLSID_FileSaveDialog : CLSID_FileOpenDialog, nullptr,
                                CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&box)))) {
        app->error = "Windows could not open the file box, please type the path";
        return result;
    }

    DWORD options = 0;
    box->GetOptions(&options);
    options |= FOS_FORCEFILESYSTEM;
    if (folder) {
        options |= FOS_PICKFOLDERS;
    }
    if (kind == Dialog::AddFiles) {
        options |= FOS_ALLOWMULTISELECT;
    }
    if (save) {
        options &= ~FOS_OVERWRITEPROMPT;  // the Compress button asks this itself
    }
    box->SetOptions(options);
    if (save || kind == Dialog::OpenArchive) {
        COMDLG_FILTERSPEC types[] = {{L"CompressX archive (*.cx)", L"*.cx"},
                                     {L"All files", L"*.*"}};
        box->SetFileTypes(2, types);
        box->SetDefaultExtension(L"cx");
    }

    if (SUCCEEDED(box->Show(window))) {
        vector<IShellItem*> picked;
        IFileOpenDialog* openBox = nullptr;
        IShellItemArray* several = nullptr;
        if (!save && SUCCEEDED(box->QueryInterface(IID_PPV_ARGS(&openBox))) &&
            SUCCEEDED(openBox->GetResults(&several))) {
            DWORD count = 0;
            several->GetCount(&count);
            for (DWORD i = 0; i < count; i++) {
                IShellItem* item = nullptr;
                if (SUCCEEDED(several->GetItemAt(i, &item))) {
                    picked.push_back(item);
                }
            }
            several->Release();
        } else if (save) {
            IShellItem* item = nullptr;
            if (SUCCEEDED(box->GetResult(&item))) {
                picked.push_back(item);
            }
        }
        if (openBox != nullptr) {
            openBox->Release();
        }
        for (IShellItem* item : picked) {
            wchar_t* path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                result.push_back(toUtf8(path));
                CoTaskMemFree(path);
            }
            item->Release();
        }
    }
    box->Release();
    return result;
}

static void runDialog() {
    Dialog kind = app->dialog;
    app->dialog = Dialog::None;
    vector<string> paths = chooseFiles(kind);
    if (paths.empty()) {
        return;
    }
    switch (kind) {
    case Dialog::AddFiles:
    case Dialog::AddFolder:
        for (const string& path : paths) {
            app->addItem(path);
        }
        break;
    case Dialog::SaveArchive:
        app->outputArchive = paths[0];
        break;
    case Dialog::OpenArchive:
        app->openArchive(paths[0]);
        break;
    case Dialog::OutputFolder:
        app->outputFolder = paths[0];
        break;
    case Dialog::None:
        break;
    }
}

// ---------- Window ----------

static void drawFrame() {
    if (drawing || app == nullptr || width == 0 || height == 0) {
        return;
    }
    drawing = true;
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
    app->update();
    drawApp(*app);
    ImGui::Render();
    glViewport(0, 0, width, height);
    glClearColor(0.10f, 0.12f, 0.14f, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    SwapBuffers(deviceContext);
    drawing = false;
}

static void filesDropped(HDROP drop) {
    vector<string> paths;
    UINT count = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < count; i++) {
        wstring path(DragQueryFileW(drop, i, nullptr, 0) + 1, L'\0');
        path.resize(DragQueryFileW(drop, i, &path[0], UINT(path.size())));
        paths.push_back(toUtf8(path));
    }
    DragFinish(drop);
    if (app != nullptr && !paths.empty()) {
        app->dropped(paths);
    }
}

static LRESULT CALLBACK windowProc(HWND handle, UINT message, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(handle, message, wParam, lParam)) {
        return true;
    }
    switch (message) {
    case WM_SIZE:
        if (wParam != SIZE_MINIMIZED) {
            width = LOWORD(lParam);
            height = HIWORD(lParam);
            drawFrame();  // keep drawing while the edge is being dragged
        }
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lParam)->ptMinTrackSize = {760, 560};
        return 0;
    case WM_DROPFILES:
        filesDropped(reinterpret_cast<HDROP>(wParam));
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) {  // Alt would freeze the window
            return 0;
        }
        break;
    case WM_CLOSE:
        // Do not stop in the middle of writing a file. The main loop
        // closes the window as soon as the job has stopped.
        closeWanted = true;
        if (app != nullptr) {
            app->jobs.cancel();
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(handle, message, wParam, lParam);
}

static bool startOpenGL() {
    deviceContext = GetDC(window);
    PIXELFORMATDESCRIPTOR format = {};
    format.nSize = sizeof(format);
    format.nVersion = 1;
    format.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    format.iPixelType = PFD_TYPE_RGBA;
    format.cColorBits = 32;
    int number = ChoosePixelFormat(deviceContext, &format);
    if (number == 0 || !SetPixelFormat(deviceContext, number, &format)) {
        return false;
    }
    glContext = wglCreateContext(deviceContext);
    return glContext != nullptr && wglMakeCurrent(deviceContext, glContext);
}

static int runWindow(HINSTANCE instance) {
    ImGui_ImplWin32_EnableDpiAwareness();
    float scale = ImGui_ImplWin32_GetDpiScaleForMonitor(
        MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_OWNDC;
    windowClass.lpfnWndProc = windowProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    windowClass.lpszClassName = L"CompressXWindow";
    RegisterClassExW(&windowClass);

    // In the middle of the screen, and never bigger than it
    RECT screen;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &screen, 0);
    int screenWidth = screen.right - screen.left, screenHeight = screen.bottom - screen.top;
    int startWidth = min(int(1060 * scale), screenWidth);
    int startHeight = min(int(760 * scale), screenHeight);
    window = CreateWindowExW(0, windowClass.lpszClassName, L"CompressX", WS_OVERLAPPEDWINDOW,
                             screen.left + (screenWidth - startWidth) / 2,
                             screen.top + (screenHeight - startHeight) / 2, startWidth,
                             startHeight, nullptr, nullptr, instance, nullptr);
    if (window == nullptr || !startOpenGL()) {
        MessageBoxW(window, L"Could not start OpenGL on this computer.", L"CompressX",
                    MB_ICONERROR);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;  // do not leave an imgui.ini file around
    setupStyle(scale);
    if (!ImGui_ImplWin32_InitForOpenGL(window) || !ImGui_ImplOpenGL3_Init()) {
        MessageBoxW(window, L"CompressX needs OpenGL 3.", L"CompressX", MB_ICONERROR);
        return 1;
    }

    App theApp;
    app = &theApp;
    DragAcceptFiles(window, TRUE);
    ShowWindow(window, SW_SHOWDEFAULT);

    ULONGLONG lastMessage = GetTickCount64();
    bool running = true;
    while (running) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            lastMessage = GetTickCount64();
            if (message.message == WM_QUIT) {
                running = false;
            }
        }
        drawFrame();
        if (app->dialog != Dialog::None) {
            runDialog();
        }
        if (closeWanted && !app->jobs.busy()) {
            running = false;
        }
        // Nothing is happening: slow down to 10 frames per second, so an
        // open window does not use the battery. Any input wakes it up.
        bool quiet = !app->jobs.busy() && GetTickCount64() - lastMessage > 1000;
        if (running && (quiet || IsIconic(window))) {
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 100, QS_ALLINPUT);
        }
    }

    app = nullptr;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(glContext);
    ReleaseDC(window, deviceContext);
    DestroyWindow(window);
    return 0;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int) {
    // compressx_gui.exe --selftest <empty folder>: test without a window
    if (__argc == 3 && string(__argv[1]) == "--selftest") {
        return runSelfTest(__argv[2]);
    }
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);  // for the file boxes
    int result = runWindow(instance);
    CoUninitialize();
    return result;
}
