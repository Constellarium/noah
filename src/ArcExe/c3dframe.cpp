// c3dframe.cpp - C3dFrame, the base of every screen that draws with the
// 3D device: the field, the title and logo screens, the intro movie and
// the world map. It owns the game's main loop: one pass of Run is one frame.

#include "Common.h"
// Input.h comes before Frame3d.h so IsKeyDown is emitted before Get3dView,
// as in the original. Run is the first user of both.
#include "Input.h"
#include "Frame3d.h"
#include "3dContext.h"
#include "3dView.h"
#include "RC.h"
#include "Device.h"
#include "App.h"
#include "SceneManager.h"

// C3dFrame has no script name, so the registrar only enters it in the prototype map.
IMPLEMENT_FACTORY(C3dFrame)

C3dFrame::C3dFrame()
{
}

C3dFrame::~C3dFrame()
{
}

void C3dFrame::Begin()
{
    CFrame::Begin();
    m_rc = g_h.GetRC();
}

// The main loop. It runs until Stop clears the running flag (a scene
// change) or the window is closed (WM_CLOSE sets g_quit).
void C3dFrame::Run()
{
    while (m_running && !g_quit)
    {
        PumpMessages();
        if (IsActionDown(ACTION_CANCEL))
            g_sceneManager.Quit();
        g_pads.Update();

        Get3dContext()->Update();
        Get3dView()->Update();

        // Present runs even when BeginScene failed.
        m_rc->Clear(0);
        if (m_rc->BeginScene())
        {
            Get3dView()->Draw(m_rc);
            m_rc->EndScene();
        }
        m_rc->Present();
    }
}

void C3dFrame::End()
{
    CFrame::End();
    g_h.DeleteRC(m_rc);
}
