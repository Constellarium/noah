// cmovieframe.cpp - the intro movie, shown after the logo flashes and
// before the title screen.
//
#include "Common.h"
#include "MovieFrame.h"
#include "Device.h"
#include "Input.h"
#include "Controller.h"
#include "App.h"
#include "SceneManager.h"
#include "PlaneConsts.h"

// Declared first: precompiled-header .bss is in reverse declaration
// order, and this sits right after the registrar.
IAMMultiMediaStream* g_mmStream;

// CMovieFrame has no script name, so the registrar only enters it in the prototype map.
IMPLEMENT_FACTORY(CMovieFrame)

CMovieFrame::CMovieFrame()
{
}

CMovieFrame::~CMovieFrame()
{
}

// The movie itself is started by Run.
void CMovieFrame::Begin()
{
    C3dFrame::Begin();
    ResetFrameTimer();
}

// Build the stream: DirectShow reads the file, the video goes to a
// DirectDraw sample surface and the sound straight to DirectSound.
// No result is checked, so a missing file or codec shows up later, when
// the first Update fails and Run ends at once.
void CMovieFrame::Play(const char* file)
{
    IDirectDraw4* ddraw = g_h.GetDirectDraw();
    WCHAR wideName[128];

    CoInitialize(NULL);
    CoCreateInstance(CLSID_AMMultiMediaStream, NULL, CLSCTX_INPROC_SERVER,
                     IID_IAMMultiMediaStream, (void**)&g_mmStream);
    g_mmStream->Initialize(STREAMTYPE_READ, 0, NULL);
    g_mmStream->AddMediaStream(ddraw, &MSPID_PrimaryVideo, 0, NULL);
    if (g_directSound != NULL)
        g_mmStream->AddMediaStream(g_directSound, &MSPID_PrimaryAudio,
                                   AMMSF_ADDDEFAULTRENDERER, NULL);

    MultiByteToWideChar(CP_ACP, 0, file, -1, wideName, 128);
    g_mmStream->OpenFile(wideName, 0);
    g_mmStream->AddRef();
    g_mmStream->Release();

    g_mmStream->GetMediaStream(MSPID_PrimaryVideo, &m_videoStream);
    m_videoStream->QueryInterface(IID_IDirectDrawMediaStream,
                                  (void**)&m_ddStream);
    m_ddStream->CreateSample(NULL, NULL, 0, &m_sample);
    m_sample->GetSurface(&m_surface, NULL);
    m_surface->QueryInterface(IID_IDirectDrawSurface4, (void**)&m_surface4);

    g_mmStream->SetState(STREAMSTATE_RUN);
}

// Stop the stream and release the interfaces. GetSurface added a
// reference to m_surface that is never released; this is harmless,
// because the sample that owns the surface is released here as well and
// the movie plays only once.
void CMovieFrame::Close()
{
    g_mmStream->SetState(STREAMSTATE_STOP);
    g_mmStream->Release();
    g_mmStream = NULL;
    m_videoStream->Release();
    m_ddStream->Release();
    m_sample->Release();
    m_surface4->Release();
    CoUninitialize();
}

// One pass per movie frame. Each pass waits in Update for the next
// frame to be drawn into the sample surface.
void CMovieFrame::Run()
{
    Play("movie/arcturus.avi");

    while (1)
    {
        PumpMessages();
        g_pads.Update();
        g_mouse.Poll();

        if (IsActionDown(ACTION_CANCEL) ||
            g_keyPad->GetButton(BUTTON_ACTION0) == KEY_PRESSED ||
            g_keyPad->GetButton(BUTTON_ACTION1) == KEY_PRESSED ||
            IsActionDown(ACTION_CONFIRM) ||
            g_mouse.GetLeftButton() == KEY_PRESSED)
            break;

        // Anything but S_OK, for example MS_S_ENDOFSTREAM, ends the movie.
        if (m_sample->Update(0, NULL, NULL, 0) != S_OK)
            break;

        if (m_surface4->IsLost())
            m_surface4->Restore();
        if (g_h.GetFrontSurface()->IsLost())
            g_h.RestoreSurfaces();

        g_h.GetBackSurface()->Blt(NULL, m_surface4, NULL, DDBLT_WAIT, NULL);
        g_h.ShowFrame();
    }

    Close();
    g_sceneManager.ChangeScene("title");
}
