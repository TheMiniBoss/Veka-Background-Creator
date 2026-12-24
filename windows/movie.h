#pragma once
#define COBJMACROS
#include <initguid.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <commdlg.h>
#include <commctrl.h>
#include "render.h"

// Resolve these only on export so editions without Media Foundation can still run the editor.
static HRESULT (WINAPI *startupMF)(ULONG,DWORD);
static HRESULT (WINAPI *shutdownMF)(void);
static HRESULT (WINAPI *newType)(IMFMediaType**);
static HRESULT (WINAPI *newBuffer)(DWORD,IMFMediaBuffer**);
static HRESULT (WINAPI *newSample)(IMFSample**);
static HRESULT (WINAPI *newWriter)(LPCWSTR,IMFByteStream*,IMFAttributes*,IMFSinkWriter**);

#define TRY(call) do { hr=(call); if(FAILED(hr)) goto end; } while(0)
static HRESULT configure(IMFMediaType *t,const Scene *s,BOOL output){
    HRESULT hr;
    TRY(IMFMediaType_SetGUID(t,&MF_MT_MAJOR_TYPE,&MFMediaType_Video));
    TRY(IMFMediaType_SetGUID(t,&MF_MT_SUBTYPE,output?&MFVideoFormat_H264:&MFVideoFormat_NV12));
    TRY(IMFMediaType_SetUINT64(t,&MF_MT_FRAME_SIZE,((UINT64)s->w<<32)|s->h));
    TRY(IMFMediaType_SetUINT64(t,&MF_MT_FRAME_RATE,((UINT64)s->fps<<32)|1));
    TRY(IMFMediaType_SetUINT64(t,&MF_MT_PIXEL_ASPECT_RATIO,((UINT64)1<<32)|1));
    TRY(IMFMediaType_SetUINT32(t,&MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
    if(output){
        DWORD bitrate=(DWORD)(s->w*s->h*s->fps*.45);
        TRY(IMFMediaType_SetUINT32(t,&MF_MT_AVG_BITRATE,bitrate>100000000?100000000:bitrate));
    }else{
        TRY(IMFMediaType_SetUINT32(t,&MF_MT_DEFAULT_STRIDE,s->w));
        TRY(IMFMediaType_SetUINT32(t,&MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT601));
    }
end:
    return hr;
}

// Even tile boundaries keep the 2x2 chroma blocks independent. The calling
// thread shares the work and waits before handing the single buffer to MF.
typedef struct {
    Frame frame;
    volatile LONG next;
    PTP_WORK work;
    DWORD helpers;
} Renderer;

static VOID CALLBACK drawTiles(PTP_CALLBACK_INSTANCE instance, PVOID context, PTP_WORK work){
    Renderer *r=(Renderer*)context;
    int width=r->frame.s->w;
    for(;;){
        int x=InterlockedExchangeAdd(&r->next,64);
        if(x>=width)break;
        tile(&r->frame,x,x+64>width?width:x+64);
    }
}

static HRESULT push(IMFSinkWriter *writer,DWORD stream,const Scene *s,int i,Renderer *r){
    IMFMediaBuffer *buffer=NULL;
    IMFSample *sample=NULL;
    BYTE *data;
    DWORD length=s->w*s->h*3/2;
    HRESULT hr;
    // Round absolute positions, never accumulate the truncated frame interval.
    LONGLONG start=10000000LL*i/s->fps,stop=10000000LL*(i+1)/s->fps;
    TRY(newBuffer(length,&buffer));
    TRY(IMFMediaBuffer_Lock(buffer,&data,NULL,NULL));
    prepare(&r->frame,s,i,data);
    r->next=0;
    for(DWORD j=0;j<r->helpers;j++)SubmitThreadpoolWork(r->work);
    drawTiles(NULL,r,NULL);
    if(r->work)WaitForThreadpoolWorkCallbacks(r->work,FALSE);
    TRY(IMFMediaBuffer_Unlock(buffer));
    TRY(IMFMediaBuffer_SetCurrentLength(buffer,length));
    TRY(newSample(&sample));
    TRY(IMFSample_AddBuffer(sample,buffer));
    TRY(IMFSample_SetSampleTime(sample,start));
    TRY(IMFSample_SetSampleDuration(sample,stop-start));
    TRY(IMFSinkWriter_WriteSample(writer,stream,sample));
end:
    if(sample)IMFSample_Release(sample);
    if(buffer)IMFMediaBuffer_Release(buffer);
    return hr;
}

static HRESULT encode(LPCWSTR path,const Scene *s,HWND win,HWND bar){
    IMFSinkWriter *writer=NULL;
    IMFMediaType *out=NULL,*in=NULL;
    DWORD stream;
    HRESULT hr;
    int total=s->seconds*s->fps;
    Renderer r={0};
    SYSTEM_INFO sys;
    GetSystemInfo(&sys);
    r.work=CreateThreadpoolWork(drawTiles,&r,NULL);
    if(r.work && sys.dwNumberOfProcessors>1){
        r.helpers=sys.dwNumberOfProcessors>12?11:sys.dwNumberOfProcessors-1;
    }
    TRY(newWriter(path,NULL,NULL,&writer));
    TRY(newType(&out));
    TRY(configure(out,s,TRUE));
    TRY(IMFSinkWriter_AddStream(writer,out,&stream));
    TRY(newType(&in));
    TRY(configure(in,s,FALSE));
    TRY(IMFSinkWriter_SetInputMediaType(writer,stream,in,NULL));
    TRY(IMFSinkWriter_BeginWriting(writer));
    SendMessageW(bar,PBM_SETRANGE32,0,total);
    ULONGLONG start=GetTickCount64();
    for(int i=0;i<total;i++){
        MSG msg;
        while(PeekMessageW(&msg,NULL,0,0,PM_REMOVE)){
            if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE)DestroyWindow(win);
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if(!IsWindow(win)){ hr=E_ABORT;goto end; }
        TRY(push(writer,stream,s,i,&r));
        if((i+1)%5==0 || i==0){
            WCHAR title[128];
            ULONGLONG elapsed=GetTickCount64()-start;
            DWORD remaining=(DWORD)((elapsed*(total-i-1)/(i+1)+500)/1000);
            StringCchPrintfW(title,128,L"Abysses · %d / %d · reste ≈ %lu min %02lu s",i+1,total,remaining/60,remaining%60);
            SetWindowTextW(win,title);
        }
        SendMessageW(bar,PBM_SETPOS,i+1,0);
    }
    SetWindowTextW(win,L"Abysses · Finalisation du MP4");
    TRY(IMFSinkWriter_Finalize(writer));
end:
    if(r.work)CloseThreadpoolWork(r.work);
    if(out)IMFMediaType_Release(out);
    if(in)IMFMediaType_Release(in);
    if(writer)IMFSinkWriter_Release(writer);
    return hr;
}
#undef TRY

static void exportMovie(LPCWSTR job){
    static Scene s;
    FILE *f=_wfopen(job,L"rb");
    BOOL valid=f && parse(f,&s);
    if(f)fclose(f);
    if(!valid){
        MessageBoxW(NULL,L"Les données de la composition sont incomplètes.",L"Abysses",MB_ICONERROR);
        return;
    }
    HMODULE platform=LoadLibraryExW(L"mfplat.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE rw=LoadLibraryExW(L"mfreadwrite.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(platform && rw){
        startupMF=(void*)GetProcAddress(platform,"MFStartup");
        shutdownMF=(void*)GetProcAddress(platform,"MFShutdown");
        newType=(void*)GetProcAddress(platform,"MFCreateMediaType");
        newBuffer=(void*)GetProcAddress(platform,"MFCreateMemoryBuffer");
        newSample=(void*)GetProcAddress(platform,"MFCreateSample");
        newWriter=(void*)GetProcAddress(rw,"MFCreateSinkWriterFromURL");
    }
    if(!platform||!rw||!startupMF||!shutdownMF||!newType||!newBuffer||!newSample||!newWriter||
       FAILED(startupMF(MF_VERSION,MFSTARTUP_FULL))){
        MessageBoxW(NULL,L"Media Foundation indisponible. Sur Windows N, installez le Media Feature Pack.",L"Abysses",MB_ICONERROR);
        goto leave;
    }
    WCHAR path[MAX_PATH]=L"Abysses.mp4",partial[MAX_PATH],id[40];
    WCHAR home[MAX_PATH];
    DWORD len=GetEnvironmentVariableW(L"USERPROFILE",home,MAX_PATH);
    OPENFILENAMEW dialog={.lStructSize=sizeof(dialog),.lpstrFile=path,.nMaxFile=MAX_PATH,
        .lpstrInitialDir=len && len<MAX_PATH?home:NULL,
        .lpstrTitle=L"Abysses · Enregistrer la boucle",.lpstrDefExt=L"mp4",
        .lpstrFilter=L"Vidéo MP4 (*.mp4)\0*.mp4\0",.nFilterIndex=1,
        .Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST};
    if(GetSaveFileNameW(&dialog)){
        // Render beside the destination. Only replace it after successful finalization.
        GUID guid;
        HRESULT hr=E_FAIL;
        if(SUCCEEDED(CoCreateGuid(&guid)) && StringFromGUID2(&guid,id,40) &&
           SUCCEEDED(StringCchPrintfW(partial,MAX_PATH,L"%.*ls%ls.mp4",(int)dialog.nFileOffset,path,id))){
            HWND win=CreateWindowExW(WS_EX_TOPMOST,L"STATIC",L"Abysses · Export MP4",
                 WS_CAPTION|WS_SYSMENU|WS_VISIBLE|WS_CLIPCHILDREN, CW_USEDEFAULT,CW_USEDEFAULT,430,134,
                 NULL,NULL,GetModuleHandle(NULL),NULL);
            if(win){
                CreateWindowW(L"STATIC",L"Encodage en cours · Échap ou fermer pour annuler",
                    WS_CHILD|WS_VISIBLE,12,10,395,24,win,NULL,NULL,NULL);
                HWND bar=CreateWindowW(PROGRESS_CLASSW,NULL,WS_CHILD|WS_VISIBLE,12,44,390,25,win,NULL,NULL,NULL);
                hr=encode(partial,&s,win,bar);
                if(IsWindow(win))DestroyWindow(win);
                if(SUCCEEDED(hr)&&!MoveFileExW(partial,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
                    hr=HRESULT_FROM_WIN32(GetLastError());
                if(FAILED(hr))DeleteFileW(partial);
            }
        }
        if(SUCCEEDED(hr))MessageBoxW(NULL,path,L"Abysses · Vidéo enregistrée",MB_OK|MB_ICONINFORMATION);
        else if(hr!=E_ABORT){
            WCHAR msg[256];
            StringCchPrintfW(msg,256,L"Échec de l’export MP4 (0x%08lX). Vérifiez le dossier et l’espace libre ou essayez 720p à 30 i/s.",(DWORD)hr);
            MessageBoxW(NULL,msg,L"Abysses",MB_ICONERROR);
        }
    }
    shutdownMF();
leave:
    if(rw)FreeLibrary(rw);
    if(platform)FreeLibrary(platform);
}
