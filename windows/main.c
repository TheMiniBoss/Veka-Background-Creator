#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <objbase.h>
#include <strsafe.h>
#include "movie.h"

static BOOL unpack(int id, LPCWSTR path) {
    HRSRC res = FindResourceW(NULL, MAKEINTRESOURCEW(id), RT_RCDATA);
    if (!res) return FALSE;
    DWORD length = SizeofResource(NULL, res), written = 0;
    HGLOBAL data = LoadResource(NULL, res);
    if (!data || !length) return FALSE;
    HANDLE out = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (out == INVALID_HANDLE_VALUE) return FALSE;
    BOOL ok = WriteFile(out, LockResource(data), length, &written, NULL);
    CloseHandle(out);
    return ok && written == length;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE prev, LPSTR args, int show) {
    WCHAR temp[MAX_PATH], dir[MAX_PATH], guid[40], paths[2][MAX_PATH] = {0};
    LPCWSTR names[] = {L"veka.exe", L"abysses.vk"};
    GUID id;
    DWORD len = GetTempPathW(MAX_PATH, temp), exitCode = 1;
    LPCWSTR error = L"Impossible de préparer le dossier temporaire d’Abysses.";
    if (!len || len >= MAX_PATH || FAILED(CoCreateGuid(&id)) ||
        !StringFromGUID2(&id, guid, 40) ||
        FAILED(StringCchPrintfW(dir, MAX_PATH, L"%lsAbysses-%ls", temp, guid)) ||
        !CreateDirectoryW(dir, NULL)) goto done;

    error = L"Impossible de décompresser les fichiers d’Abysses.";
    for (int i = 0; i < 2; ++i) {
        if (FAILED(StringCchPrintfW(paths[i], MAX_PATH, L"%ls\\%ls", dir, names[i]))) {
            paths[i][0] = 0;
            goto cleanup;
        }
        if (!unpack(101+i, paths[i])) goto cleanup;
    }
    WCHAR marker[MAX_PATH];
    if(FAILED(StringCchPrintfW(marker,MAX_PATH,L"%ls\\Abysses.native",dir)))goto cleanup;
    HANDLE flag=CreateFileW(marker,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(flag==INVALID_HANDLE_VALUE)goto cleanup;
    CloseHandle(flag);
    STARTUPINFOW startup = { .cb = sizeof(STARTUPINFOW) };
    PROCESS_INFORMATION process = {0};
    WCHAR cmd[] = L"veka.exe run abysses.vk --view Abysses --size 1280x800 --title Abysses";
    error = L"Impossible de lancer le moteur Veka.";
    if (!CreateProcessW(paths[0], cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW,
                        NULL, dir, &startup, &process)) { DeleteFileW(marker); goto cleanup; }
    CloseHandle(process.hThread);
    WCHAR job[MAX_PATH],ready[MAX_PATH];
    StringCchPrintfW(job,MAX_PATH,L"%ls\\movie.job",dir);
    StringCchPrintfW(ready,MAX_PATH,L"%ls\\movie.ready",dir);
    HRESULT com=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    INITCOMMONCONTROLSEX controls={sizeof(controls),ICC_PROGRESS_CLASS};
    InitCommonControlsEx(&controls);
    for(;;){
        DWORD state=WaitForSingleObject(process.hProcess,200);
        if(GetFileAttributesW(ready)!=INVALID_FILE_ATTRIBUTES){
            if(SUCCEEDED(com))exportMovie(job);
            else MessageBoxW(NULL,L"Initialisation COM impossible.",L"Abysses",MB_ICONERROR);
            DeleteFileW(job);
            DeleteFileW(ready);
        }
        if(state!=WAIT_TIMEOUT)break;
    }
    if(SUCCEEDED(com))CoUninitialize();
    DeleteFileW(job);
    DeleteFileW(ready);
    DeleteFileW(marker);
    GetExitCodeProcess(process.hProcess, &exitCode);
    CloseHandle(process.hProcess);
    error = exitCode == 0 ? NULL : exitCode == 0xc0000135 ?
        L"Installez Microsoft Visual C++ Redistributable x64 puis relancez Abysses." :
        L"Veka s’est arrêté avec une erreur.";
cleanup:
    for (int i = 0; i < 2; ++i) if (paths[i][0]) DeleteFileW(paths[i]);
    RemoveDirectoryW(dir);
done:
    if (error) MessageBoxW(NULL, error, L"Abysses", MB_ICONERROR);
    return (int)exitCode;
}
