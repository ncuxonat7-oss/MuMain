//*****************************************************************************
// File: FullscreenBackdrop.h
//*****************************************************************************
#pragma once

#include <array>

#include "Core/Globals/_TextureIndex.h"
#include "Render/Renderer/MuRenderer.h"

/**
 * @brief Full-window background art (title and loading screens) that stays
 * sharp and undistorted in any window size.
 *
 * The art ships in several resolutions ("sets") of the same 21:9 picture. The
 * backdrop picks the smallest set that still covers the window without being
 * upscaled, then fills the window from the picture's center ("cover"): the
 * edges are cropped instead of the picture being stretched or letterboxed.
 * Keep important content inside the central 4:3 area of the art.
 *
 * A set is a grid of tiles because one texture is at most
 * 1024x1024 (CGlobalBitmap::MAX_WIDTH/MAX_HEIGHT). Files are row-major:
 * Data\Interface\<name>_<set height>_<01..NN>.OZJ
 *
 * Tiles are drawn as plain quads snapped to whole pixels with edge-to-edge
 * texture coordinates, so a set drawn at its native size maps 1:1 to screen
 * pixels (CSprite insets UVs by half a texel, which softens full-screen art).
 */
class CFullscreenBackdrop
{
public:
    /** @param textureBase first of MAX_TILES texture slots this backdrop owns. */
    explicit CFullscreenBackdrop(int textureBase = BITMAP_BACKDROP)
        : m_textureBase(textureBase)
    {
    }
    ~CFullscreenBackdrop();
    CFullscreenBackdrop(const CFullscreenBackdrop&) = delete;
    CFullscreenBackdrop& operator=(const CFullscreenBackdrop&) = delete;

    /**
     * @brief Loads the best set of @p artName for the current window.
     * @return false when no complete set exists; the caller keeps its legacy art.
     */
    bool Load(const wchar_t* artName);
    void Release();
    /** @brief Draws the art; below 1 @p alpha blends it over what is already drawn. */
    void Render(float alpha = 1.0f);
    bool IsLoaded() const
    {
        return m_tileCount > 0;
    }

    /** @brief Where the whole art lands on screen (may extend past the window edges). */
    struct ScreenRect
    {
        float left;
        float top;
        float right;
        float bottom;
    };
    ScreenRect GetScreenRect() const
    {
        return m_screenRect;
    }

    static constexpr int MAX_TILES = 15;

private:
    struct ArtSet
    {
        int width;
        int height;
    };

    bool LoadSet(const wchar_t* artName, const ArtSet& set);
    void LayoutSet(const ArtSet& set);
    void UnloadTiles(int count);

    static constexpr int QUAD_CORNERS = 4;
    using TileQuad = std::array<mu::Vertex2D, QUAD_CORNERS>;

    std::array<TileQuad, MAX_TILES> m_tiles{};
    int m_textureBase;
    int m_tileCount = 0;
    ScreenRect m_screenRect{};
};
