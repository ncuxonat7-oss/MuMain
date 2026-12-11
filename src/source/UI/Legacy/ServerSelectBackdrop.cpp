//*****************************************************************************
// File: ServerSelectBackdrop.cpp
//*****************************************************************************

#include "stdafx.h"
#include "ServerSelectBackdrop.h"

#include <algorithm>
#include <cmath>

#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Textures/ZzzTexture.h"

namespace
{
// Data\Interface\eq_server_<height>_NN.OZJ, see CFullscreenBackdrop.
constexpr const wchar_t* PICTURE_ART = L"eq_server";
constexpr const wchar_t* GLOW_LAYER_FILE = L"Interface\\eq_server_glow.jpg";
constexpr const wchar_t* SKY_LAYER_FORMAT = L"Interface\\eq_server_sky_%d.jpg";
constexpr size_t LAYER_PATH_LENGTH = 128;

// A light layer is a power-of-two texture (1024x512) of the whole 7:3 picture,
// stretched over it: a soft mask needs no exact aspect.

// One animation loop; every effect repeats a whole number of times per loop.
constexpr float LOOP_SECONDS = 10.0f;
constexpr float TAU = 6.2831853f;

// Turquoise breathing: two breaths per loop, never fully dark.
constexpr float GLOW_BREATHS_PER_LOOP = 2.0f;
constexpr float GLOW_MIN = 0.30f;
constexpr float GLOW_RANGE = 0.70f;
constexpr float TURQUOISE_R = 0.35f;
constexpr float TURQUOISE_G = 1.00f;
constexpr float TURQUOISE_B = 0.92f;

// Cold white of light inside the clouds.
constexpr float FLASH_R = 0.82f;
constexpr float FLASH_G = 0.90f;
constexpr float FLASH_B = 1.00f;

// Double flicker: a strike, a weaker echo, a short afterglow.
constexpr float FLASH_SECONDS = 0.6f;
constexpr float STRIKE_AT = 0.03f;
constexpr float STRIKE_WIDTH = 0.035f;
constexpr float ECHO_AT = 0.16f;
constexpr float ECHO_WIDTH = 0.05f;
constexpr float ECHO_LEVEL = 0.7f;
constexpr float AFTERGLOW_LEVEL = 0.25f;
constexpr float AFTERGLOW_DECAY = 0.25f;

struct Flash
{
    int skyLayer;    // 1-based eq_server_sky_<N>
    float loopShare; // when in the loop, 0..1
    float strength;
};

// Matches the preview Roma approved on 2026-12-11.
constexpr std::array<Flash, 5> FLASHES = {{
    {1, 0.12f, 0.75f},
    {1, 0.15f, 0.60f},
    {2, 0.47f, 1.00f},
    {2, 0.50f, 0.50f},
    {3, 0.81f, 0.90f},
}};

float Bell(float x, float center, float width)
{
    const float d = (x - center) / width;
    return std::exp(-d * d);
}

float FlashEnvelope(float secondsSince)
{
    if (secondsSince < 0.0f || secondsSince > FLASH_SECONDS)
        return 0.0f;
    const float strike = std::max(Bell(secondsSince, STRIKE_AT, STRIKE_WIDTH),
                                  ECHO_LEVEL * Bell(secondsSince, ECHO_AT, ECHO_WIDTH));
    return strike + AFTERGLOW_LEVEL * std::exp(-secondsSince / AFTERGLOW_DECAY);
}

std::uint8_t ToByte(float value)
{
    constexpr float BYTE_MAX = 255.0f;
    return static_cast<std::uint8_t>(std::clamp(value, 0.0f, 1.0f) * BYTE_MAX);
}
} // namespace

CServerSelectBackdrop::CServerSelectBackdrop()
    : m_picture(BITMAP_SERVER_BACKDROP)
{
}

bool CServerSelectBackdrop::Load()
{
    Release();
    if (!m_picture.Load(PICTURE_ART))
        return false;

    LoadLayer(GLOW_LAYER, GLOW_LAYER_FILE);
    for (int sky = 1; sky <= SKY_LAYERS; ++sky)
    {
        wchar_t path[LAYER_PATH_LENGTH] = {};
        mu_swprintf_s(path, SKY_LAYER_FORMAT, sky);
        LoadLayer(sky, path);
    }
    m_start = std::chrono::steady_clock::now();
    return true;
}

void CServerSelectBackdrop::LoadLayer(int index, const wchar_t* fileName)
{
    const int texture = BITMAP_SERVER_BACKDROP_FX + index;
    LightLayer& layer = m_layers[index];
    if (!LoadBitmap(fileName, texture, GL_LINEAR, GL_CLAMP_TO_EDGE, false))
        return;

    layer.loaded = true;
}

void CServerSelectBackdrop::Release()
{
    m_picture.Release();
    for (int i = 0; i < LAYER_COUNT; ++i)
    {
        if (m_layers[i].loaded)
            DeleteBitmap(BITMAP_SERVER_BACKDROP_FX + i);
        m_layers[i] = {};
    }
}

float CServerSelectBackdrop::LoopTime() const
{
    const std::chrono::duration<float> elapsed = std::chrono::steady_clock::now() - m_start;
    return std::fmod(elapsed.count(), LOOP_SECONDS);
}

void CServerSelectBackdrop::Render(float alpha)
{
    if (!IsLoaded() || alpha <= 0.0f)
        return;

    m_picture.Render(alpha);

    EnableAlphaBlend(); // additive: the layers only add light
    const float now = LoopTime();

    const float breath = 0.5f - 0.5f * std::cos(TAU * GLOW_BREATHS_PER_LOOP * now / LOOP_SECONDS);
    RenderLayer(GLOW_LAYER, alpha * (GLOW_MIN + GLOW_RANGE * breath), TURQUOISE_R, TURQUOISE_G, TURQUOISE_B);

    for (const Flash& flash : FLASHES)
    {
        // Seconds since this flash, wrapped so a flash near the loop end fades over the seam.
        const float since = std::fmod(now - flash.loopShare * LOOP_SECONDS + LOOP_SECONDS, LOOP_SECONDS);
        const float level = alpha * flash.strength * FlashEnvelope(since);
        if (level > 0.0f)
            RenderLayer(flash.skyLayer, level, FLASH_R, FLASH_G, FLASH_B);
    }
    DisableAlphaBlend();
}

void CServerSelectBackdrop::RenderLayer(int index, float intensity, float red, float green, float blue) const
{
    const LightLayer& layer = m_layers[index];
    if (!layer.loaded)
        return;

    const auto rect = m_picture.GetScreenRect();
    const std::uint32_t color =
        RGBA(ToByte(red * intensity), ToByte(green * intensity), ToByte(blue * intensity), ToByte(1.0f));
    const std::array<mu::Vertex2D, 4> quad = {{
        {rect.left, rect.top, 0.0f, 0.0f, color},
        {rect.left, rect.bottom, 0.0f, 1.0f, color},
        {rect.right, rect.bottom, 1.0f, 1.0f, color},
        {rect.right, rect.top, 1.0f, 0.0f, color},
    }};
    const int texture = BITMAP_SERVER_BACKDROP_FX + index;
    BindTexture(texture);
    mu::GetRenderer().RenderQuad2D(quad, static_cast<std::uint32_t>(texture));
}
