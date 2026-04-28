// mfc_demo.cpp : 定义应用程序的入口点。
//

#include "framework.h"
#include "mfc_demo.h"
#include <vector>
#include <algorithm>

#define MAX_LOADSTRING 100
#define ID_TIMER_GAME 1001

// 全局变量:
HINSTANCE hInst;                                // 当前实例
WCHAR szTitle[MAX_LOADSTRING];                  // 标题栏文本
WCHAR szWindowClass[MAX_LOADSTRING];            // 主窗口类名

// 游戏设置
int g_targetCount = 3;          // 目标数量
int g_frequency = 2;            // 出现频率（秒）
int g_speed = 5;                // 移动速度

// 游戏状态
BOOL g_gameRunning = FALSE;     // 游戏是否运行
int g_score = 0;                // 得分
int g_misses = 0;               // 未命中次数
int g_shotsFired = 0;           // 射击次数
BOOL g_canShoot = TRUE;         // 是否可以射击

// 目标结构
struct Target {
    int x;
    int y;
    int radius;
    int dx;
    int dy;
    COLORREF color;
    BOOL active;
    DWORD createTime;
    int lifespan;
};

std::vector<Target> g_targets;

// 游戏状态
int g_targetsGenerated = 0;      // 已生成的目标数量
const int MAX_SIMULTANEOUS = 3;  // 同时出现的最大目标数量
BOOL g_gameEndedShown = FALSE;   // 是否已显示游戏结束提示

// 此代码模块中包含的函数的前向声明:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    Settings(HWND, UINT, WPARAM, LPARAM);
void                StartGame(HWND hWnd);
void                StopGame(HWND hWnd);
void                UpdateTargets(HWND hWnd);
void                DrawTargets(HDC hdc, HWND hWnd);
void                DrawCrosshair(HDC hdc, HWND hWnd);
void                DrawStats(HDC hdc, HWND hWnd);
BOOL                CheckHit(int mouseX, int mouseY);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPWSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // 初始化全局字符串
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_MFCDEMO, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // 执行应用程序初始化:
    if (!InitInstance (hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_MFCDEMO));

    MSG msg;

    // 主消息循环:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int) msg.wParam;
}



//
//  函数: MyRegisterClass()
//
//  目标: 注册窗口类。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_MFCDEMO));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_MFCDEMO);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   函数: InitInstance(HINSTANCE, int)
//
//   目标: 保存实例句柄并创建主窗口
//
//   注释:
//
//        在此函数中，我们在全局变量中保存实例句柄并
//        创建和显示主程序窗口。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   hInst = hInstance; // 将实例句柄存储在全局变量中

   HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  函数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目标: 处理主窗口的消息。
//
//  WM_COMMAND  - 处理应用程序菜单
//  WM_PAINT    - 绘制主窗口
//  WM_DESTROY  - 发送退出消息并返回
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_COMMAND:
        {
            int wmId = LOWORD(wParam);
            // 分析菜单选择:
            switch (wmId)
            {
            case IDM_ABOUT:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
                break;
            case IDM_SETTINGS:
                DialogBox(hInst, MAKEINTRESOURCE(IDD_SETTINGS), hWnd, Settings);
                break;
            case IDM_STARTGAME:
                if (!g_gameRunning)
                {
                    StartGame(hWnd);
                }
                break;
            case IDM_STOPGAME:
                if (g_gameRunning)
                {
                    StopGame(hWnd);
                }
                break;
            case IDM_EXIT:
                if (g_gameRunning)
                {
                    StopGame(hWnd);
                }
                DestroyWindow(hWnd);
                break;
            default:
                return DefWindowProc(hWnd, message, wParam, lParam);
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hWnd, &ps);
            
            if (g_gameRunning)
            {
                DrawTargets(hdc, hWnd);
                DrawCrosshair(hdc, hWnd);
                DrawStats(hdc, hWnd);
            }
            
            EndPaint(hWnd, &ps);
        }
        break;
    case WM_TIMER:
        {
            if (wParam == ID_TIMER_GAME)
            {
                UpdateTargets(hWnd);
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;
    case WM_LBUTTONDOWN:
        {
            if (g_gameRunning && g_canShoot)
            {
                int mouseX = LOWORD(lParam);
                int mouseY = HIWORD(lParam);
                
                g_shotsFired++;
                g_canShoot = FALSE;
                
                if (CheckHit(mouseX, mouseY))
                {
                    g_score++;
                }
                else
                {
                    g_misses++;
                }
                
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;
    case WM_LBUTTONUP:
        {
            g_canShoot = TRUE;
        }
        break;
    case WM_MOUSEMOVE:
        {
            if (g_gameRunning)
            {
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
        break;
    case WM_SETCURSOR:
        {
            if (g_gameRunning)
            {
                SetCursor(LoadCursor(NULL, IDC_CROSS));
                return TRUE;
            }
        }
        break;
    case WM_DESTROY:
        if (g_gameRunning)
        {
            StopGame(hWnd);
        }
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

// “关于”框的消息处理程序。
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

// 设置对话框的消息处理程序。
INT_PTR CALLBACK Settings(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        {
            WCHAR buffer[16];
            swprintf_s(buffer, L"%d", g_targetCount);
            SetDlgItemText(hDlg, IDC_TARGET_COUNT, buffer);
            
            swprintf_s(buffer, L"%d", g_frequency);
            SetDlgItemText(hDlg, IDC_FREQUENCY, buffer);
            
            swprintf_s(buffer, L"%d", g_speed);
            SetDlgItemText(hDlg, IDC_SPEED, buffer);
        }
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            WCHAR buffer[16];
            int val;
            
            GetDlgItemText(hDlg, IDC_TARGET_COUNT, buffer, 16);
            val = _wtoi(buffer);
            if (val > 0 && val <= 20)
            {
                g_targetCount = val;
            }
            
            GetDlgItemText(hDlg, IDC_FREQUENCY, buffer, 16);
            val = _wtoi(buffer);
            if (val >= 1 && val <= 10)
            {
                g_frequency = val;
            }
            
            GetDlgItemText(hDlg, IDC_SPEED, buffer, 16);
            val = _wtoi(buffer);
            if (val >= 1 && val <= 20)
            {
                g_speed = val;
            }
            
            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }
        else if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}

void StartGame(HWND hWnd)
{
    g_gameRunning = TRUE;
    g_gameEndedShown = FALSE;
    g_score = 0;
    g_misses = 0;
    g_shotsFired = 0;
    g_canShoot = TRUE;
    g_targets.clear();
    g_targetsGenerated = 0;
    
    RECT rect;
    GetClientRect(hWnd, &rect);
    
    srand((unsigned int)GetTickCount64());
    
    SetTimer(hWnd, ID_TIMER_GAME, 50, NULL);
    
    InvalidateRect(hWnd, NULL, TRUE);
}

void ShowGameStats(HWND hWnd)
{
    if (g_gameEndedShown) return;
    g_gameEndedShown = TRUE;
    
    WCHAR buffer[512];
    float accuracy = (g_shotsFired > 0) ? (float)g_score / g_shotsFired * 100.0f : 0.0f;
    
    swprintf_s(buffer, L"游戏结束!\r\n\r\n"
                L"目标总数: %d\r\n"
                L"命中目标: %d\r\n"
                L"未命中次数: %d\r\n"
                L"射击次数: %d\r\n"
                L"命中率: %.1f%%",
                g_targetCount, g_score, g_misses, g_shotsFired, accuracy);
    
    MessageBoxW(hWnd, buffer, L"游戏统计", MB_OK | MB_ICONINFORMATION);
}

void StopGame(HWND hWnd)
{
    g_gameRunning = FALSE;
    KillTimer(hWnd, ID_TIMER_GAME);
    g_targets.clear();
    
    ShowGameStats(hWnd);
    
    InvalidateRect(hWnd, NULL, TRUE);
}

void UpdateTargets(HWND hWnd)
{
    static DWORD lastSpawnTime = 0;
    DWORD currentTime = GetTickCount64();
    
    RECT rect;
    GetClientRect(hWnd, &rect);
    
    if ((currentTime - lastSpawnTime) > (DWORD)(g_frequency * 1000) && g_targetsGenerated < g_targetCount)
    {
        int activeCount = 0;
        for (const auto& t : g_targets)
        {
            if (t.active) activeCount++;
        }
        
        if (activeCount < MAX_SIMULTANEOUS)
        {
            Target newTarget;
            newTarget.radius = 20 + rand() % 20;
            newTarget.x = rect.left + newTarget.radius + rand() % (rect.right - 2 * newTarget.radius);
            newTarget.y = rect.top + newTarget.radius + rand() % (rect.bottom - 2 * newTarget.radius);
            newTarget.dx = (rand() % 2 == 0 ? 1 : -1) * (rand() % g_speed + 1);
            newTarget.dy = (rand() % 2 == 0 ? 1 : -1) * (rand() % g_speed + 1);
            newTarget.color = RGB(rand() % 256, rand() % 256, rand() % 256);
            newTarget.active = TRUE;
            newTarget.createTime = currentTime;
            newTarget.lifespan = 5000 + rand() % 5000;
            
            g_targets.push_back(newTarget);
            g_targetsGenerated++;
        }
        
        lastSpawnTime = currentTime;
    }
    
    for (auto& target : g_targets)
    {
        if (!target.active) continue;
        
        target.x += target.dx;
        target.y += target.dy;
        
        if ((currentTime - target.createTime) > (DWORD)target.lifespan)
        {
            if (target.dx > 0)
                target.x += g_speed * 2;
            else
                target.x -= g_speed * 2;
                
            if (target.dy > 0)
                target.y += g_speed * 2;
            else
                target.y -= g_speed * 2;
        }
        
        if (target.x + target.radius < rect.left || target.x - target.radius > rect.right ||
            target.y + target.radius < rect.top || target.y - target.radius > rect.bottom)
        {
            target.active = FALSE;
        }
    }
    
    g_targets.erase(
        std::remove_if(g_targets.begin(), g_targets.end(), 
            [](const Target& t) { return !t.active; }),
        g_targets.end()
    );
    
    if (g_targetsGenerated >= g_targetCount && g_targets.empty() && !g_gameEndedShown)
    {
        StopGame(hWnd);
    }
}

void DrawTargets(HDC hdc, HWND hWnd)
{
    for (const auto& target : g_targets)
    {
        if (!target.active) continue;
        
        HBRUSH hBrush = CreateSolidBrush(target.color);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hBrush);
        
        Ellipse(hdc, target.x - target.radius, target.y - target.radius,
                target.x + target.radius, target.y + target.radius);
        
        HPEN hPen = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
        HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
        
        MoveToEx(hdc, target.x - target.radius, target.y, NULL);
        LineTo(hdc, target.x + target.radius, target.y);
        MoveToEx(hdc, target.x, target.y - target.radius, NULL);
        LineTo(hdc, target.x, target.y + target.radius);
        
        SelectObject(hdc, hOldPen);
        DeleteObject(hPen);
        
        SelectObject(hdc, hOldBrush);
        DeleteObject(hBrush);
    }
}

void DrawCrosshair(HDC hdc, HWND hWnd)
{
    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hWnd, &pt);
    
    int crossSize = 15;
    
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    
    MoveToEx(hdc, pt.x - crossSize, pt.y, NULL);
    LineTo(hdc, pt.x - 5, pt.y);
    MoveToEx(hdc, pt.x + 5, pt.y, NULL);
    LineTo(hdc, pt.x + crossSize, pt.y);
    MoveToEx(hdc, pt.x, pt.y - crossSize, NULL);
    LineTo(hdc, pt.x, pt.y - 5);
    MoveToEx(hdc, pt.x, pt.y + 5, NULL);
    LineTo(hdc, pt.x, pt.y + crossSize);
    
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}

void DrawStats(HDC hdc, HWND hWnd)
{
    WCHAR buffer[256];
    RECT rect;
    GetClientRect(hWnd, &rect);
    
    int yOffset = 10;
    int lineHeight = 20;
    
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(0, 0, 255));
    
    swprintf_s(buffer, L"得分: %d", g_score);
    TextOut(hdc, 10, yOffset, buffer, (int)wcslen(buffer));
    
    swprintf_s(buffer, L"未命中: %d", g_misses);
    TextOut(hdc, 10, yOffset + lineHeight, buffer, (int)wcslen(buffer));
    
    swprintf_s(buffer, L"射击次数: %d", g_shotsFired);
    TextOut(hdc, 10, yOffset + 2 * lineHeight, buffer, (int)wcslen(buffer));
    
    float accuracy = (g_shotsFired > 0) ? (float)g_score / g_shotsFired * 100.0f : 0.0f;
    swprintf_s(buffer, L"命中率: %.1f%%", accuracy);
    TextOut(hdc, 10, yOffset + 3 * lineHeight, buffer, (int)wcslen(buffer));
}

BOOL CheckHit(int mouseX, int mouseY)
{
    for (auto it = g_targets.begin(); it != g_targets.end(); ++it)
    {
        if (!it->active) continue;
        
        int dx = mouseX - it->x;
        int dy = mouseY - it->y;
        int distanceSquared = dx * dx + dy * dy;
        int radiusSquared = it->radius * it->radius;
        
        if (distanceSquared <= radiusSquared)
        {
            it->active = FALSE;
            return TRUE;
        }
    }
    return FALSE;
}
