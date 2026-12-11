//*****************************************************************************
// File: LoadingScene.h
//*****************************************************************************

#if !defined(AFX_LOADINGSCENE_H__D5107C47_C7D8_49B8_8056_B21DDC7DACE0__INCLUDED_)
#define AFX_LOADINGSCENE_H__D5107C47_C7D8_49B8_8056_B21DDC7DACE0__INCLUDED_

#pragma once

#include "Render/Sprites/Sprite.h"
#include "UI/Legacy/FullscreenBackdrop.h"

#define LDS_BACK_MAX	4

class CLoadingScene
{
protected:
    CSprite	m_asprBack[LDS_BACK_MAX];
    CFullscreenBackdrop m_backdrop;

public:
    CLoadingScene();
    virtual ~CLoadingScene();

    void Create();
    void Release();
    void Render();
};

// The renderer submits a frame's draw commands in EndFrame(), after RenderScene()
// returns, so the loading picture and its textures must outlive the frame that
// shows it. The loading frame only switches the scene; this releases the
// picture at the start of the next frame, before the world load blocks.
void ReleaseFinishedLoadingScene();

#endif // !defined(AFX_LOADINGSCENE_H__D5107C47_C7D8_49B8_8056_B21DDC7DACE0__INCLUDED_)
