#include "menu.h"
#include "skinchanger/skinchanger_menu.h"
#include "themes/editor.h"
#include "settings/settings.h"
#include "../features/model_preview/model_preview.h"
#include "../features/movement/bhop.h"
#include "../features/online/online.h"
#include "localization.h"
#include "..//config//config.h" // NOTE: проверьте путь — возможно, должно быть "../config/config.h"

#include <cmath>
#include <algorithm>

void RenderKnivesTab();
void RenderWeaponsTab();
void RenderGlovesTab();
void RenderAgentsTab();
void RenderMusicTab();
void RenderBhopTab();
void RenderConfigTab();

static std::string g_usernameOverride;

// ===== Тема меню =====
enum class MenuTheme { Dark, Light };
static MenuTheme g_menuTheme = MenuTheme::Dark;
static bool g_themeDirty = false;

// Размер/позиция окна
static bool g_menuMaximized = false;
static bool g_forceResize = false;

// ===== Палитра (зависит от темы) =====
static ImU32 g_colPillBg;
static ImU32 g_colPillBorder;
static ImU32 g_colPillHover;
static ImU32 g_colPillHoverBorder;
static ImU32 g_colPillIdle;
static ImU32 g_colAccentFill;
static ImU32 g_colAccentBorder;
static ImU32 g_colAccentHighlight;
static ImU32 g_colTabText;
static ImU32 g_colTabTextSelected;

static constexpr float PI_F = 3.14159265358979323846f;

namespace
{
    // PURPLE accent (было 255, 130, 165 / 255, 150, 185)
    constexpr ImU32 APPLE_ACCENT = IM_COL32(147, 86, 218, 255);
    constexpr ImU32 APPLE_ACCENT_HOVER = IM_COL32(180, 120, 255, 255);
}

static void ApplyAppleStyle()
{
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 18.0f;
    style.ChildRounding = 14.0f;
    style.FrameRounding = 10.0f;
    style.GrabRounding = 10.0f;
    style.TabRounding = 10.0f;
    style.ScrollbarRounding = 10.0f;
    style.PopupRounding = 14.0f;

    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;

    style.WindowPadding = ImVec2(16.0f, 16.0f);
    style.FramePadding = ImVec2(12.0f, 7.0f);
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.ItemInnerSpacing = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize = 8.0f;

    ImVec4* c = style.Colors;

    if (g_menuTheme == MenuTheme::Light)
    {
        // ===== Светлая macOS-тема (полупрозрачное стекло, не слепит) =====
        c[ImGuiCol_WindowBg] = ImVec4(0.93f, 0.94f, 0.96f, 0.56f);
        c[ImGuiCol_ChildBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.22f);
        c[ImGuiCol_PopupBg] = ImVec4(0.94f, 0.95f, 0.97f, 0.84f);
        c[ImGuiCol_Border] = ImVec4(0.00f, 0.00f, 0.00f, 0.12f);
        c[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        c[ImGuiCol_Text] = ImVec4(0.08f, 0.08f, 0.11f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.36f, 0.36f, 0.42f, 1.00f);

        c[ImGuiCol_FrameBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.06f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.00f, 0.00f, 0.00f, 0.10f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.20f);

        c[ImGuiCol_TitleBg] = ImVec4(0.93f, 0.94f, 0.96f, 0.56f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.93f, 0.94f, 0.96f, 0.56f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.93f, 0.94f, 0.96f, 0.56f);

        c[ImGuiCol_MenuBarBg] = ImVec4(0.90f, 0.91f, 0.94f, 0.58f);

        c[ImGuiCol_ScrollbarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(0.00f, 0.00f, 0.00f, 0.18f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.00f, 0.00f, 0.00f, 0.30f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);

        c[ImGuiCol_CheckMark] = ImVec4(0.58f, 0.34f, 0.85f, 0.95f);
        c[ImGuiCol_SliderGrab] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);
        c[ImGuiCol_SliderGrabActive] = ImVec4(0.50f, 0.28f, 0.78f, 0.95f);

        c[ImGuiCol_Button] = ImVec4(0.00f, 0.00f, 0.00f, 0.05f);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.00f, 0.00f, 0.00f, 0.10f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.34f);

        c[ImGuiCol_Header] = ImVec4(0.58f, 0.34f, 0.85f, 0.18f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.26f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.34f);

        c[ImGuiCol_Separator] = ImVec4(0.00f, 0.00f, 0.00f, 0.10f);
        c[ImGuiCol_SeparatorHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.45f);
        c[ImGuiCol_SeparatorActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.70f);

        c[ImGuiCol_ResizeGrip] = ImVec4(0.00f, 0.00f, 0.00f, 0.08f);
        c[ImGuiCol_ResizeGripHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.40f);
        c[ImGuiCol_ResizeGripActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.65f);

        c[ImGuiCol_Tab] = ImVec4(0.00f, 0.00f, 0.00f, 0.04f);
        c[ImGuiCol_TabHovered] = ImVec4(0.00f, 0.00f, 0.00f, 0.10f);
        c[ImGuiCol_TabActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.34f);
        c[ImGuiCol_TabUnfocused] = ImVec4(0.00f, 0.00f, 0.00f, 0.04f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.24f);

        c[ImGuiCol_PlotLines] = ImVec4(0.25f, 0.25f, 0.30f, 1.00f);
        c[ImGuiCol_PlotLinesHovered] = ImVec4(0.58f, 0.34f, 0.85f, 1.00f);
        c[ImGuiCol_PlotHistogram] = ImVec4(0.58f, 0.34f, 0.85f, 0.70f);
        c[ImGuiCol_PlotHistogramHovered] = ImVec4(0.58f, 0.34f, 0.85f, 1.00f);

        c[ImGuiCol_TableHeaderBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.06f);
        c[ImGuiCol_TableBorderStrong] = ImVec4(0.00f, 0.00f, 0.00f, 0.12f);
        c[ImGuiCol_TableBorderLight] = ImVec4(0.00f, 0.00f, 0.00f, 0.06f);
        c[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_TableRowBgAlt] = ImVec4(0.00f, 0.00f, 0.00f, 0.03f);

        c[ImGuiCol_TextSelectedBg] = ImVec4(0.58f, 0.34f, 0.85f, 0.30f);
        c[ImGuiCol_DragDropTarget] = ImVec4(0.58f, 0.34f, 0.85f, 0.85f);
        c[ImGuiCol_NavHighlight] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);
        c[ImGuiCol_NavWindowingHighlight] = ImVec4(0.00f, 0.00f, 0.00f, 0.70f);
        c[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);

        g_colPillBg = IM_COL32(0, 0, 0, 14);
        g_colPillBorder = IM_COL32(0, 0, 0, 24);
        g_colPillHover = IM_COL32(0, 0, 0, 22);
        g_colPillHoverBorder = IM_COL32(0, 0, 0, 38);
        g_colPillIdle = IM_COL32(0, 0, 0, 6);
        // PURPLE (было 238, 88, 136 / 205, 60, 104)
        g_colAccentFill = IM_COL32(147, 86, 218, 235);
        g_colAccentBorder = IM_COL32(115, 65, 185, 170);
        g_colAccentHighlight = IM_COL32(255, 255, 255, 70);
        g_colTabText = IM_COL32(55, 55, 65, 235);
        g_colTabTextSelected = IM_COL32(255, 255, 255, 255);
    }
    else
    {
        // ===== Тёмная тема =====
        c[ImGuiCol_WindowBg] = ImVec4(0.07f, 0.07f, 0.085f, 0.90f);
        c[ImGuiCol_ChildBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.035f);
        c[ImGuiCol_PopupBg] = ImVec4(0.11f, 0.11f, 0.135f, 0.96f);
        c[ImGuiCol_Border] = ImVec4(1.00f, 1.00f, 1.00f, 0.09f);
        c[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        c[ImGuiCol_Text] = ImVec4(0.95f, 0.95f, 0.97f, 1.00f);
        c[ImGuiCol_TextDisabled] = ImVec4(0.58f, 0.58f, 0.64f, 1.00f);

        c[ImGuiCol_FrameBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
        c[ImGuiCol_FrameBgActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.20f);

        c[ImGuiCol_TitleBg] = ImVec4(0.07f, 0.07f, 0.085f, 0.90f);
        c[ImGuiCol_TitleBgActive] = ImVec4(0.07f, 0.07f, 0.085f, 0.90f);
        c[ImGuiCol_TitleBgCollapsed] = ImVec4(0.07f, 0.07f, 0.085f, 0.90f);

        c[ImGuiCol_MenuBarBg] = ImVec4(0.09f, 0.09f, 0.11f, 0.92f);

        c[ImGuiCol_ScrollbarBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_ScrollbarGrab] = ImVec4(1.00f, 1.00f, 1.00f, 0.20f);
        c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.32f);
        c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);

        c[ImGuiCol_CheckMark] = ImVec4(0.58f, 0.34f, 0.85f, 0.95f);
        c[ImGuiCol_SliderGrab] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);
        c[ImGuiCol_SliderGrabActive] = ImVec4(0.64f, 0.40f, 0.92f, 0.95f);

        c[ImGuiCol_Button] = ImVec4(1.00f, 1.00f, 1.00f, 0.07f);
        c[ImGuiCol_ButtonHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.13f);
        c[ImGuiCol_ButtonActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.34f);

        c[ImGuiCol_Header] = ImVec4(0.58f, 0.34f, 0.85f, 0.18f);
        c[ImGuiCol_HeaderHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.26f);
        c[ImGuiCol_HeaderActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.32f);

        c[ImGuiCol_Separator] = ImVec4(1.00f, 1.00f, 1.00f, 0.09f);
        c[ImGuiCol_SeparatorHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.45f);
        c[ImGuiCol_SeparatorActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.70f);

        c[ImGuiCol_ResizeGrip] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
        c[ImGuiCol_ResizeGripHovered] = ImVec4(0.58f, 0.34f, 0.85f, 0.40f);
        c[ImGuiCol_ResizeGripActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.65f);

        c[ImGuiCol_Tab] = ImVec4(1.00f, 1.00f, 1.00f, 0.04f);
        c[ImGuiCol_TabHovered] = ImVec4(1.00f, 1.00f, 1.00f, 0.10f);
        c[ImGuiCol_TabActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.34f);
        c[ImGuiCol_TabUnfocused] = ImVec4(1.00f, 1.00f, 1.00f, 0.04f);
        c[ImGuiCol_TabUnfocusedActive] = ImVec4(0.58f, 0.34f, 0.85f, 0.24f);

        c[ImGuiCol_PlotLines] = ImVec4(0.80f, 0.80f, 0.85f, 1.00f);
        c[ImGuiCol_PlotLinesHovered] = ImVec4(0.58f, 0.34f, 0.85f, 1.00f);
        c[ImGuiCol_PlotHistogram] = ImVec4(0.58f, 0.34f, 0.85f, 0.70f);
        c[ImGuiCol_PlotHistogramHovered] = ImVec4(0.58f, 0.34f, 0.85f, 1.00f);

        c[ImGuiCol_TableHeaderBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        c[ImGuiCol_TableBorderStrong] = ImVec4(1.00f, 1.00f, 1.00f, 0.12f);
        c[ImGuiCol_TableBorderLight] = ImVec4(1.00f, 1.00f, 1.00f, 0.06f);
        c[ImGuiCol_TableRowBg] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
        c[ImGuiCol_TableRowBgAlt] = ImVec4(1.00f, 1.00f, 1.00f, 0.02f);

        c[ImGuiCol_TextSelectedBg] = ImVec4(0.58f, 0.34f, 0.85f, 0.30f);
        c[ImGuiCol_DragDropTarget] = ImVec4(0.58f, 0.34f, 0.85f, 0.85f);
        c[ImGuiCol_NavHighlight] = ImVec4(0.58f, 0.34f, 0.85f, 0.75f);
        c[ImGuiCol_NavWindowingHighlight] = ImVec4(1.00f, 1.00f, 1.00f, 0.70f);
        c[ImGuiCol_NavWindowingDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.20f);
        c[ImGuiCol_ModalWindowDimBg] = ImVec4(0.80f, 0.80f, 0.80f, 0.35f);

        g_colPillBg = IM_COL32(255, 255, 255, 12);
        g_colPillBorder = IM_COL32(255, 255, 255, 26);
        g_colPillHover = IM_COL32(255, 255, 255, 28);
        g_colPillHoverBorder = IM_COL32(255, 255, 255, 35);
        g_colPillIdle = IM_COL32(255, 255, 255, 6);
        // PURPLE (было 255, 130, 165 / 255, 175, 205)
        g_colAccentFill = IM_COL32(147, 86, 218, 118);
        g_colAccentBorder = IM_COL32(200, 160, 255, 145);
        g_colAccentHighlight = IM_COL32(255, 255, 255, 20);
        g_colTabText = IM_COL32(232, 232, 238, 220);
        g_colTabTextSelected = IM_COL32(255, 255, 255, 255);
    }
}

static void ApplyAppleStyleAndScale()
{
    ApplyAppleStyle();
    ImGui::GetStyle().ScaleAllSizes(g_UiScale);
}

// Отрисовка флага в заголовке
static void DrawFlagVisual(ImDrawList* draw, const ImVec2& min, const ImVec2& max, Language lang, bool hovered)
{
    const bool light = (g_menuTheme == MenuTheme::Light);
    const ImU32 baseFill = light ? IM_COL32(0, 0, 0, 10) : IM_COL32(255, 255, 255, 12);
    const ImU32 hoverFill = light ? IM_COL32(0, 0, 0, 22) : IM_COL32(255, 255, 255, 34);
    const ImU32 baseBorder = light ? IM_COL32(0, 0, 0, 32) : IM_COL32(255, 255, 255, 26);
    const ImU32 hoverBorder = light ? IM_COL32(0, 0, 0, 55) : IM_COL32(255, 255, 255, 70);
    const ImU32 innerBorder = light ? IM_COL32(0, 0, 0, 65) : IM_COL32(255, 255, 255, 55);

    draw->AddRectFilled(min, max, hovered ? hoverFill : baseFill, UiScale(8.0f));
    draw->AddRect(min, max, hovered ? hoverBorder : baseBorder, UiScale(8.0f));

    const float inset = UiScale(5.0f);
    const ImVec2 fMin(min.x + inset, min.y + inset);
    const ImVec2 fMax(max.x - inset, max.y - inset);
    const float w = fMax.x - fMin.x;
    const float h = fMax.y - fMin.y;

    draw->PushClipRect(fMin, fMax, true);

    if (lang == Language::RU)
    {
        const float h3 = h / 3.0f;
        draw->AddRectFilled(fMin, ImVec2(fMax.x, fMin.y + h3), IM_COL32(255, 255, 255, 255));
        draw->AddRectFilled(ImVec2(fMin.x, fMin.y + h3), ImVec2(fMax.x, fMin.y + h3 * 2.0f), IM_COL32(0, 57, 166, 255));
        draw->AddRectFilled(ImVec2(fMin.x, fMin.y + h3 * 2.0f), fMax, IM_COL32(213, 43, 30, 255));
    }
    else
    {
        draw->AddRectFilled(fMin, fMax, IM_COL32(1, 33, 105, 255));
        draw->AddLine(fMin, fMax, IM_COL32(255, 255, 255, 255), UiScale(3.0f));
        draw->AddLine(ImVec2(fMax.x, fMin.y), ImVec2(fMin.x, fMax.y), IM_COL32(255, 255, 255, 255), UiScale(3.0f));
        draw->AddLine(fMin, fMax, IM_COL32(200, 16, 46, 255), UiScale(1.0f));
        draw->AddLine(ImVec2(fMax.x, fMin.y), ImVec2(fMin.x, fMax.y), IM_COL32(200, 16, 46, 255), UiScale(1.0f));
        draw->AddLine(ImVec2(fMin.x + w * 0.5f, fMin.y), ImVec2(fMin.x + w * 0.5f, fMax.y), IM_COL32(255, 255, 255, 255), UiScale(5.0f));
        draw->AddLine(ImVec2(fMin.x, fMin.y + h * 0.5f), ImVec2(fMax.x, fMin.y + h * 0.5f), IM_COL32(255, 255, 255, 255), UiScale(5.0f));
        draw->AddLine(ImVec2(fMin.x + w * 0.5f, fMin.y), ImVec2(fMin.x + w * 0.5f, fMax.y), IM_COL32(200, 16, 46, 255), UiScale(3.0f));
        draw->AddLine(ImVec2(fMin.x, fMin.y + h * 0.5f), ImVec2(fMax.x, fMin.y + h * 0.5f), IM_COL32(200, 16, 46, 255), UiScale(3.0f));
    }

    draw->PopClipRect();
    draw->AddRect(fMin, fMax, innerBorder, UiScale(4.0f));
}

// Отрисовка кнопки переключения темы рядом с флагом (солнце / чёткий полумесяц)
static void DrawThemeToggleVisual(ImDrawList* draw, const ImVec2& min, const ImVec2& max, bool hovered)
{
    const bool light = (g_menuTheme == MenuTheme::Light);

    const ImU32 baseFill = light ? IM_COL32(0, 0, 0, 10) : IM_COL32(255, 255, 255, 12);
    const ImU32 hoverFill = light ? IM_COL32(0, 0, 0, 22) : IM_COL32(255, 255, 255, 34);
    const ImU32 baseBorder = light ? IM_COL32(0, 0, 0, 32) : IM_COL32(255, 255, 255, 26);
    const ImU32 hoverBorder = light ? IM_COL32(0, 0, 0, 55) : IM_COL32(255, 255, 255, 70);

    draw->AddRectFilled(min, max, hovered ? hoverFill : baseFill, UiScale(8.0f));
    draw->AddRect(min, max, hovered ? hoverBorder : baseBorder, UiScale(8.0f));

    const ImVec2 center((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f);
    const ImU32 iconCol = light ? IM_COL32(35, 35, 45, 240) : IM_COL32(240, 240, 246, 235);

    if (!light)
    {
        // Иконка солнца (в тёмной теме — переключение на светлую)
        const float coreR = UiScale(3.6f);
        draw->AddCircleFilled(center, coreR, iconCol, 20);

        const float rayIn = UiScale(5.4f);
        const float rayOut = UiScale(7.8f);
        const float thick = UiScale(1.6f);
        for (int i = 0; i < 8; ++i)
        {
            const float a = i * (PI_F * 2.0f / 8.0f);
            const ImVec2 p1(center.x + std::cos(a) * rayIn, center.y + std::sin(a) * rayIn);
            const ImVec2 p2(center.x + std::cos(a) * rayOut, center.y + std::sin(a) * rayOut);
            draw->AddLine(p1, p2, iconCol, thick);
        }
    }
    else
    {
        // Чёткий геометрический полумесяц (в светлой теме — переключение на тёмную)
        const float R1 = UiScale(6.8f);
        const float R2 = UiScale(5.9f);
        const ImVec2 c1(center.x + UiScale(0.4f), center.y);
        const ImVec2 c2(center.x + UiScale(2.8f), center.y - UiScale(0.6f));

        const float dx = c2.x - c1.x;
        const float dy = c2.y - c1.y;
        const float d = std::sqrt(dx * dx + dy * dy);

        if (d > std::fabs(R1 - R2) && d < R1 + R2)
        {
            const float a = (R1 * R1 - R2 * R2 + d * d) / (2.0f * d);
            const float baseAng = std::atan2(dy, dx);
            const float angOffset = std::acos(std::clamp(a / R1, -1.0f, 1.0f));

            const float c1_a1 = baseAng + angOffset;
            float c1_a2 = baseAng - angOffset;
            while (c1_a2 < c1_a1) c1_a2 += PI_F * 2.0f;

            const ImVec2 p1(c1.x + R1 * std::cos(c1_a1), c1.y + R1 * std::sin(c1_a1));
            const ImVec2 p2(c1.x + R1 * std::cos(c1_a2), c1.y + R1 * std::sin(c1_a2));

            float c2_a1 = std::atan2(p1.y - c2.y, p1.x - c2.x);
            float c2_a2 = std::atan2(p2.y - c2.y, p2.x - c2.x);
            while (c2_a2 < c2_a1) c2_a2 += PI_F * 2.0f;

            constexpr int segments = 18;
            ImVec2 prevOut, prevIn;
            for (int i = 0; i <= segments; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(segments);
                const float ao = c1_a1 + t * (c1_a2 - c1_a1);
                const float ai = c2_a1 + t * (c2_a2 - c2_a1);

                const ImVec2 pOut(c1.x + R1 * std::cos(ao), c1.y + R1 * std::sin(ao));
                const ImVec2 pIn(c2.x + R2 * std::cos(ai), c2.y + R2 * std::sin(ai));

                if (i > 0)
                    draw->AddQuadFilled(prevOut, pOut, pIn, prevIn, iconCol);

                prevOut = pOut;
                prevIn = pIn;
            }
        }
    }
}

static bool PillTab(const char* label, bool selected, const ImVec2& size)
{
    ImGui::PushID(label);
    const bool pressed = ImGui::InvisibleButton("##pill", size);
    const bool hovered = ImGui::IsItemHovered();

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    const float rounding = size.y * 0.5f;

    if (selected)
    {
        draw->AddRectFilled(min, max, g_colAccentFill, rounding);
        draw->AddRectFilled(
            ImVec2(min.x + UiScale(2.0f), min.y + UiScale(1.0f)),
            ImVec2(max.x - UiScale(2.0f), min.y + size.y * 0.42f),
            g_colAccentHighlight, rounding);
        draw->AddRect(min, max, g_colAccentBorder, rounding, 0, 1.0f);
    }
    else if (hovered)
    {
        draw->AddRectFilled(min, max, g_colPillHover, rounding);
        draw->AddRect(min, max, g_colPillHoverBorder, rounding, 0, 1.0f);
    }
    else
    {
        draw->AddRectFilled(min, max, g_colPillIdle, rounding);
    }

    const ImVec2 textSize = ImGui::CalcTextSize(label);
    const ImVec2 textPos(
        min.x + (size.x - textSize.x) * 0.5f,
        min.y + (size.y - textSize.y) * 0.5f);

    const ImU32 textCol = selected ? g_colTabTextSelected : g_colTabText;

    draw->AddText(textPos, textCol, label);

    ImGui::PopID();
    return pressed;
}

static void RenderSpeedHud()
{
    const float speed = Bhop::currentSpeed.load(std::memory_order_relaxed);
    const int jumps = Bhop::jumpCount.load(std::memory_order_relaxed);

    char text[96]{};
    snprintf(text, sizeof(text), Tr("СКОРОСТЬ %.1f u/s | ПРЫЖКИ %d", "SPEED %.1f u/s | JUMPS %d"), speed, jumps);

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 workPos = viewport->WorkPos;
    const ImVec2 workSize = viewport->WorkSize;

    ImDrawList* draw = ImGui::GetForegroundDrawList();
    ImFont* font = ImGui::GetFont();

    const float fontSize = std::max(11.0f, UiScale(14.0f));
    const ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text);

    const float padX = UiScale(9.0f);
    const float padY = UiScale(5.0f);
    const float boxW = textSize.x + padX * 2.0f;
    const float boxH = textSize.y + padY * 2.0f;
    const float margin = UiScale(12.0f);

    const ImVec2 min(workPos.x + workSize.x - boxW - margin, workPos.y + margin);
    const ImVec2 max(min.x + boxW, min.y + boxH);

    draw->AddRectFilled(min, max, IM_COL32(18, 18, 24, 210), UiScale(8.0f));
    // PURPLE border (было 255, 130, 165, 170)
    draw->AddRect(min, max, IM_COL32(147, 86, 218, 170), UiScale(8.0f), 0, 1.2f);
    draw->AddRectFilled(ImVec2(min.x, min.y + UiScale(4.0f)), ImVec2(min.x + UiScale(2.5f), max.y - UiScale(4.0f)), APPLE_ACCENT, UiScale(1.5f));

    const ImVec2 textPos(min.x + padX, min.y + padY);
    draw->AddText(font, fontSize, textPos, IM_COL32(255, 255, 255, 255), text);
}

Menu::Menu()
    : showMenu(false)
    , activeTab(TAB_KNIVES)
    , gameWindow(nullptr)
    , centerCursorPending(false)
{
}

void Menu::SetUsername(const std::string& name) {
    g_usernameOverride = name;
}

std::string Menu::GetDisplayUsername() const {
    if (!g_usernameOverride.empty())
        return g_usernameOverride;

    wchar_t wbuf[256]{};
    DWORD len = 256;
    if (GetUserNameW(wbuf, &len) && len > 1) {
        int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, nullptr, 0, nullptr, nullptr);
        if (sizeNeeded > 1) {
            std::string utf8(static_cast<size_t>(sizeNeeded - 1), '\0');
            WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, utf8.data(), sizeNeeded, nullptr, nullptr);
            return utf8;
        }
    }

    return "User";
}

void Menu::toggleMenu() {
    showMenu = !showMenu;
    if (showMenu) {
        centerCursorPending = true;
    }
    else {
        ModelPreview::Close();
    }
}

void Menu::init(HWND& window, ID3D11Device* pDevice, ID3D11DeviceContext* pContext, ID3D11RenderTargetView*) {
    gameWindow = window;

    RECT rc{};
    if (GetClientRect(window, &rc))
    {
        const float w = static_cast<float>(rc.right - rc.left);
        const float h = static_cast<float>(rc.bottom - rc.top);
        if (w > 0.0f && h > 0.0f)
        {
            const float scaleW = w / 1920.0f;
            const float scaleH = h / 1080.0f;
            g_UiScale = std::clamp(std::min(scaleW, scaleH), 0.62f, 1.65f);
        }
    }

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags = ImGuiConfigFlags_NoMouseCursorChange;
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(pDevice, pContext);

    LoadFonts(true, UiScale(26.0f), UiScale(26.0f), UiScale(18.0f), UiScale(18.0f));

    ThemePreset darkPink = MakeDarkPinkPreset();
    darkPink.ApplyToImGui();

    ApplyAppleStyleAndScale();
}

void Menu::shutdown() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    gameWindow = nullptr;
    showMenu = false;
}

void Menu::CenterCursor() {
    if (!gameWindow) return;
    RECT clientRect{};
    if (!GetClientRect(gameWindow, &clientRect)) return;
    POINT center{ (clientRect.right - clientRect.left) / 2, (clientRect.bottom - clientRect.top) / 2 };
    if (!ClientToScreen(gameWindow, &center)) return;
    SetCursorPos(center.x, center.y);
}

void Menu::render() {
    const ImVec2 curDisplay = ImGui::GetIO().DisplaySize;
    static ImVec2 s_prevDisplay(0.0f, 0.0f);
    static bool s_pendingRecenter = false;

    if (s_prevDisplay.x > 0.0f && s_prevDisplay.y > 0.0f &&
        (std::fabs(s_prevDisplay.x - curDisplay.x) > 1.0f || std::fabs(s_prevDisplay.y - curDisplay.y) > 1.0f))
    {
        s_pendingRecenter = true;
    }
    s_prevDisplay = curDisplay;

    if (g_themeDirty) {
        ApplyAppleStyleAndScale();
        g_themeDirty = false;
    }

    if (!showMenu) {
        if (Bhop::showSpeedHud.load(std::memory_order_relaxed)) {
            RenderSpeedHud();
        }
        return;
    }

    const ImGuiViewport* vp = ImGui::GetMainViewport();

    float menuW, menuH;
    if (g_menuMaximized) {
        menuW = std::min(UiScale(1400.0f), vp->WorkSize.x * 0.94f);
        menuH = std::min(UiScale(860.0f), vp->WorkSize.y * 0.92f);
    }
    else {
        menuW = std::min(UiScale(900.0f), vp->WorkSize.x * 0.94f);
        menuH = std::min(UiScale(520.0f), vp->WorkSize.y * 0.90f);
    }

    const ImVec2 centerPos(
        vp->WorkPos.x + (vp->WorkSize.x - menuW) * 0.5f,
        vp->WorkPos.y + (vp->WorkSize.y - menuH) * 0.5f);

    const ImVec2 kMin(
        std::min(UiScale(760.0f), menuW),
        std::min(UiScale(460.0f), menuH));

    ImGui::SetNextWindowSizeConstraints(kMin, ImVec2(vp->WorkSize.x, vp->WorkSize.y));

    if (s_pendingRecenter || centerCursorPending || g_forceResize) {
        ImGui::SetNextWindowPos(centerPos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_Always);
        s_pendingRecenter = false;
        g_forceResize = false;
    }
    else {
        ImGui::SetNextWindowPos(centerPos, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(menuW, menuH), ImGuiCond_FirstUseEver);
    }

    const ImVec4 titleBg = (g_menuTheme == MenuTheme::Light)
        ? ImVec4(0.93f, 0.94f, 0.96f, 0.56f)
        : ImVec4(0.07f, 0.07f, 0.085f, 0.90f);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowTitleAlign, ImVec2(0.5f, 0.5f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, titleBg);
    ImGui::Begin("ACORD CHANGER", &showMenu, ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar();

    if (centerCursorPending) {
        CenterCursor();
        centerCursorPending = false;
    }

    const ImVec2 windowPos = ImGui::GetWindowPos();
    const ImVec2 windowSize = ImGui::GetWindowSize();
    const float titleBarHeight = ImGui::GetFrameHeight();
    const float closeButtonWidth = titleBarHeight;

    ImDrawList* fgDraw = ImGui::GetForegroundDrawList();
    const ImVec2 mouse = ImGui::GetIO().MousePos;

    // Флаг слева в заголовке
    const ImVec2 flagPos(
        windowPos.x + UiScale(10.0f),
        windowPos.y + (titleBarHeight - UiScale(26.0f)) * 0.5f);
    const ImVec2 flagSize(UiScale(40.0f), UiScale(26.0f));
    const ImVec2 flagMax(flagPos.x + flagSize.x, flagPos.y + flagSize.y);

    const bool flagHovered = mouse.x >= flagPos.x && mouse.x <= flagMax.x &&
        mouse.y >= flagPos.y && mouse.y <= flagMax.y;

    DrawFlagVisual(fgDraw, flagPos, flagMax, g_Language, flagHovered);

    if (flagHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        ToggleLanguage();
    }

    // Переключатель темы вплотную справа от флага
    const ImVec2 themePos(flagMax.x + UiScale(8.0f), flagPos.y);
    const ImVec2 themeSize(UiScale(26.0f), UiScale(26.0f));
    const ImVec2 themeMax(themePos.x + themeSize.x, themePos.y + themeSize.y);

    const bool themeHovered = mouse.x >= themePos.x && mouse.x <= themeMax.x &&
        mouse.y >= themePos.y && mouse.y <= themeMax.y;

    DrawThemeToggleVisual(fgDraw, themePos, themeMax, themeHovered);

    if (themeHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        g_menuTheme = (g_menuTheme == MenuTheme::Dark) ? MenuTheme::Light : MenuTheme::Dark;
        g_themeDirty = true;
    }

    // Статус инжектора справа в заголовке
    const char* injectorLoginText = Tr("Инжектор: оффлайн · логин: —", "Injector: offline · login: —");
    const ImVec2 loginTextSize = ImGui::CalcTextSize(injectorLoginText);
    const ImVec2 loginTextPos(
        windowPos.x + windowSize.x - closeButtonWidth - loginTextSize.x - UiScale(10.0f),
        windowPos.y + (titleBarHeight - loginTextSize.y) * 0.5f);

    const ImVec2 dotPos(loginTextPos.x - UiScale(8.0f), loginTextPos.y + loginTextSize.y * 0.5f);
    fgDraw->AddCircleFilled(dotPos, UiScale(3.2f), IM_COL32(150, 155, 170, 220));
    fgDraw->AddText(loginTextPos, ImGui::GetColorU32(ImGuiCol_TextDisabled), injectorLoginText);

    RenderMenu();

    ImGui::End();

    if (!showMenu) ModelPreview::Close();
}

void Menu::RenderMenu()
{
    const char* tabs[] = {
        Tr("Ножи", "Knives"),
        Tr("Оружие", "Weapons"),
        Tr("Перчатки", "Gloves"),
        Tr("Агент", "Agent"),
        Tr("Музыка", "Music"),
        Tr("Баннихоп", "Bunnyhop"),
        Tr("Настройки", "Settings")
    };
    constexpr int tabCount = 7;
    const float tabHeight = UiScale(38.0f);

    const ImVec2 start = ImGui::GetCursorScreenPos();
    const float availableWidth = ImGui::GetContentRegionAvail().x;
    const float maxTabsWidth = std::max(UiScale(200.0f), availableWidth - UiScale(8.0f));

    float textSum = 0.0f;
    float textWidths[tabCount]{};
    for (int i = 0; i < tabCount; ++i) {
        textWidths[i] = ImGui::CalcTextSize(tabs[i]).x;
        textSum += textWidths[i];
    }

    float spacing = UiScale(6.0f);
    float padX = UiScale(24.0f);

    auto neededWidth = [&]() {
        return UiScale(8.0f) + textSum
            + static_cast<float>(tabCount) * padX
            + static_cast<float>(tabCount - 1) * spacing;
        };

    while (padX > UiScale(12.0f) && neededWidth() > maxTabsWidth)
        padX -= UiScale(1.0f);

    if (neededWidth() > maxTabsWidth && spacing > UiScale(4.0f))
        spacing = UiScale(4.0f);

    float widths[tabCount]{};
    float totalWidth = UiScale(8.0f) + static_cast<float>(tabCount - 1) * spacing;
    for (int i = 0; i < tabCount; ++i) {
        widths[i] = textWidths[i] + padX;
        totalWidth += widths[i];
    }
    totalWidth = std::min(totalWidth, availableWidth - UiScale(4.0f));

    const float tabsOffsetX = std::max(0.0f, (availableWidth - totalWidth) * 0.5f);
    const float tabsX = start.x + tabsOffsetX;

    ImDrawList* draw = ImGui::GetWindowDrawList();
    const ImVec2 containerMin(tabsX, start.y);
    const ImVec2 containerMax(tabsX + totalWidth, start.y + tabHeight);

    // Фон-капсула под вкладками
    draw->AddRectFilled(containerMin, containerMax, g_colPillBg, tabHeight * 0.5f);
    draw->AddRect(containerMin, containerMax, g_colPillBorder, tabHeight * 0.5f, 0, 1.0f);

    // Вкладки
    float x = tabsX + UiScale(4.0f);
    for (int i = 0; i < tabCount; ++i) {
        ImGui::SetCursorScreenPos(ImVec2(x, start.y + UiScale(4.0f)));
        if (PillTab(tabs[i], activeTab == i, ImVec2(widths[i], tabHeight - UiScale(8.0f)))) {
            activeTab = i;
        }
        x += widths[i] + spacing;
    }

    // Контент вкладки
    ImGui::SetCursorScreenPos(ImVec2(start.x, start.y + tabHeight + UiScale(12.0f)));

    switch (activeTab) {
    case TAB_KNIVES:
        RenderKnivesTab();
        break;
    case TAB_WEAPONS:
        RenderWeaponsTab();
        break;
    case TAB_GLOVES:
        RenderGlovesTab();
        break;
    case TAB_AGENTS:
        RenderAgentsTab();
        break;
    case TAB_MUSIC:
        RenderMusicTab();
        break;
    case TAB_BHOP:
        RenderBhopTab();
        break;
    case TAB_CONFIG:
        RenderConfigTab();
        break;
    default:
        RenderKnivesTab();
        break;
    }
}

void RenderBhopTab() {
    MenuUI::BeginCompactContent();

    if (MenuUI::BeginCard("##BhopGeneral", "Bunnyhop")) {
        bool bhop = Bhop::bhopEnabled.load();
        if (ImGui::Checkbox(Tr("Включить Bunnyhop", "Enable Bunnyhop"), &bhop))
            Bhop::bhopEnabled.store(bhop);

        bool ctrl = Bhop::ctrlJumpEnabled.load();
        if (ImGui::Checkbox(Tr("Ctrl Jump (удерживать Ctrl для прыжка)", "Ctrl Jump (hold Ctrl to jump)"), &ctrl))
            Bhop::ctrlJumpEnabled.store(ctrl);

        bool showSpeed = Bhop::showSpeedHud.load();
        if (ImGui::Checkbox(Tr("Показывать текущую скорость", "Show current speed"), &showSpeed))
            Bhop::showSpeedHud.store(showSpeed);
    }
    MenuUI::EndCard();

    if (MenuUI::BeginCard("##BhopSpeed", Tr("Телеметрия скорости", "Speed Telemetry"))) {
        const float maxS = Bhop::maxSpeed.load();
        const float lastJ = Bhop::lastJumpSpeed.load();

        char buf[64]{};

        ImGui::TextUnformatted(Tr("Макс. скорость", "Max Speed"));
        snprintf(buf, sizeof(buf), "%.2f u/s", maxS);
        MenuUI::RightAlignedValue(buf);

        ImGui::TextUnformatted(Tr("Скорость последнего прыжка", "Last Jump Speed"));
        snprintf(buf, sizeof(buf), "%.2f u/s", lastJ);
        MenuUI::RightAlignedValue(buf);
    }
    MenuUI::EndCard();

    if (MenuUI::BeginCard("##BhopJumps", Tr("Статистика прыжков", "Jump Statistics"))) {
        const int jumps = Bhop::jumpCount.load();
        const int streak = Bhop::jumpStreak.load();
        const int best = Bhop::bestStreak.load();
        const float dist = Bhop::distanceTraveled.load();

        char buf[64]{};

        ImGui::TextUnformatted(Tr("Всего прыжков", "Total Jumps"));
        snprintf(buf, sizeof(buf), "%d", jumps);
        MenuUI::RightAlignedValue(buf);

        ImGui::TextUnformatted(Tr("Текущая серия", "Current Streak"));
        snprintf(buf, sizeof(buf), "%d", streak);
        MenuUI::RightAlignedValue(buf);

        ImGui::TextUnformatted(Tr("Лучшая серия", "Best Streak"));
        snprintf(buf, sizeof(buf), "%d", best);
        MenuUI::RightAlignedValue(buf);

        ImGui::TextUnformatted(Tr("Пройденная дистанция", "Distance Traveled"));
        snprintf(buf, sizeof(buf), "%.0f u", dist);
        MenuUI::RightAlignedValue(buf);

        ImGui::Spacing();

        if (ImGui::Button(Tr("Сбросить статистику", "Reset Stats"), ImVec2(ImGui::GetContentRegionAvail().x, 0.0f))) {
            Bhop::ResetStats();
        }
    }
    MenuUI::EndCard();

    MenuUI::EndCompactContent();
}

void RenderConfigTab() {
    MenuUI::BeginCompactContent();

    if (MenuUI::BeginCard("##OnlineCard", Tr("Lootline Online", "Lootline Online")))
    {
        const bool online = Config::onlineOn;
        if (ImGui::Button(
            online ? Tr("Выключить Online", "Turn Online Off") : Tr("Включить Online", "Turn Online On"),
            ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
        {
            Config::onlineOn = !online;
        }

        bool bots = Config::onlineBots;
        if (ImGui::Checkbox(Tr("Мои скины на ботах", "My skins on bots"), &bots))
            Config::onlineBots = bots;

        const std::string status = Online::Status();
        ImGui::TextDisabled("%s", status.c_str());

        const auto peers = Online::Peers();
        if (!peers.empty())
        {
            ImGui::Separator();
            for (const auto& pv : peers)
            {
                const char* state = pv.lootline
                    ? Tr("Online", "Online")
                    : (pv.steam.empty() ? Tr("ожидание", "waiting") : pv.steam.c_str());

                char line[256];
                snprintf(line, sizeof(line), "%s — %s | %s: %d%s%s%s",
                    pv.name.c_str(), state, Tr("скинов", "skins"), pv.skins,
                    pv.knife ? Tr(", нож", ", knife") : "",
                    pv.gloves ? Tr(", перчатки", ", gloves") : "",
                    pv.agent ? Tr(", агент", ", agent") : "");
                ImGui::TextUnformatted(line);
            }
        }
    }
    MenuUI::EndCard();

    if (MenuUI::BeginCard("##UnloadCard", Tr("Приложение", "Application")))
    {
        ImGui::TextUnformatted(Tr("Выгрузить чит без перезапуска игры", "Unload the cheat without restarting the game"));
        ImGui::Spacing();
        // PURPLE кнопка Unload (было розово-красное 0.82, 0.22, 0.28)
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.58f, 0.34f, 0.85f, 0.45f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.64f, 0.40f, 0.92f, 0.65f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.50f, 0.26f, 0.78f, 0.85f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.95f, 1.0f, 1.0f));
        if (ImGui::Button(Tr("Выгрузить", "Unload"), ImVec2(ImGui::GetContentRegionAvail().x, 0.0f)))
            RequestUnload();
        ImGui::PopStyleColor(4);
    }
    MenuUI::EndCard();

    RenderSettingsEditor();
    MenuUI::EndCompactContent();
}