//*****************************************************************************
// File: LoadingScene.cpp
//*****************************************************************************

#include "stdafx.h"

#include "LoadingScene.h"

#include <chrono>
#include <random>

#include "Core/Input/Input.h"
#include "Core/Utilities/Log/MuLogger.h"
#include "UI/Legacy/UIMng.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Textures/ZzzTexture.h"
#include "SceneCore.h"
#include "Engine/Object/ZzzInterface.h"
#include "SceneCommon.h"
#include "UI/NewUI/Dialogs/ReconnectDialog.h"


#ifdef _EDITOR
#include "Core/MuEditorCore.h"
#endif

namespace
{
// Data\Interface\eq_loading_<variant>_<height>_NN.OZJ, see CFullscreenBackdrop.
// One variant is picked at random per client session; a missing variant falls
// through to the next one, then to the single-picture eq_loading_<height>_NN.
constexpr const wchar_t* LOADING_BACKDROP_ART = L"eq_loading";
constexpr int LOADING_BACKDROP_VARIANTS = 3;
constexpr size_t VARIANT_NAME_LENGTH = 64;

// std::random_device may be deterministic on some toolchains, so the clock is
// mixed in: a fresh client process starts on a different picture either way.
int SessionVariantStart()
{
    static const int start = []
    {
        const auto ticks = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        std::seed_seq seed{std::random_device{}(), static_cast<unsigned>(ticks), static_cast<unsigned>(ticks >> 32)};
        std::mt19937 generator(seed);
        return static_cast<int>(generator() % LOADING_BACKDROP_VARIANTS);
    }();
    return start;
}

bool LoadSessionBackdrop(CFullscreenBackdrop& backdrop)
{
    for (int i = 0; i < LOADING_BACKDROP_VARIANTS; ++i)
    {
        const int variant = (SessionVariantStart() + i) % LOADING_BACKDROP_VARIANTS + 1;
        wchar_t name[VARIANT_NAME_LENGTH] = {};
        mu_swprintf_s(name, L"%ls_%d", LOADING_BACKDROP_ART, variant);
        if (backdrop.Load(name))
        {
            MU_LOG_INFO(mu::log::Get("scenes"), "Loading picture: variant {}", variant);
            return true;
        }
    }
    return backdrop.Load(LOADING_BACKDROP_ART);
}
} // namespace

CLoadingScene::CLoadingScene()
{
}

CLoadingScene::~CLoadingScene()
{
}

void CLoadingScene::Create()
{
    if (LoadSessionBackdrop(m_backdrop))
        return;

    CInput rInput = CInput::Instance();
    float fScaleX = (float)rInput.GetScreenWidth() / 800.0f;
    float fScaleY = (float)rInput.GetScreenHeight() / 600.0f;

    int anHeight[LDS_BACK_MAX] = { 512, 512, 88, 88 };
    for (int i = 0; i < LDS_BACK_MAX; ++i)
    {
        m_asprBack[i].Create(400, anHeight[i], BITMAP_TITLE + i, 0, NULL, 0, 0, false,
            SPR_SIZING_DATUMS_LT, fScaleX, fScaleY);
        m_asprBack[i].Show(true);
    }

    m_asprBack[1].SetPosition(400, 0, X);
    m_asprBack[2].SetPosition(0, 512, Y);
    m_asprBack[3].SetPosition(400, 512);
}

void CLoadingScene::Release()
{
    for (int i = 0; i < LDS_BACK_MAX; ++i)
        m_asprBack[i].Release();
    m_backdrop.Release();
}

void CLoadingScene::Render(float alpha)
{
    if (m_backdrop.IsLoaded())
    {
        m_backdrop.Render(alpha);
        return;
    }

    // The legacy LSBg sprites have no fade: they go at once.
    if (alpha < 1.0f)
        return;

    for (int i = 0; i < LDS_BACK_MAX; ++i)
    {
        m_asprBack[i].Render();
    }
}

// External variables
extern int LoadingWorld;
extern bool FogEnable;
extern EGameScene SceneFlag;

namespace
{
// After the first world frames the picture stays on top for a moment and then
// fades out: the first frames of a freshly loaded world can still be dark.
constexpr float WORLD_REVEAL_HOLD_MS = 400.0f;
constexpr float WORLD_REVEAL_FADE_MS = 300.0f;

bool s_worldDrawn = false;
bool s_revealDone = false;
std::chrono::steady_clock::time_point s_worldDrawnAt{};

// The picture belongs to the map entry until the world has been revealed.
bool IsLoadingPictureInUse()
{
    return SceneFlag == LOADING_SCENE || (SceneFlag == MAIN_SCENE && !s_revealDone);
}

void RenderLoadingPicture(CLoadingScene& scene)
{
    ::BeginOpengl();
    mu::GetRenderer().ClearScreen();
    ::BeginBitmap();
    scene.Render();
    ::EndBitmap();
    ::EndOpengl();
}
} // namespace

void LogEnterGameStep(const char* step)
{
    MU_LOG_INFO(mu::log::Get("scenes"), "Enter game: {}", step);
}

namespace
{
// Loads the old LSBg pictures and the HD backdrop once per map entry.
void CreateLoadingSceneOnce()
{
    if (InitLoading)
        return;

    LogEnterGameStep("loading scene create begin");
    CUIMng& rUIMng = CUIMng::Instance();
    LoadingWorld = 9999999;
    s_worldDrawn = false;
    s_revealDone = false;

    InitLoading = true;
    LoadBitmap(L"Interface\\LSBg01.JPG", BITMAP_TITLE, GL_LINEAR);
    LoadBitmap(L"Interface\\LSBg02.JPG", BITMAP_TITLE + 1, GL_LINEAR);
    LoadBitmap(L"Interface\\LSBg03.JPG", BITMAP_TITLE + 2, GL_LINEAR);
    LoadBitmap(L"Interface\\LSBg04.JPG", BITMAP_TITLE + 3, GL_LINEAR);

    ::StopMp3(MUSIC_LOGIN_THEME);
    LogEnterGameStep("loading scene music stopped");

    rUIMng.m_pLoadingScene = new CLoadingScene;
    rUIMng.m_pLoadingScene->Create();
    LogEnterGameStep("loading scene create end");
}
} // namespace

bool RenderStartingLoadingScene()
{
    if (SceneFlag != LOADING_SCENE)
        return false;

    CreateLoadingSceneOnce();
    CLoadingScene& scene = *CUIMng::Instance().m_pLoadingScene;
    RenderLoadingPicture(scene);
    // A frame that switches the scene came out black in the recordings, while
    // an explicitly presented one shows up at once: present it right here.
    if (mu::GetRenderer().IsFrameActive())
    {
        mu::GetRenderer().EndFrame();
        mu::GetRenderer().BeginFrame();
        RenderLoadingPicture(scene);
        LogEnterGameStep("picture presented in the selection frame");
    }
    return true;
}

void RenderLoadingSceneOverWorld(bool worldDrawn)
{
    CUIMng& rUIMng = CUIMng::Instance();
    if (rUIMng.m_pLoadingScene == nullptr || SceneFlag != MAIN_SCENE || s_revealDone)
        return;

    if (!worldDrawn)
    {
        s_worldDrawn = false;
        RenderLoadingPicture(*rUIMng.m_pLoadingScene);
        return;
    }

    const auto now = std::chrono::steady_clock::now();
    if (!s_worldDrawn)
    {
        s_worldDrawn = true;
        s_worldDrawnAt = now;
        LogEnterGameStep("first world frame drawn");
    }

    const float elapsedMs = std::chrono::duration<float, std::milli>(now - s_worldDrawnAt).count();
    const float alpha = 1.0f - std::max(0.0f, elapsedMs - WORLD_REVEAL_HOLD_MS) / WORLD_REVEAL_FADE_MS;
    if (alpha <= 0.0f)
    {
        s_revealDone = true;
        LogEnterGameStep("world revealed");
        return;
    }

    ::BeginBitmap();
    rUIMng.m_pLoadingScene->Render(alpha);
    ::EndBitmap();
}

void ReleaseFinishedLoadingScene()
{
    CUIMng& rUIMng = CUIMng::Instance();
    if (rUIMng.m_pLoadingScene == nullptr || IsLoadingPictureInUse())
        return;

    SAFE_DELETE(rUIMng.m_pLoadingScene);
    for (int i = 0; i < LDS_BACK_MAX; ++i)
        ::DeleteBitmap(BITMAP_TITLE + i);
    LogEnterGameStep("loading picture released");
}

void LoadingScene(HDC hDC)
{
    g_ConsoleDebug->Write(MCD_NORMAL, L"LoadingScene_Start");
    LogEnterGameStep("loading frame begin");

    CUIMng& rUIMng = CUIMng::Instance();
    CreateLoadingSceneOnce();

    FogEnable = false;
    RenderLoadingPicture(*rUIMng.m_pLoadingScene);
#ifdef _EDITOR
    // Always render ImGui (shows "Open Editor" button when closed, or full UI when open)
    g_MuEditorCore.Render();

    // Render game cursor on top of ImGui if not hovering UI
    extern bool g_bRenderGameCursor;
    if (g_bRenderGameCursor)
    {
        BeginBitmap();
        RenderCursor();
        EndBitmap();
    }
#endif
    UI::Reconnect::RenderDialog();

    // Present the picture now and draw it again into the reopened frame. The
    // next frames start the main scene and the world load, which block before
    // anything new is presented; with the picture queued twice it is on screen
    // for that whole wait, whatever the swapchain latency.
    if (mu::GetRenderer().IsFrameActive())
    {
        mu::GetRenderer().EndFrame();
        LogEnterGameStep("loading picture presented");
        mu::GetRenderer().BeginFrame();
        RenderLoadingPicture(*rUIMng.m_pLoadingScene);
    }

    // The picture stays loaded and keeps being drawn until the world is ready:
    // see RenderPendingLoadingScene() and ReleaseFinishedLoadingScene().
    SceneFlag = MAIN_SCENE;

    ::ClearInput();

    g_ConsoleDebug->Write(MCD_NORMAL, L"LoadingScene_End");
}
