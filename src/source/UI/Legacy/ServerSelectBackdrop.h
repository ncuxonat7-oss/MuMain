//*****************************************************************************
// File: ServerSelectBackdrop.h
//*****************************************************************************
#pragma once

#include <array>
#include <chrono>

#include "UI/Legacy/FullscreenBackdrop.h"

/**
 * @brief 2D animated background of the server-select (login) screen.
 *
 * A still picture (CFullscreenBackdrop, art "eq_server") with light layers drawn
 * additively on top in the same screen rectangle:
 * - eq_server_glow.OZJ: grey mask of the turquoise details, breathes slowly;
 * - eq_server_sky_<1..N>.OZJ: grey masks of cloud areas, each lit from inside
 *   by short double flashes (lightning hidden in the clouds, no visible bolts).
 * A light layer is one 1024x512 texture stretched over the whole picture; a
 * missing layer is skipped. Without the picture the caller keeps the 3D scene.
 */
class CServerSelectBackdrop
{
public:
    CServerSelectBackdrop();

    bool Load();
    void Release();
    /** @brief Draws the picture and its lights; below 1 @p alpha fades all of it. */
    void Render(float alpha = 1.0f);
    bool IsLoaded() const
    {
        return m_picture.IsLoaded();
    }

    static constexpr int SKY_LAYERS = 3;

private:
    struct LightLayer
    {
        bool loaded = false;
    };

    void LoadLayer(int index, const wchar_t* fileName);
    void RenderLayer(int index, float intensity, float red, float green, float blue) const;
    float LoopTime() const;

    static constexpr int LAYER_COUNT = 1 + SKY_LAYERS;
    static constexpr int GLOW_LAYER = 0;

    CFullscreenBackdrop m_picture;
    std::array<LightLayer, LAYER_COUNT> m_layers{};
    std::chrono::steady_clock::time_point m_start{};
};
