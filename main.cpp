#include "overlay.h"
#include "driver.h"
#include "hus.hpp"
#include <signal.h>
#include "slavedriver.h"
#include <string>
#include <iostream>
#include <Windows.h>

void SetConsoleColor(int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hConsole && hConsole != INVALID_HANDLE_VALUE) {
        SetConsoleTextAttribute(hConsole, color);
    }
}

void signal_handler(int signal) {
    exit(0);
}

DWORD processID = 0;

int main(int, char**)
{
    system("chcp 65001 >nul");

    // Bypass all integrity/anti-debug checks for simplicity
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hConsole && hConsole != INVALID_HANDLE_VALUE) {
        SMALL_RECT windowSize = { 0, 0, 120, 35 };
        SetConsoleWindowInfo(hConsole, TRUE, &windowSize);
        SetConsoleTitleA("4NOKS.GG LOADER (WE HATE JEWS)");
    }

    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    SetConsoleCtrlHandler([](DWORD dwCtrlType) -> BOOL {
        return TRUE;
        }, TRUE);

    // Professional Red NOKS Header
    SetConsoleColor(12);
    std::cout << R"(
    ╔══════════════════════════════════════════════════════════════════════════════╗
    ║                                     MADE BY @UGFLYAF / @4NOKS                ║
    ║                                                                              ║
    ║                                                                              ║  
    ║       ███╗   ██╗ ██████╗ ██╗  ██╗███████╗                                    ║ 
    ║       ████╗  ██║██╔═══██╗██║ ██╔╝██╔════╝                                    ║
    ║       ██╔██╗ ██║██║   ██║█████╔╝ ███████╗                                    ║
    ║       ██║╚██╗██║██║   ██║██╔═██╗ ╚════██║                                    ║
    ║       ██║ ╚████║╚██████╔╝██║  ██╗███████║                                    ║         
    ║       ╚═╝  ╚═══╝ ╚═════╝ ╚═╝  ╚═╝╚══════╝                                    ║   
    ║                                                                              ║
    ║                                                                              ║
    ║                                                                              ║
    ║                                                                              ║
    ╚══════════════════════════════════════════════════════════════════════════════╝
)" << std::endl << std::endl;
    SetConsoleColor(7);

    SetConsoleColor(12);
    std::cout << "  [+] ";
    SetConsoleColor(7);
    std::cout << "Initializing...";
    Sleep(1200);

    // Skip auth, assume authenticated
    SetConsoleColor(12);
    std::cout << "\n  [+] ";
    SetConsoleColor(7);
    std::cout << "FUCK YOU! by @uglyaf";
    Sleep(1500);

    system("cls");

    SetConsoleColor(12);
    std::cout << "  [+] ";
    SetConsoleColor(7);
    std::cout << "WELCOME NIGGER! ";
    Sleep(1500);

    SetConsoleColor(12);
    std::cout << "\n  [+] ";
    SetConsoleColor(7);
    std::cout << "LOADING... HA U THOUGHT GET RATTED!";
    Sleep(1500);

    // Driver loading section (keep your existing driver logic)
    if (!Kernel->driverconnect())
    {
        SetConsoleColor(12);
        std::cout << "\n  [+] ";
        SetConsoleColor(7);
        std::cout << "JK Loading some shit...";

        HANDLE handle = intel_driver::Load(true);
        if (handle == INVALID_HANDLE_VALUE) {
            MessageBoxA(0, "ERROR | Restart PC!", "INFO", 0);
            return 1;
        }

        private_m::MapDriver(handle, driver);
        intel_driver::Unload(handle);

        SetConsoleColor(12);
        std::cout << "\n  [+] ";
        SetConsoleColor(7);
        std::cout << "Libary loaded sucessfully!";
    }
    else
    {
        SetConsoleColor(12);
        std::cout << "\n  [+] ";
        SetConsoleColor(7);
        std::cout << "Libary found!";
    }

    if (!Kernel->driverconnect())
    {
        SetConsoleColor(12);
        std::cout << "\n  [!] ";
        SetConsoleColor(7);
        std::cout << "Please Load The Driver";
        Sleep(3500);
        exit(1);
    }

    Sleep(1000);
    std::cout << "\n  [+] Waiting For Fortnite" << std::endl;

    while (processID == 0) {
        processID = Kernel->get_process_id(L"FortniteClient-Win64-Shipping.exe");
        if (processID == 0) {
            Sleep(800);
        }
    }

    Kernel->g_process_id = processID;
    Sleep(1000);
    SetConsoleColor(12);
    std::cout << "\n  [+] ";
    SetConsoleColor(7);
    std::cout << "Fortnite found...";

    Kernel->g_process_base = Kernel->get_base_address();
    base_address = Kernel->g_process_base;
    if (!Kernel->g_process_base)
    {
        SetConsoleColor(12);
        std::cout << "\n  [!] ";
        SetConsoleColor(7);
        std::cout << "Failed to get Base Address";
        Sleep(3000);
        return 1;
    }
    Kernel->g_process_cr3 = Kernel->get_cr3();

    globals.ScreenWidth = GetSystemMetrics(SM_CXSCREEN);
    globals.ScreenHeight = GetSystemMetrics(SM_CYSCREEN);

    system("cls");
    SetConsoleColor(12);
    std::cout << "\n\n\n  [+] ";
    SetConsoleColor(7);
    std::cout << "Press [ENTER] in Lobby!";

    while (!(GetAsyncKeyState(VK_RETURN) & 0x8000)) {
        Sleep(10);
    }

    system("cls");
    SetConsoleColor(12);
    std::cout << "\n\n\n  [+] ";
    SetConsoleColor(7);
    std::cout << "Loaded! Menu Key : F2";
    Sleep(250);
    overlay::start();
    return 0;
}
