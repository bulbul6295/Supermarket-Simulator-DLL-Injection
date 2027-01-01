// Açık oyunu bulur, DLL'i yükler.
#include <windows.h>
#include <tlhelp32.h>
#include <cstdio>
#include <string>

static void Soyle(const wchar_t* s) { DWORD w; WriteConsoleW(GetStdHandle(STD_OUTPUT_HANDLE), s, (DWORD)wcslen(s), &w, nullptr); }
static int Son(const wchar_t* s, int kod) { Soyle(s); Soyle(L"\n"); if (GetEnvironmentVariableW(L"BULBUL_BEKLEME", nullptr, 0) == 0) Sleep(kod ? 15000 : 4000); return kod; }

static DWORD Oyun(const wchar_t* ad)
{
    PROCESSENTRY32W p{ sizeof p };
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    DWORD id = 0;
    if (s == INVALID_HANDLE_VALUE) return 0;
    for (BOOL v = Process32FirstW(s, &p); v; v = Process32NextW(s, &p)) if (!_wcsicmp(p.szExeFile, ad)) id = p.th32ProcessID;
    CloseHandle(s);
    return id;
}

static bool Modul(DWORD id, const wchar_t* ad)
{
    MODULEENTRY32W m{ sizeof m };
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, id);
    for (int i = 0; i < 20 && s == INVALID_HANDLE_VALUE && GetLastError() == ERROR_BAD_LENGTH; i++) { // liste değişirken geçici hata verir
        Sleep(10);
        s = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, id);
    }
    if (s == INVALID_HANDLE_VALUE) return false;
    bool var = false;
    for (BOOL v = Module32FirstW(s, &m); v && !var; v = Module32NextW(s, &m)) var = !_wcsicmp(m.szModule, ad);
    CloseHandle(s);
    return var;
}

int wmain(int n, wchar_t** a)
{
    const wchar_t* ad = n > 1 ? a[1] : L"Supermarket Simulator.exe";
    SetConsoleTitleW(L"Bülbül");
    wchar_t yol[1024];
    GetModuleFileNameW(nullptr, yol, 1024);
    std::wstring dll = yol;
    dll = dll.substr(0, dll.rfind(L'\\') + 1) + L"Bulbul.dll";
    if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) return Son(L"Bulbul.dll bulunamadı. Zip'in tamamını bir klasöre çıkar.", 1);

    DWORD id = Oyun(ad);
    if (!id) Soyle(L"Oyun açık değil. Supermarket Simulator'ı aç, bekliyorum...\n");
    while (!id) { Sleep(1000); id = Oyun(ad); }
    if (Modul(id, L"Bulbul.dll")) return Son(L"Bülbül zaten çalışıyor. Oyunda F6'ya bas.", 0);
    for (int i = 0; i < 120 && !Modul(id, L"GameAssembly.dll"); i++) Sleep(500);

    HANDLE p = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, id);
    if (!p) return Son(L"Oyuna erişilemedi. Oyun yönetici olarak açıldıysa normal şekilde aç.", 1);
    size_t boy = (dll.size() + 1) * sizeof(wchar_t);
    void* yer = VirtualAllocEx(p, nullptr, boy, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    HANDLE t = nullptr;
    if (yer && WriteProcessMemory(p, yer, dll.c_str(), boy, nullptr))
        t = CreateRemoteThread(p, nullptr, 0, (LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"), yer, 0, nullptr);
    if (t) { WaitForSingleObject(t, 15000); CloseHandle(t); }
    if (yer) VirtualFreeEx(p, yer, 0, MEM_RELEASE);
    CloseHandle(p);
    if (!Modul(id, L"Bulbul.dll")) return Son(L"Yüklenemedi. Virüs programı engellemiş olabilir.", 1);
    return Son(L"Hazır! Oyuna dön: kasada V'yi basılı tut ya da F6 ile menüyü aç.", 0);
}
