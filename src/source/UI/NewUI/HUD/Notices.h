#pragma once

#include "UI/Chat/NoticeCategory.h"

// On-screen notice banner: the scrolling system messages drawn over the HUD
// (events, server announcements, etc.). Extracted from ZzzInterface.cpp.
namespace UI::Notices
{
    // Push a notice line. Long text is split across two lines automatically.
    // A category with its own colour replaces the blinking golden style.
    void Create(const wchar_t* text, int color, UI::Chat::NoticeCategory category = UI::Chat::NoticeCategory::None);

    // Drop all current notices.
    void Clear();

    // Per-frame timing: expires the oldest notice over time.
    void Move();

    // Draw the active notices.
    void Render();
}
