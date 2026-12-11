#pragma once

// LoginScene.h - Login scene management

#include "Core/Platform/WinCompat.h"
#include "Render/Textures/ZzzOpenglUtil.h"  // For vec3_t

// Login scene lifecycle
void CreateLogInScene();
void NewMoveLogInScene();
bool NewRenderLogInScene(HDC hDC);

// The character scene draws nothing until it has the account's characters,
// then loads its world synchronously. The server-select backdrop covers that:
// it fills the screen while the scene cannot draw, is presented right before
// the scene load, then stays on top of the first scene frames and fades out.
void RenderServerBackdropOverCharacterScene(bool sceneDrawn);
void PresentServerBackdropBeforeCharacterLoad();
// Releases the backdrop once the character scene is revealed. Called at the
// start of a frame, after the frames that drew the backdrop were submitted.
void ReleaseServerBackdropAfterLogin();

// Camera animation
void MoveCamera();
void MoveCharacterCamera(vec3_t Origin, vec3_t Position, vec3_t Angle);

// Character deletion
void DeleteCharacter();

// LoginScene camera accessors (for external use)
int GetLoginCameraCount();
int GetLoginCameraWalkCut();

// State variables (extern - defined in ZzzScene.cpp)
extern int DeleteGuildIndex;
