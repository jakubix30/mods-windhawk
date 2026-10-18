// ==WindhawkMod==
// @id              taskbar-bluetooth-tray-menu
// @name            Taskbar Bluetooth Tray Menu
// @name:pl-PL      Ikonka Bluetooth w zasobniku z szybkim menu i stanem baterii
// @description     Adds a modern Bluetooth tray icon (Segoe Fluent Icons) that opens the Windows 11 Quick Settings Bluetooth device flyout, shows connected devices and battery percentage in tooltip and context menu.
// @description:pl-PL Dodaje nowoczesną ikonkę Bluetooth w zasobniku (Segoe Fluent Icons), która otwiera szybkie menu urządzeń Bluetooth, wyświetla połączone urządzenia i stan naładowania baterii w dymku oraz w menu podręcznym.
// @version         1.1.0
// @author          Antigravity & Jakub
// @github          https://github.com/jakubix30
// @include         explorer.exe
// @architecture    x86-64
// @compilerOptions -DWIN32_LEAN_AND_MEAN -lgdi32 -lgdiplus -lcomctl32 -lole32 -loleaut32 -lshell32 -luser32 -lshlwapi -lruntimeobject -luuid -lbthprops
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Taskbar Bluetooth Tray Menu (with Real-Time Battery & Device Status)

Adds a clean, modern, and responsive Bluetooth icon to the Windows notification area (system tray).
Clicking it instantly opens the **Windows 11 Quick Settings Bluetooth device flyout** (listing your paired devices with battery status and quick connect toggles).

### Key Features:
- **Real-Time Battery & Connected Devices Tooltip:** Hovering over the tray icon displays all currently connected Bluetooth devices along with their real-time battery percentage (e.g. `• Redmi Buds 6 Pro (70%)`).
- **Context Menu Status Header:** Right-clicking displays connected devices and battery levels at the top of the menu with dedicated device icons.
- **Modern Device Container Mapping:** Accurately reads battery levels from modern TWS earbuds (like Redmi Buds, Galaxy Buds, AirPods), wireless headphones, mice, and BLE peripherals by querying device container associations (`{104EA319-6EE2-4701-BD47-8DDBF425BBE5} 2`). Never displays broken `??` placeholders.
- **Segoe Fluent Icons Glyph (`\uE702`):** Uses the exact same modern vector glyph as Windows 11 and the `separate-system-tray-icons` mod for seamless visual consistency.
- **Theme-Aware (Dark & Light Mode):** Automatically adapts icon color to your Windows taskbar theme (crisp white on dark taskbars, dark charcoal on light taskbars) and updates live when switching themes.
- **Toggle Flyout Support:** Clicking the tray icon while the Bluetooth flyout is already open smoothly closes it.
- **Instant Device Pairing:** Right-click context menu features one-click access to the native Bluetooth pairing wizard (`DevicePairingWizard.exe /bluetooth`).
- **File Transfer Shortcuts:** Quick access to send or receive files via Bluetooth (`fsquirt.exe`).
- **Classic Control Panel & Modern Settings:** Direct shortcuts to both `bthprops.cpl` and modern `ms-settings:bluetooth`.
- **Automatic Taskbar Reconnection:** Automatically restores the tray icon if Windows Explorer restarts (`TaskbarCreated`).
- **Completely Asynchronous & Non-Blocking:** All device and battery enumerations run on detached background worker threads so the Windows Explorer shell and tray UI never hang or freeze.

---

### Recommended Setup:
To prevent duplicate icons in the system tray, hide the legacy Windows Bluetooth icon:
1. Open Windows Settings -> **Bluetooth & devices** -> **Devices**.
2. Click **More Bluetooth settings**.
3. Uncheck **"Show the Bluetooth notification area icon"** (Pokaż ikonę Bluetooth w obszarze powiadomień) and click OK.
*/
// ==/WindhawkModReadme==

// ==WindhawkModSettings==
/*
- targetCommand: "ms-actioncenter:controlcenter/bluetooth"
  $name: Flyout command / URI
  $name:pl-PL: Komenda / protokół URI menu
  $description: URI or command used to open the Bluetooth device flyout.
  $description:pl-PL: Protokół URI lub komenda używana do otwarcia menu urządzeń Bluetooth.
- toggleFlyout: true
  $name: Toggle flyout on click
  $name:pl-PL: Przełączaj widoczność menu kliknięciem
  $description: If enabled, clicking the tray icon while the flyout is already open will close it.
  $description:pl-PL: Jeśli włączone, kliknięcie ikonki przy otwartym menu spowoduje jego zamknięcie.
- showBatteryInTooltip: true
  $name: Show battery & connected devices in tooltip
  $name:pl-PL: Pokazuj stan baterii i urządzenia w dymku
  $description: Displays names and battery levels of connected Bluetooth devices in the tray tooltip on hover.
  $description:pl-PL: Wyświetla nazwy i poziomy baterii połączonych urządzeń Bluetooth w dymku po najechaniu myszką.
- showDevicesInMenu: true
  $name: Show connected devices in context menu
  $name:pl-PL: Pokazuj połączone urządzenia w menu kontekstowym
  $description: Displays connected devices and battery percentage as status headers at the top of the right-click menu.
  $description:pl-PL: Wyświetla połączone urządzenia i poziom naładowania baterii na samej górze menu kontekstowego.
- batteryRefreshInterval: 15
  $name: Background refresh interval (seconds)
  $name:pl-PL: Interwał odświeżania w tle (sekundy)
  $description: How often to query connected devices and battery percentages in the background.
  $description:pl-PL: Jak często odpytywać w tle o stan połączonych urządzeń i baterii (w sekundach).
- doubleClickAction: "settings"
  $name: Double click action
  $name:pl-PL: Akcja po podwójnym kliknięciu
  $description: Action executed on double click.
  $description:pl-PL: Działanie wykonywane po podwójnym kliknięciu.
  $options:
    - settings: Open Windows Bluetooth Settings (ms-settings:bluetooth)
    - flyout: Open Quick Settings Flyout
    - none: None
- iconStyle: "fluent"
  $name: Icon style
  $name:pl-PL: Styl ikonki
  $description: The Bluetooth icon style to display in the system tray.
  $description:pl-PL: Styl ikonki Bluetooth wyświetlanej w zasobniku systemowym.
  $options:
    - fluent: Segoe Fluent Icons Glyph (\uE702, Theme-Adaptive)
    - native_badge: Windows Native Badge (fsquirt.exe)
    - custom: Custom path (specified below)
- customIconPath: ""
  $name: Custom icon path
  $name:pl-PL: Ścieżka do własnej ikonki (.ico lub .dll/exe,index)
  $description: Full path to a custom icon file or resource (e.g. C:\icons\bt.ico or shell32.dll,0).
  $description:pl-PL: Pełna ścieżka do pliku ikony lub zasobu (np. C:\icons\bt.ico lub shell32.dll,0).
*/
// ==/WindhawkModSettings==

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <gdiplus.h>
#include <windhawk_utils.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#undef GetCurrentTime

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.Devices.Enumeration.h>

namespace wf = winrt::Windows::Foundation;
namespace wfc = winrt::Windows::Foundation::Collections;
namespace bt = winrt::Windows::Devices::Bluetooth;
namespace de = winrt::Windows::Devices::Enumeration;

// Tray and App message constants
constexpr UINT WM_APP_TRAYMSG          = WM_APP + 101;
constexpr UINT WM_APP_SETTINGS_CHANGED = WM_APP + 102;
constexpr UINT WM_APP_BT_UPDATED       = WM_APP + 103;
constexpr UINT_PTR TIMER_BT_POLL       = 1001;
constexpr UINT TRAY_ICON_UID           = 0x4254; // 'BT'

// Windows peripheral battery property GUID and PID (present on Bluetooth device containers and audio endpoints)
static constexpr auto kBluetoothBatteryProperty = L"{104EA319-6EE2-4701-BD47-8DDBF425BBE5} 2";

// Context menu item IDs
enum MenuCmds : UINT {
    IDM_OPEN_FLYOUT    = 2001,
    IDM_ADD_DEVICE     = 2002,
    IDM_OPEN_SETTINGS  = 2003,
    IDM_OPEN_CPL       = 2004,
    IDM_SEND_FILE      = 2005,
    IDM_RECV_FILE      = 2006,
};

struct BtDeviceInfo {
    std::wstring name;
    int battery = -1; // -1 if unknown or unsupported
};

static std::atomic<bool> g_unloading{false};
static std::atomic<bool> g_isQuerying{false};
static HANDLE g_hThread = nullptr;
static HWND g_hMsgWnd = nullptr;
static UINT g_uTaskbarCreatedMsg = 0;
static ULONG_PTR g_gdiplusToken = 0;

static SRWLOCK g_btLock = SRWLOCK_INIT;
static std::vector<BtDeviceInfo> g_connectedBtDevices;
static ULONGLONG g_lastQueryTick = 0;

// Forward declarations
static bool IsSystemLightTheme();
static HICON CreateGlyphIcon(int size, bool isLightTheme);
static HICON LoadCurrentIcon(HWND hWnd);
static void QueueShellWork(std::function<void()> work);
static void ToggleOrOpenFlyout();
static void ShowContextMenu(HWND hWnd);
static void TriggerBtQueryAsync();
static void UpdateTrayTooltip(HWND hWnd);

// ---------------------------------------------------------------------------
// Bluetooth & Battery WinRT Enumeration
// ---------------------------------------------------------------------------

static int GetBluetoothBatteryLevel(wf::IInspectable const& value) {
    if (!value) return -1;
    auto property = value.try_as<wf::IPropertyValue>();
    if (!property) return -1;
    uint32_t level = 0;
    switch (property.Type()) {
        case wf::PropertyType::UInt8:  level = property.GetUInt8(); break;
        case wf::PropertyType::UInt16: level = property.GetUInt16(); break;
        case wf::PropertyType::UInt32: level = property.GetUInt32(); break;
        default: return -1;
    }
    return level <= 100 ? static_cast<int>(level) : -1;
}

static std::wstring GetBluetoothContainerKey(wf::IInspectable const& value) {
    if (!value) return L"";
    auto id = winrt::unbox_value_or<winrt::guid>(value, winrt::guid{});
    return id == winrt::guid{} ? L"" : std::wstring(winrt::to_hstring(id));
}

static std::wstring Trim(std::wstring val) {
    size_t s = 0;
    while (s < val.size() && iswspace(val[s])) ++s;
    size_t e = val.size();
    while (e > s && iswspace(val[e - 1])) --e;
    return val.substr(s, e - s);
}

static std::wstring GetDeviceIcon(const std::wstring& name) {
    std::wstring lower = name;
    for (auto& c : lower) c = static_cast<wchar_t>(towlower(c));

    if (lower.find(L"buds") != std::wstring::npos ||
        lower.find(L"head") != std::wstring::npos ||
        lower.find(L"audio") != std::wstring::npos ||
        lower.find(L"ear") != std::wstring::npos ||
        lower.find(L"pod") != std::wstring::npos ||
        lower.find(L"sound") != std::wstring::npos) {
        return L"🎧 ";
    }
    if (lower.find(L"mouse") != std::wstring::npos || lower.find(L"mysz") != std::wstring::npos) {
        return L"🖱️ ";
    }
    if (lower.find(L"key") != std::wstring::npos || lower.find(L"klaw") != std::wstring::npos) {
        return L"⌨️ ";
    }
    return L"🔹 ";
}

static std::vector<BtDeviceInfo> QueryConnectedBluetoothDevices() {
    std::vector<BtDeviceInfo> result;
    if (g_unloading.load(std::memory_order_acquire)) return result;

    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (...) {}

    try {
        auto properties = winrt::single_threaded_vector<winrt::hstring>({
            winrt::hstring(L"System.Devices.Aep.IsConnected"),
            winrt::hstring(L"System.Devices.Aep.DeviceAddress"),
            winrt::hstring(L"System.Devices.Aep.ContainerId"),
            winrt::hstring(kBluetoothBatteryProperty)
        });

        auto qClassic = de::DeviceInformation::FindAllAsync(
            bt::BluetoothDevice::GetDeviceSelectorFromConnectionStatus(bt::BluetoothConnectionStatus::Connected),
            properties,
            de::DeviceInformationKind::AssociationEndpoint
        );
        auto qLE = de::DeviceInformation::FindAllAsync(
            bt::BluetoothLEDevice::GetDeviceSelectorFromConnectionStatus(bt::BluetoothConnectionStatus::Connected),
            properties,
            de::DeviceInformationKind::AssociationEndpoint
        );
        auto qContainers = de::DeviceInformation::FindAllAsync(
            L"System.Devices.Present:=System.StructuredQueryType.Boolean#True",
            winrt::single_threaded_vector<winrt::hstring>({
                winrt::hstring(L"System.Devices.ContainerId"),
                winrt::hstring(kBluetoothBatteryProperty)
            }),
            de::DeviceInformationKind::Device
        );

        auto resClassic = qClassic.get();
        auto resLE = qLE.get();
        auto resContainers = qContainers.get();

        if (g_unloading.load(std::memory_order_acquire)) return result;

        // Map container ID to battery level (using the lowest reported level among sub-components)
        std::unordered_map<std::wstring, int> containerBatteries;
        for (auto const& dev : resContainers) {
            auto p = dev.Properties();
            auto key = GetBluetoothContainerKey(p.TryLookup(L"System.Devices.ContainerId"));
            int level = GetBluetoothBatteryLevel(p.TryLookup(kBluetoothBatteryProperty));
            if (!key.empty() && level >= 0) {
                auto [it, inserted] = containerBatteries.emplace(key, level);
                if (!inserted) {
                    it->second = (std::min)(it->second, level);
                }
            }
        }

        std::unordered_map<std::wstring, BtDeviceInfo> devMap;
        auto processEndpoint = [&](de::DeviceInformation const& dev) {
            auto p = dev.Properties();
            auto conn = p.TryLookup(L"System.Devices.Aep.IsConnected");
            if (!conn || !winrt::unbox_value_or<bool>(conn, false)) return;

            auto addr = p.TryLookup(L"System.Devices.Aep.DeviceAddress");
            std::wstring key = addr ? winrt::unbox_value_or<winrt::hstring>(addr, L"").c_str() : L"";
            if (key.empty()) key = dev.Id().c_str();

            for (auto& c : key) c = static_cast<wchar_t>(towlower(c));

            auto& entry = devMap[key];
            entry.name = dev.Name().c_str();
            int lvl = GetBluetoothBatteryLevel(p.TryLookup(kBluetoothBatteryProperty));
            auto containerKey = GetBluetoothContainerKey(p.TryLookup(L"System.Devices.Aep.ContainerId"));
            if (lvl < 0 && !containerKey.empty()) {
                auto it = containerBatteries.find(containerKey);
                if (it != containerBatteries.end()) {
                    lvl = it->second;
                }
            }
            if (lvl >= 0) entry.battery = lvl;
        };

        for (auto const& d : resClassic) processEndpoint(d);
        for (auto const& d : resLE) processEndpoint(d);

        for (auto& pair : devMap) {
            std::wstring cleanName = pair.second.name;
            for (auto& ch : cleanName) {
                if (ch == L'\r' || ch == L'\n' || ch == L'\u2028' || ch == L'\u2029') ch = L' ';
            }
            pair.second.name = Trim(cleanName);
            result.push_back(pair.second);
        }
    } catch (winrt::hresult_error const& ex) {
        Wh_Log(L"Bluetooth query WinRT error: 0x%08X", ex.code().value);
    } catch (...) {
        Wh_Log(L"Bluetooth query failed with exception.");
    }

    return result;
}

static void TriggerBtQueryAsync() {
    if (g_unloading.load(std::memory_order_acquire)) return;

    bool expected = false;
    if (!g_isQuerying.compare_exchange_strong(expected, true)) {
        return; // Query already running in background
    }

    std::thread([] {
        auto devs = QueryConnectedBluetoothDevices();
        if (!g_unloading.load(std::memory_order_acquire)) {
            AcquireSRWLockExclusive(&g_btLock);
            g_connectedBtDevices = std::move(devs);
            g_lastQueryTick = GetTickCount64();
            ReleaseSRWLockExclusive(&g_btLock);

            if (g_hMsgWnd && IsWindow(g_hMsgWnd)) {
                PostMessageW(g_hMsgWnd, WM_APP_BT_UPDATED, 0, 0);
            }
        }
        g_isQuerying.store(false, std::memory_order_release);
    }).detach();
}

static void UpdateTrayTooltip(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd)) return;

    std::wstring tip = L"Bluetooth";
    const bool showBattery = Wh_GetIntSetting(L"showBatteryInTooltip") != 0;
    const bool isPolish = (GetUserDefaultUILanguage() == 0x0415);

    if (showBattery) {
        AcquireSRWLockShared(&g_btLock);
        if (g_connectedBtDevices.empty()) {
            tip += isPolish ? L"\nBrak połączonych urządzeń" : L"\nNo connected devices";
        } else {
            for (const auto& dev : g_connectedBtDevices) {
                std::wstring line = L"\n• " + dev.name;
                if (dev.battery >= 0) {
                    line += L" (" + std::to_wstring(dev.battery) + L"%)";
                }
                // Windows NOTIFYICONDATAW.szTip is limited to 128 wchar_t
                if (tip.length() + line.length() < 120) {
                    tip += line;
                } else {
                    tip += L"\n...";
                    break;
                }
            }
        }
        ReleaseSRWLockShared(&g_btLock);
    }

    NOTIFYICONDATAW nid{sizeof(nid)};
    nid.hWnd = hWnd;
    nid.uID = TRAY_ICON_UID;
    nid.uFlags = NIF_TIP | NIF_SHOWTIP;
    wcsncpy_s(nid.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

// ---------------------------------------------------------------------------
// Shell / Utility Helpers
// ---------------------------------------------------------------------------

static bool IsSystemLightTheme() {
    DWORD value = 0;
    DWORD size = sizeof(value);
    LONG ret = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"SystemUsesLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &value,
        &size
    );
    return (ret == ERROR_SUCCESS && value != 0);
}

static int GetTrayIconDimension(HWND hWnd) {
    int cx = 16;
    HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
    if (hUser32) {
        using GetDpiForWindow_t = UINT(WINAPI*)(HWND);
        using GetSystemMetricsForDpi_t = int(WINAPI*)(int, UINT);
        auto pGetDpiForWindow = reinterpret_cast<GetDpiForWindow_t>(
            GetProcAddress(hUser32, "GetDpiForWindow"));
        auto pGetSystemMetricsForDpi = reinterpret_cast<GetSystemMetricsForDpi_t>(
            GetProcAddress(hUser32, "GetSystemMetricsForDpi"));
        if (pGetDpiForWindow && pGetSystemMetricsForDpi) {
            UINT dpi = pGetDpiForWindow(hWnd);
            if (dpi == 0) {
                HWND hTray = FindWindowW(L"Shell_TrayWnd", nullptr);
                if (hTray) dpi = pGetDpiForWindow(hTray);
            }
            if (dpi > 0) {
                cx = pGetSystemMetricsForDpi(SM_CXSMICON, dpi);
                if (cx > 0) return cx;
            }
        }
    }
    cx = GetSystemMetrics(SM_CXSMICON);
    return (cx > 0) ? cx : 16;
}

// Renders the modern Segoe Fluent Icons Bluetooth glyph (\uE702) onto an ARGB HICON
static HICON CreateGlyphIcon(int size, bool isLightTheme) {
    if (size <= 0) size = 16;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size; // Top-down DIB
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* pvBits = nullptr;
    HDC hdcScreen = GetDC(nullptr);
    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HBITMAP hbmColor = CreateDIBSection(hdcMem, &bmi, DIB_RGB_COLORS, &pvBits, nullptr, 0);
    ReleaseDC(nullptr, hdcScreen);

    if (!hbmColor || !pvBits) {
        if (hdcMem) DeleteDC(hdcMem);
        return nullptr;
    }

    // Initialize fully transparent
    memset(pvBits, 0, size * size * 4);

    HBITMAP hbmOld = static_cast<HBITMAP>(SelectObject(hdcMem, hbmColor));
    {
        Gdiplus::Graphics g(hdcMem);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);

        // Segoe Fluent Icons (Windows 11) with fallback to Segoe MDL2 Assets (Windows 10)
        PCWSTR fontName = L"Segoe Fluent Icons";
        Gdiplus::FontFamily fontFamily(fontName);
        if (fontFamily.GetLastStatus() != Gdiplus::Ok) {
            fontName = L"Segoe MDL2 Assets";
        }
        Gdiplus::FontFamily chosenFamily(fontName);

        // Glyphs look crispest when rendered with slight padding
        const Gdiplus::REAL emSize = static_cast<Gdiplus::REAL>(size) * 0.85f;
        Gdiplus::Font font(&chosenFamily, emSize, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

        // Theme adaptive: White on dark taskbars, dark charcoal (RGB 27,27,27) on light
        const Gdiplus::Color fontColor = isLightTheme
            ? Gdiplus::Color(255, 27, 27, 27)
            : Gdiplus::Color(255, 255, 255, 255);
        Gdiplus::SolidBrush brush(fontColor);

        Gdiplus::StringFormat sf;
        sf.SetAlignment(Gdiplus::StringAlignmentCenter);
        sf.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        const WCHAR glyphStr[2] = { 0xE702, 0 }; // Windows 11 Bluetooth glyph
        const Gdiplus::RectF layoutRect(0.0f, 0.0f, static_cast<Gdiplus::REAL>(size), static_cast<Gdiplus::REAL>(size));
        g.DrawString(glyphStr, 1, &font, layoutRect, &sf, &brush);
    }
    SelectObject(hdcMem, hbmOld);
    DeleteDC(hdcMem);

    // Monochrome 1-bit mask required by CreateIconIndirect
    HBITMAP hbmMask = CreateBitmap(size, size, 1, 1, nullptr);

    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = hbmColor;
    ii.hbmMask = hbmMask;
    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hbmColor);
    if (hbmMask) DeleteObject(hbmMask);

    return hIcon;
}

static HICON LoadCurrentIcon(HWND hWnd) {
    const int size = GetTrayIconDimension(hWnd);
    WindhawkUtils::StringSetting styleSetting = WindhawkUtils::StringSetting::make(L"iconStyle");
    PCWSTR style = styleSetting.get();

    // 1. Custom icon path
    if (style && _wcsicmp(style, L"custom") == 0) {
        WindhawkUtils::StringSetting pathSetting = WindhawkUtils::StringSetting::make(L"customIconPath");
        PCWSTR path = pathSetting.get();
        if (path && path[0]) {
            HICON hCustom = nullptr;
            int iconIndex = 0;
            WCHAR parsedPath[MAX_PATH];
            wcsncpy_s(parsedPath, path, _TRUNCATE);
            PWSTR pComma = wcsrchr(parsedPath, L'\\');
            if (pComma) {
                PWSTR pSubComma = wcsrchr(pComma, L',');
                if (pSubComma) {
                    *pSubComma = L'\0';
                    iconIndex = _wtoi(pSubComma + 1);
                }
            }
            ExtractIconExW(parsedPath, iconIndex, nullptr, &hCustom, 1);
            if (hCustom) return hCustom;
        }
    }

    // 2. Native Windows badge (fsquirt.exe)
    if (style && _wcsicmp(style, L"native_badge") == 0) {
        WCHAR szSysDir[MAX_PATH];
        if (GetSystemDirectoryW(szSysDir, MAX_PATH)) {
            PathAppendW(szSysDir, L"fsquirt.exe");
            HICON hNative = nullptr;
            ExtractIconExW(szSysDir, 0, nullptr, &hNative, 1);
            if (hNative) return hNative;
        }
    }

    // 3. Default: Modern Segoe Fluent Icons glyph (\uE702)
    return CreateGlyphIcon(size, IsSystemLightTheme());
}

static void QueueShellWork(std::function<void()> work) {
    if (g_unloading.load(std::memory_order_acquire)) return;
    std::thread([work = std::move(work)] {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        work();
        if (SUCCEEDED(hr)) CoUninitialize();
    }).detach();
}

static void ToggleOrOpenFlyout() {
    const bool toggle = Wh_GetIntSetting(L"toggleFlyout") != 0;
    if (toggle) {
        HWND hFlyout = FindWindowW(L"ControlCenterWindow", nullptr);
        if (hFlyout && IsWindowVisible(hFlyout)) {
            Wh_Log(L"ControlCenterWindow is currently visible; toggling closed.");
            PostMessageW(hFlyout, WM_CLOSE, 0, 0);
            return;
        }
    }

    QueueShellWork([] {
        WindhawkUtils::StringSetting cmdSetting = WindhawkUtils::StringSetting::make(L"targetCommand");
        PCWSTR targetCmd = cmdSetting.get()[0] ? cmdSetting.get() : L"ms-actioncenter:controlcenter/bluetooth";
        Wh_Log(L"Launching Bluetooth flyout: %s", targetCmd);

        SHELLEXECUTEINFOW sei{sizeof(sei)};
        sei.fMask = SEE_MASK_ASYNCOK | SEE_MASK_FLAG_NO_UI;
        sei.lpVerb = L"open";
        sei.lpFile = targetCmd;
        sei.nShow = SW_SHOWNORMAL;
        ShellExecuteExW(&sei);
    });
}

static void ShowContextMenu(HWND hWnd) {
    POINT pt{};
    GetCursorPos(&pt);

    // SetForegroundWindow is necessary so clicking outside dismisses the menu cleanly
    SetForegroundWindow(hWnd);

    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    const bool isPolish = (GetUserDefaultUILanguage() == 0x0415);
    const bool showInMenu = Wh_GetIntSetting(L"showDevicesInMenu") != 0;

    // Optional status items at top showing connected devices and battery
    if (showInMenu) {
        AcquireSRWLockShared(&g_btLock);
        if (g_connectedBtDevices.empty()) {
            AppendMenuW(hMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0,
                        isPolish ? L"(Brak połączonych urządzeń)" : L"(No connected devices)");
        } else {
            for (const auto& dev : g_connectedBtDevices) {
                std::wstring itemText = GetDeviceIcon(dev.name) + dev.name;
                if (dev.battery >= 0) {
                    itemText += L" (🔋 " + std::to_wstring(dev.battery) + L"%)";
                }
                AppendMenuW(hMenu, MF_STRING | MF_DISABLED | MF_GRAYED, 0, itemText.c_str());
            }
        }
        ReleaseSRWLockShared(&g_btLock);
        AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    }

    // Default item: Opens the Bluetooth devices flyout
    AppendMenuW(hMenu, MF_STRING | MF_DEFAULT, IDM_OPEN_FLYOUT,
                isPolish ? L"Bluetooth (Szybkie menu)" : L"Bluetooth (Quick Menu)");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);

    AppendMenuW(hMenu, MF_STRING, IDM_ADD_DEVICE,
                isPolish ? L"Dodaj urządzenie Bluetooth..." : L"Add a Bluetooth Device...");
    AppendMenuW(hMenu, MF_STRING, IDM_SEND_FILE,
                isPolish ? L"Prześlij plik (fsquirt)..." : L"Send a File (fsquirt)...");
    AppendMenuW(hMenu, MF_STRING, IDM_RECV_FILE,
                isPolish ? L"Odbierz plik..." : L"Receive a File...");

    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_OPEN_CPL,
                isPolish ? L"Więcej opcji Bluetooth (aplet)" : L"Bluetooth Options (Control Panel)");
    AppendMenuW(hMenu, MF_STRING, IDM_OPEN_SETTINGS,
                isPolish ? L"Otwórz Ustawienia Bluetooth" : L"Open Bluetooth Settings");

    const UINT cmd = TrackPopupMenuEx(
        hMenu,
        TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
        pt.x, pt.y,
        hWnd,
        nullptr
    );
    DestroyMenu(hMenu);

    switch (cmd) {
        case IDM_OPEN_FLYOUT:
            ToggleOrOpenFlyout();
            break;

        case IDM_ADD_DEVICE:
            QueueShellWork([] {
                Wh_Log(L"Launching DevicePairingWizard.exe /bluetooth");
                ShellExecuteW(nullptr, L"open", L"DevicePairingWizard.exe",
                              L"/bluetooth", nullptr, SW_SHOWNORMAL);
            });
            break;

        case IDM_SEND_FILE:
            QueueShellWork([] {
                ShellExecuteW(nullptr, L"open", L"fsquirt.exe",
                              L"-send", nullptr, SW_SHOWNORMAL);
            });
            break;

        case IDM_RECV_FILE:
            QueueShellWork([] {
                ShellExecuteW(nullptr, L"open", L"fsquirt.exe",
                              L"-receive", nullptr, SW_SHOWNORMAL);
            });
            break;

        case IDM_OPEN_CPL:
            QueueShellWork([] {
                ShellExecuteW(nullptr, L"open", L"control.exe",
                              L"bthprops.cpl", nullptr, SW_SHOWNORMAL);
            });
            break;

        case IDM_OPEN_SETTINGS:
            QueueShellWork([] {
                ShellExecuteW(nullptr, L"open", L"ms-settings:bluetooth",
                              nullptr, nullptr, SW_SHOWNORMAL);
            });
            break;

        default:
            break;
    }
}

// ---------------------------------------------------------------------------
// Tray Window Procedure & Thread
// ---------------------------------------------------------------------------

static LRESULT CALLBACK TrayWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static HICON s_hIcon = nullptr;

    switch (uMsg) {
        case WM_CREATE: {
            s_hIcon = LoadCurrentIcon(hWnd);

            NOTIFYICONDATAW nid{sizeof(nid)};
            nid.hWnd = hWnd;
            nid.uID = TRAY_ICON_UID;
            nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
            nid.uCallbackMessage = WM_APP_TRAYMSG;
            nid.hIcon = s_hIcon;
            wcsncpy_s(nid.szTip, L"Bluetooth", _TRUNCATE);

            if (Shell_NotifyIconW(NIM_ADD, &nid)) {
                nid.uVersion = NOTIFYICON_VERSION_4;
                Shell_NotifyIconW(NIM_SETVERSION, &nid);
                Wh_Log(L"Bluetooth tray icon registered successfully.");
            } else {
                Wh_Log(L"Shell_NotifyIconW NIM_ADD failed: 0x%08X", GetLastError());
            }

            // Start polling timer
            const int intervalSec = Wh_GetIntSetting(L"batteryRefreshInterval");
            const UINT timerInterval = (intervalSec > 0 ? intervalSec : 15) * 1000;
            SetTimer(hWnd, TIMER_BT_POLL, timerInterval, nullptr);

            // Initial query
            TriggerBtQueryAsync();
            return 0;
        }

        case WM_TIMER: {
            if (wParam == TIMER_BT_POLL) {
                TriggerBtQueryAsync();
            }
            return 0;
        }

        case WM_APP_BT_UPDATED: {
            UpdateTrayTooltip(hWnd);
            return 0;
        }

        case WM_APP_TRAYMSG: {
            const UINT notifyEvent = LOWORD(lParam);

            // On hover or mouse interaction, debounce-refresh if last scan was > 3 seconds ago
            if (notifyEvent == NIN_POPUPOPEN || notifyEvent == WM_MOUSEMOVE ||
                notifyEvent == WM_RBUTTONUP || notifyEvent == WM_CONTEXTMENU) {
                if (GetTickCount64() - g_lastQueryTick > 3000) {
                    TriggerBtQueryAsync();
                }
            }

            if (notifyEvent == NIN_SELECT || notifyEvent == WM_LBUTTONUP) {
                Wh_Log(L"Tray icon clicked (LPM); opening flyout.");
                ToggleOrOpenFlyout();
            } else if (notifyEvent == WM_RBUTTONUP || notifyEvent == WM_CONTEXTMENU) {
                Wh_Log(L"Tray icon right-clicked (PPM); opening context menu.");
                ShowContextMenu(hWnd);
            } else if (notifyEvent == WM_LBUTTONDBLCLK) {
                WindhawkUtils::StringSetting dblAction = WindhawkUtils::StringSetting::make(L"doubleClickAction");
                PCWSTR act = dblAction.get();
                if (!act || _wcsicmp(act, L"settings") == 0) {
                    QueueShellWork([] {
                        ShellExecuteW(nullptr, L"open", L"ms-settings:bluetooth", nullptr, nullptr, SW_SHOWNORMAL);
                    });
                } else if (_wcsicmp(act, L"flyout") == 0) {
                    ToggleOrOpenFlyout();
                }
            }
            return 0;
        }

        case WM_SETTINGCHANGE: {
            // Taskbar theme or color scheme updated -> refresh icon color
            Wh_Log(L"WM_SETTINGCHANGE received; updating tray icon.");
            HICON hNewIcon = LoadCurrentIcon(hWnd);
            if (hNewIcon) {
                NOTIFYICONDATAW nid{sizeof(nid)};
                nid.hWnd = hWnd;
                nid.uID = TRAY_ICON_UID;
                nid.uFlags = NIF_ICON;
                nid.hIcon = hNewIcon;
                Shell_NotifyIconW(NIM_MODIFY, &nid);
                if (s_hIcon) DestroyIcon(s_hIcon);
                s_hIcon = hNewIcon;
            }
            return 0;
        }

        case WM_APP_SETTINGS_CHANGED: {
            Wh_Log(L"WM_APP_SETTINGS_CHANGED received; reloading icon, timer and tip.");
            HICON hNewIcon = LoadCurrentIcon(hWnd);
            if (hNewIcon) {
                NOTIFYICONDATAW nid{sizeof(nid)};
                nid.hWnd = hWnd;
                nid.uID = TRAY_ICON_UID;
                nid.uFlags = NIF_ICON;
                nid.hIcon = hNewIcon;
                Shell_NotifyIconW(NIM_MODIFY, &nid);
                if (s_hIcon) DestroyIcon(s_hIcon);
                s_hIcon = hNewIcon;
            }

            const int intervalSec = Wh_GetIntSetting(L"batteryRefreshInterval");
            const UINT timerInterval = (intervalSec > 0 ? intervalSec : 15) * 1000;
            SetTimer(hWnd, TIMER_BT_POLL, timerInterval, nullptr);

            UpdateTrayTooltip(hWnd);
            TriggerBtQueryAsync();
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hWnd, TIMER_BT_POLL);

            NOTIFYICONDATAW nid{sizeof(nid)};
            nid.hWnd = hWnd;
            nid.uID = TRAY_ICON_UID;
            Shell_NotifyIconW(NIM_DELETE, &nid);

            if (s_hIcon) {
                DestroyIcon(s_hIcon);
                s_hIcon = nullptr;
            }
            PostQuitMessage(0);
            return 0;
        }

        default:
            if (g_uTaskbarCreatedMsg != 0 && uMsg == g_uTaskbarCreatedMsg) {
                Wh_Log(L"TaskbarCreated received; restoring tray icon.");
                if (s_hIcon) DestroyIcon(s_hIcon);
                s_hIcon = LoadCurrentIcon(hWnd);

                NOTIFYICONDATAW nid{sizeof(nid)};
                nid.hWnd = hWnd;
                nid.uID = TRAY_ICON_UID;
                nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP;
                nid.uCallbackMessage = WM_APP_TRAYMSG;
                nid.hIcon = s_hIcon;
                wcsncpy_s(nid.szTip, L"Bluetooth", _TRUNCATE);

                if (Shell_NotifyIconW(NIM_ADD, &nid)) {
                    nid.uVersion = NOTIFYICON_VERSION_4;
                    Shell_NotifyIconW(NIM_SETVERSION, &nid);
                }

                const int intervalSec = Wh_GetIntSetting(L"batteryRefreshInterval");
                const UINT timerInterval = (intervalSec > 0 ? intervalSec : 15) * 1000;
                SetTimer(hWnd, TIMER_BT_POLL, timerInterval, nullptr);

                UpdateTrayTooltip(hWnd);
                TriggerBtQueryAsync();
                return 0;
            }
            break;
    }

    return DefWindowProcW(hWnd, uMsg, wParam, lParam);
}

static DWORD WINAPI TrayThreadProc(LPVOID) {
    HRESULT hrCo = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&g_gdiplusToken, &gdiplusStartupInput, nullptr);

    // Register TaskbarCreated message so we know when Explorer restarts
    g_uTaskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");

    // Wait until Shell_TrayWnd exists before creating the icon
    for (int i = 0; i < 40 && !g_unloading.load(std::memory_order_acquire); ++i) {
        if (FindWindowW(L"Shell_TrayWnd", nullptr)) break;
        Sleep(250);
    }

    if (g_unloading.load(std::memory_order_acquire)) {
        Gdiplus::GdiplusShutdown(g_gdiplusToken);
        if (SUCCEEDED(hrCo)) CoUninitialize();
        return 0;
    }

    constexpr WCHAR kClassName[] = L"WindhawkBluetoothTrayMsgWnd";
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = TrayWndProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);

    // Use WS_POPUP (hidden, non-message-only window) to ensure full compatibility with Shell_NotifyIcon
    g_hMsgWnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        kClassName,
        L"",
        WS_POPUP,
        0, 0, 0, 0,
        nullptr,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    if (g_hMsgWnd) {
        MSG msg;
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    UnregisterClassW(kClassName, GetModuleHandleW(nullptr));
    Gdiplus::GdiplusShutdown(g_gdiplusToken);
    if (SUCCEEDED(hrCo)) CoUninitialize();

    return 0;
}

// ---------------------------------------------------------------------------
// Windhawk Mod Lifecycle Callbacks
// ---------------------------------------------------------------------------

BOOL Wh_ModInit() {
    Wh_Log(L">");

    // Ensure we only inject into the primary Explorer shell process hosting the taskbar
    HWND hShell = GetShellWindow();
    if (hShell) {
        DWORD shellPid = 0;
        GetWindowThreadProcessId(hShell, &shellPid);
        if (shellPid != GetCurrentProcessId()) {
            Wh_Log(L"Secondary explorer.exe process detected (PID %u != shell PID %u); skipping.",
                   GetCurrentProcessId(), shellPid);
            return TRUE;
        }
    }

    g_unloading.store(false, std::memory_order_release);
    g_hThread = CreateThread(nullptr, 0, TrayThreadProc, nullptr, 0, nullptr);
    if (!g_hThread) {
        Wh_Log(L"CreateThread failed: 0x%08X", GetLastError());
        return FALSE;
    }

    Wh_Log(L"Taskbar Bluetooth Tray Menu initialized successfully.");
    return TRUE;
}

void Wh_ModSettingsChanged() {
    Wh_Log(L">");
    if (g_hMsgWnd && IsWindow(g_hMsgWnd)) {
        PostMessageW(g_hMsgWnd, WM_APP_SETTINGS_CHANGED, 0, 0);
    }
}

void Wh_ModUninit() {
    Wh_Log(L">");
    g_unloading.store(true, std::memory_order_release);

    if (g_hMsgWnd && IsWindow(g_hMsgWnd)) {
        SendMessageW(g_hMsgWnd, WM_CLOSE, 0, 0);
    }

    if (g_hThread) {
        WaitForSingleObject(g_hThread, 3000);
        CloseHandle(g_hThread);
        g_hThread = nullptr;
    }

    g_hMsgWnd = nullptr;
    Wh_Log(L"Taskbar Bluetooth Tray Menu uninitialized successfully.");
}
