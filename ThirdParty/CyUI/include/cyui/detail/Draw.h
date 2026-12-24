#pragma once

#include <imgui.h>

// ImGui 1.92.8 swapped the thickness and flags of these calls and can leave the old order out
// (IMGUI_DISABLE_OBSOLETE_FUNCTIONS). CyUI supports both sides of that change.
namespace cyui::detail {

inline void strokeRect(ImDrawList* list, const ImVec2& min, const ImVec2& max, const ImU32 colour,
                       const float rounding, const float thickness)
{
#if IMGUI_VERSION_NUM >= 19280
    list->AddRect(min, max, colour, rounding, thickness);
#else
    list->AddRect(min, max, colour, rounding, 0, thickness);
#endif
}

inline void strokeLine(ImDrawList* list, const ImVec2* points, const int count, const ImU32 colour, const float thickness)
{
#if IMGUI_VERSION_NUM >= 19280
    list->AddPolyline(points, count, colour, thickness);
#else
    list->AddPolyline(points, count, colour, 0, thickness);
#endif
}

inline void strokePath(ImDrawList* list, const ImU32 colour, const float thickness)
{
    strokeLine(list, list->_Path.Data, list->_Path.Size, colour, thickness);
    list->PathClear();
}

} // namespace cyui::detail
