#include <windows.h>
#include <iostream>
#include <string>

extern "C" DWORD64 jmpBack = NULL;
extern "C" void function();
extern "C" DWORD64 var = NULL;

bool Hook(LPVOID hookAddress, LPVOID func, SIZE_T lengthInBytes, BYTE *buffer)
{
    if (lengthInBytes >= 14)
    {
        DWORD protection;
        VirtualProtect(hookAddress, lengthInBytes, PAGE_EXECUTE_READWRITE, &protection);
        memcpy(buffer, hookAddress, lengthInBytes);
        DWORD64 absoluteAddr = (DWORD64)func;
        *(DWORD64*)hookAddress = 0x0000000025FF;
        *(DWORD64*)((DWORD64)hookAddress + 6) = absoluteAddr;
        DWORD temp;
        VirtualProtect(hookAddress, lengthInBytes, protection, &temp);
        return true;
    }
    else
        return false;
}

bool restore(LPVOID hookAddress, SIZE_T lengthInBytes, BYTE* code)
{
    try
    {
        DWORD protection;
        VirtualProtect(hookAddress, lengthInBytes, PAGE_EXECUTE_READWRITE, &protection);
        for (int i = 0; i <= lengthInBytes - 1; i++)
            *(BYTE*)((DWORD64)hookAddress + i) = code[i];
        DWORD temp;
        VirtualProtect(hookAddress, lengthInBytes, protection, &temp);
        delete(code);
        return 1;
    }
    catch (...)
    {
        MessageBoxA(NULL, "Error in restoring byte code!", "bool restore()", NULL);
        return 0;
    }
}


/*_declspec(naked) void function()
{
    _asm 
    {
        sub eax, 0
        jmp [jmpBack]
    }
}*/


DWORD WINAPI NotMainThread(LPVOID param)
{
    SIZE_T hookLength = 14;
    DWORD64 mainModule = (DWORD64)GetModuleHandleW(L"Test.exe");
    if (mainModule)
    {
        DWORD64 mainAddr = mainModule + 0x12270;
        DWORD64 hookAddr = mainAddr + 0x2B;
        var = mainModule + 0x1D048;
        jmpBack = hookAddr + hookLength;
        BYTE* buffer = (BYTE*)malloc(sizeof(BYTE) * hookLength);
        if (Hook((LPVOID)hookAddr, &function, hookLength, buffer))
        {
            MessageBoxA(NULL, "Hook successeful!", "Success", NULL);
        }
        else
            MessageBoxA(NULL, "Hook failed!", "Fail", NULL);
        while (true)
        {
            if (GetAsyncKeyState(VK_DELETE))
                break;
            Sleep(100);
        }
        if (buffer != nullptr)
        {
            if (restore((LPVOID)hookAddr, hookLength, buffer))
            {
                MessageBoxA(NULL, "Uninjecting!", "Success", NULL);
                FreeLibraryAndExitThread((HMODULE)param, 0);
                return 0;
            }
        }
    }
    return 0;
}


BOOL APIENTRY DllMain( HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        MessageBox(NULL, L"DLL is inside!", L"Success!", NULL);
        CreateThread(NULL, NULL, NotMainThread, hModule, NULL, nullptr);
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

