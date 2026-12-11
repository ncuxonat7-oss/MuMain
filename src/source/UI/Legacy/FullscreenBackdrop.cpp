//*****************************************************************************
// File: FullscreenBackdrop.cpp
//*****************************************************************************

#include "stdafx.h"
#include "FullscreenBackdrop.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "Render/Sprites/GlobalBitmap.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Textures/ZzzTexture.h"

namespace
{
// Same 21:9 (7:3) picture in four sizes, smallest first. Each size is the native
// height of a common display, so the usual windows draw the art 1:1.
constexpr std::array<int, 4> SET_HEIGHTS = {720, 1080, 1440, 2160};
constexpr std::array<int, 4> SET_WIDTHS = {1680, 2520, 3360, 5040};
constexpr int SET_COUNT = static_cast<int>(SET_HEIGHTS.size());

// Largest texture CGlobalBitmap accepts (its MAX_WIDTH/MAX_HEIGHT).
constexpr int TILE_SIZE = 1024;
static_assert(BITMAP_BACKDROP_END - BITMAP_BACKDROP >= CFullscreenBackdrop::MAX_TILES,
              "Backdrop texture range too small");
static_assert(BITMAP_SERVER_BACKDROP_FX - BITMAP_SERVER_BACKDROP >= CFullscreenBackdrop::MAX_TILES,
              "Server backdrop texture range too small");
static_assert(BITMAP_SERVER_BACKDROP_END < BITMAP_INTERFACE_TEXTURE_END, "Interface texture range overflow");
constexpr size_t TILE_PATH_LENGTH = 128;
constexpr std::uint32_t OPAQUE_WHITE = 0xFFFFFFFF;

int TileCount(int extent)
{
    return (extent + TILE_SIZE - 1) / TILE_SIZE;
}

int TileExtent(int extent, int index)
{
    return std::min(TILE_SIZE, extent - index * TILE_SIZE);
}

float CoverScale(int artWidth, int artHeight)
{
    const float scaleX = static_cast<float>(WindowWidth) / static_cast<float>(artWidth);
    const float scaleY = static_cast<float>(WindowHeight) / static_cast<float>(artHeight);
    return std::max(scaleX, scaleY);
}

/**
 * @brief Set indices in load order: the smallest set that is never upscaled
 * first, then larger sets (downscaled), then smaller ones as a last resort.
 */
std::vector<int> SetPreference()
{
    int preferred = SET_COUNT - 1;
    for (int i = 0; i < SET_COUNT; ++i)
    {
        if (CoverScale(SET_WIDTHS[i], SET_HEIGHTS[i]) <= 1.0f)
        {
            preferred = i;
            break;
        }
    }

    std::vector<int> order;
    for (int i = preferred; i < SET_COUNT; ++i)
        order.push_back(i);
    for (int i = preferred - 1; i >= 0; --i)
        order.push_back(i);
    return order;
}
} // namespace

CFullscreenBackdrop::~CFullscreenBackdrop()
{
    Release();
}

bool CFullscreenBackdrop::Load(const wchar_t* artName)
{
    Release();

    for (const int setIndex : SetPreference())
    {
        const ArtSet set = {SET_WIDTHS[setIndex], SET_HEIGHTS[setIndex]};
        if (!LoadSet(artName, set))
            continue;

        LayoutSet(set);
        return true;
    }
    return false;
}

bool CFullscreenBackdrop::LoadSet(const wchar_t* artName, const ArtSet& set)
{
    const int tileCount = TileCount(set.width) * TileCount(set.height);
    if (tileCount > MAX_TILES)
        return false;

    for (int i = 0; i < tileCount; ++i)
    {
        wchar_t path[TILE_PATH_LENGTH] = {};
        mu_swprintf_s(path, L"Interface\\%ls_%d_%02d.jpg", artName, set.height, i + 1);
        if (!LoadBitmap(path, m_textureBase + i, GL_LINEAR, GL_CLAMP_TO_EDGE, false))
        {
            UnloadTiles(i);
            return false;
        }
    }
    m_tileCount = tileCount;
    return true;
}

void CFullscreenBackdrop::LayoutSet(const ArtSet& set)
{
    const float scale = CoverScale(set.width, set.height);
    // The art is centered, so the overflow is split evenly between both
    // edges (negative offsets crop the art). Screen y grows upwards.
    const float originX = (static_cast<float>(WindowWidth) - set.width * scale) / 2.0f;
    const float originTop =
        static_cast<float>(WindowHeight) - (static_cast<float>(WindowHeight) - set.height * scale) / 2.0f;

    m_screenRect = {std::round(originX), std::round(originTop), std::round(originX + set.width * scale),
                    std::round(originTop - set.height * scale)};

    const int columns = TileCount(set.width);
    for (int i = 0; i < m_tileCount; ++i)
    {
        const int column = i % columns;
        const int row = i / columns;
        const int artLeft = column * TILE_SIZE;
        const int artTop = row * TILE_SIZE;
        const int width = TileExtent(set.width, column);
        const int height = TileExtent(set.height, row);

        // Edges are rounded from art coordinates, so neighbouring tiles share
        // exactly the same pixel edge: no seams, no overlap.
        const float left = std::round(originX + artLeft * scale);
        const float right = std::round(originX + (artLeft + width) * scale);
        const float top = std::round(originTop - artTop * scale);
        const float bottom = std::round(originTop - (artTop + height) * scale);

        // Textures are padded to a power of two; only the art part is sampled.
        const BITMAP_t* texture = Bitmaps.FindTexture(m_textureBase + i);
        const float maxU = width / texture->Width;
        const float maxV = height / texture->Height;

        m_tiles[i] = {{
            {left, top, 0.0f, 0.0f, OPAQUE_WHITE},
            {left, bottom, 0.0f, maxV, OPAQUE_WHITE},
            {right, bottom, maxU, maxV, OPAQUE_WHITE},
            {right, top, maxU, 0.0f, OPAQUE_WHITE},
        }};
    }
}

void CFullscreenBackdrop::Render(float alpha)
{
    if (m_tileCount == 0 || alpha <= 0.0f)
        return;

    const bool blended = alpha < 1.0f;
    if (blended)
        EnableAlphaBlend3();
    if (!TextureEnable)
    {
        TextureEnable = true;
        mu::GetRenderer().SetTexture2D(true);
    }

    const auto alphaByte = static_cast<std::uint32_t>(std::lround(std::clamp(alpha, 0.0f, 1.0f) * 255.0f));
    const std::uint32_t color = (alphaByte << 24) | (OPAQUE_WHITE & 0x00FFFFFFu);
    for (int i = 0; i < m_tileCount; ++i)
    {
        const int texture = m_textureBase + i;
        BindTexture(texture);
        auto quad = m_tiles[i];
        for (auto& vertex : quad)
            vertex.color = color;
        mu::GetRenderer().RenderQuad2D(quad, static_cast<std::uint32_t>(texture));
    }

    if (blended)
        DisableAlphaBlend();
}

void CFullscreenBackdrop::Release()
{
    UnloadTiles(m_tileCount);
    m_tileCount = 0;
}

void CFullscreenBackdrop::UnloadTiles(int count)
{
    for (int i = 0; i < count; ++i)
    {
        DeleteBitmap(m_textureBase + i);
    }
}
