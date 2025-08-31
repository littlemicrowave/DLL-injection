#include <iostream>
#include <windows.h>
#include <thread>
#include <libloaderapi.h>
#include <TlHelp32.h>

using namespace std;

bool getProcId(const wchar_t* processName, DWORD &pId)
{
	PROCESSENTRY32* Entry32 = new PROCESSENTRY32();
	Entry32->dwSize = sizeof(PROCESSENTRY32);
	HANDLE pslist = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);
	if (pslist == INVALID_HANDLE_VALUE)
	{
		std::cout << "[-] Fail in getting list of processes";
		return false;
	}
	else
		while (Process32Next(pslist, Entry32))
		{
			if (wcscmp(processName, Entry32->szExeFile) == 0)
			{
				pId = Entry32->th32ProcessID;
				return true;
			}
		}
	CloseHandle(pslist);
	delete(Entry32);
	return false;
}

/*
void getProcId(const wchar_t* window, DWORD &pId)
{
	GetWindowThreadProcessId(FindWindow(NULL, window), &pId);
}*/

void error(const wchar_t* error_title, const wchar_t* error_message)
{
	MessageBox(NULL, error_message, error_title, NULL);
	exit(-1);
}

bool file_exists(const wchar_t* file_name)
{
	struct stat buffer;
	size_t i = wcslen(file_name) + 1;
	char* pMBBuffer = (char*)malloc(i);
	wcstombs_s(NULL, pMBBuffer, i, file_name, i - 1);
	return (stat(pMBBuffer, &buffer) == 0);
}

int main()
{
	DWORD pId = NULL;
	wchar_t dll_path[MAX_PATH];
	const wchar_t *dll_name = L"TestDLL.dll";
	const wchar_t *exec = L"Test.exe";
	if (!file_exists(dll_name))
	{
		error(L"File_exist", L"Dll doesn't exist");
		return 0;
	}

	if (!GetFullPathName(dll_name, MAX_PATH, dll_path, NULL))
	{
		error(L"GetFullPathName", L"Can't get dll path");
		return 0;
	}
	cout << "[+] Waiting for process...\n";
	do 
	{
		getProcId((wchar_t*)exec, pId);
		Sleep(100);
		if (pId != NULL)
			cout << "[+] Process found!\n";
	} while (pId == NULL);

	HANDLE process = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pId);
	if (!process)
	{
		error(L"OpenProcess", L"Failed to open a handle to a process");
	}
	else
	{
		PVOID allocatedMemory = VirtualAllocEx(process, nullptr, sizeof(dll_path) + sizeof(wchar_t), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		if (!allocatedMemory)
		{
			error(L"VirtualAllocEx", L"Failed to allocate memory");
		}
		else
		{
			SIZE_T written;
			if (!WriteProcessMemory(process, allocatedMemory, dll_path, sizeof(dll_path) + sizeof(wchar_t), &written))
			{
				error(L"WriteProcessMemory", L"Error in writing DLL path to the target");
			}
			else
			{
				HANDLE thread = CreateRemoteThread(process, nullptr, NULL, (LPTHREAD_START_ROUTINE)LoadLibraryW, allocatedMemory, NULL, nullptr);
				if (!thread)
				{
					error(L"CreateRemoteThread", L"Failed to create remote thread");
				}
				else
				{
					WaitForSingleObject(thread, INFINITE);
					VirtualFreeEx(process, allocatedMemory, NULL, MEM_RELEASE);
					MessageBox(NULL, L"Successefully injected!", L"Success", NULL);
					cout << "[+] Successefully injected!\n";
					CloseHandle(process);
					return 1;
				}
			}
		}
	}
	return 0;
}
