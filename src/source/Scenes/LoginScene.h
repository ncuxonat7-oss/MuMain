#pragma once

// LoginScene.h - Login scene management

#include "Core/Platform/WinCompat.h"
#include "Render/Textures/ZzzOpenglUtil.h"  // For vec3_t

// Login scene lifecycle
void CreateLogInScene();
void NewMoveLogInScene();
bool NewRenderLogInScene(HDC hDC);

// The character scene draws nothing until it has the account's characters;
// the server-select backdrop covers that wait instead of an empty frame.
void RenderServerBackdropWhileCharactersLoad();
// Releases the backdrop once the character scene can draw. Called at the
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
