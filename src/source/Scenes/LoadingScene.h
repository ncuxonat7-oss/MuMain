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
    void Render(float alpha = 1.0f);
};

// The loading frame only switches to the main scene; the picture outlives it.
// The main scene draws nothing until the server places the hero and the world
// is loaded, and the SDL GPU renderer presents a cleared frame when nothing is
// drawn, so the main scene keeps drawing the picture over that wait. The last
// presented picture also stays on screen while the world load blocks.

// Draws the loading picture already in the frame where the character was
// picked (the scene switches to loading mid-frame and would otherwise present
// an empty frame). Returns false outside the loading scene.
bool RenderStartingLoadingScene();

// Writes one INFO line of the map entry timeline ("Enter game: <step>").
void LogEnterGameStep(const char* step);

// Main scene, after RenderMainScene(): while the world is not drawn yet the
// picture fills the screen; once it is, the picture stays on top for a moment
// and fades out over the first world frames.
void RenderLoadingSceneOverWorld(bool worldDrawn);

// Releases the picture once the world is revealed (or the game left the main
// scene). Called at the start of a frame, after the frames that drew the
// picture were submitted.
void ReleaseFinishedLoadingScene();

#endif // !defined(AFX_LOADINGSCENE_H__D5107C47_C7D8_49B8_8056_B21DDC7DACE0__INCLUDED_)
