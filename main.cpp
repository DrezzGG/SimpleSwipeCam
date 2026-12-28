#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>

#include <aml-psdk/game_sa/engine/Pad.h>
#include <aml-psdk/game_sa/other/Widgets.h>
#include <aml-psdk/game_sa/utils/TextureUtils.h>
#include <aml-psdk/renderware/RwTexture.h>
#include <aml-psdk/game_sa/entity/PlayerPed.h>
#include <aml-psdk/game_sa/entity/Camera.h>
#include "isautils.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>

MYMOD(net.drezz.bettercamera, BetterCamera, 1.1.7, Drezz)
Config* cfg = nullptr;

BEGIN_DEPLIST()
ADD_DEPENDENCY_VER(net.rusjj.aml, 1.2)
ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.6)
END_DEPLIST()

namespace
{
    static const char kDefaultConfig[] =
        "; ==========================================\n"
        "; BetterCamera Configuration\n"
        "; Author  : Drezz\n"
        "; Credits : RusJJ, ChatGPT\n"
        "; ==========================================\n\n"
        "[BetterCamera]\n\n"
        "; Camera Settings\n"
        "; 0 = Normal\n"
        "; 1 = Inverted\n"
        "Invert Swipe Cam = 0\n\n"
        "; 0 = HOLD\n"
        "; 1 = SWIPE\n"
        "Mode Swipe = 1\n\n"
        "; Minimum swipe distance in pixels\n"
        "Swipe Distance = 60\n\n"
        "; HOLD release delay (milliseconds)\n"
        "; 0 = Disabled\n"
        "Delay Hold = 0\n\n\n"
        "; Arrow Texture\n"
        "; 0 = TvArrow\n"
        "; 1 = Arrow\n"
        "Arrow Texture = 0\n\n\n"
        "; Arrow Appearance\n"
        "Arrow Offset = 30\n"
        "Arrow Size = 55\n"
        "; Arrow Opacity is a percentage (0-100)\n"
        "Arrow Opacity = 100\n";

    void EnsureDefaultConfigFile()
    {
        if (!aml || !aml->GetConfigPath())
        {
            logger->Print(LogP_Warn, "Unable to locate AML config directory; default config was not generated");
            return;
        }

        char path[512];
        std::snprintf(path, sizeof(path), "%s/net.drezz.bettercamera.ini", aml->GetConfigPath());

        // Never rewrite an existing user config. The template is written only once.
        if (aml->FileExists(path))
        {
            logger->Info("Existing BetterCamera config preserved");
            return;
        }

        if (aml->WriteBufferToFile(path, kDefaultConfig, sizeof(kDefaultConfig) - 1))
            logger->Info("Default BetterCamera config generated");
        else
            logger->Print(LogP_Warn, "Unable to generate default BetterCamera config");
    }

    bool ReadConfigValue(const char* key, char* out, size_t outSize)
    {
        if (!aml || !aml->GetConfigPath() || !key || !out || outSize == 0)
            return false;

        char path[512];
        std::snprintf(path, sizeof(path), "%s/net.drezz.bettercamera.ini", aml->GetConfigPath());
        char buffer[8192] = {};
        const int length = aml->ReadFileToBuffer(path, buffer, sizeof(buffer) - 1);
        if (length <= 0)
            return false;

        const std::string content(buffer, static_cast<size_t>(length));
        bool inSection = false;
        size_t lineStart = 0;
        while (lineStart <= content.size())
        {
            const size_t lineEnd = content.find('\n', lineStart);
            const size_t end = lineEnd == std::string::npos ? content.size() : lineEnd;
            const std::string line = content.substr(lineStart, end - lineStart);
            const size_t first = line.find_first_not_of(" \t\r");
            if (first != std::string::npos)
            {
                const std::string trimmed = line.substr(first);
                if (trimmed[0] == '[')
                {
                    inSection = trimmed == "[BetterCamera]";
                }
                else if (inSection && trimmed[0] != ';' && trimmed[0] != '#')
                {
                    const size_t equals = line.find('=', first);
                    if (equals != std::string::npos)
                    {
                        std::string candidate = line.substr(first, equals - first);
                        while (!candidate.empty() && (candidate.back() == ' ' || candidate.back() == '\t'))
                            candidate.pop_back();

                        if (candidate == key)
                        {
                            size_t valueStart = line.find_first_not_of(" \t", equals + 1);
                            if (valueStart == std::string::npos)
                                valueStart = line.size();
                            size_t valueEnd = line.find_first_of(";#", valueStart);
                            if (valueEnd == std::string::npos)
                                valueEnd = line.size();
                            while (valueEnd > valueStart && (line[valueEnd - 1] == ' ' || line[valueEnd - 1] == '\t'))
                                --valueEnd;

                            const std::string value = line.substr(valueStart, valueEnd - valueStart);
                            std::strncpy(out, value.c_str(), outSize - 1);
                            out[outSize - 1] = '\0';
                            return true;
                        }
                    }
                }
            }

            if (lineEnd == std::string::npos)
                break;
            lineStart = lineEnd + 1;
        }
        return false;
    }

    void SaveConfigValue(const char* key, const char* value)
    {
        if (!aml || !aml->GetConfigPath() || !key || !value)
            return;

        char path[512];
        std::snprintf(path, sizeof(path), "%s/net.drezz.bettercamera.ini", aml->GetConfigPath());
        char buffer[8192] = {};
        const int length = aml->ReadFileToBuffer(path, buffer, sizeof(buffer) - 1);
        if (length <= 0)
            return;

        const std::string content(buffer, static_cast<size_t>(length));
        std::string updated;
        updated.reserve(content.size() + 64);
        bool inSection = false;
        bool sectionFound = false;
        bool keyFound = false;
        size_t lineStart = 0;

        while (lineStart <= content.size())
        {
            const size_t lineEnd = content.find('\n', lineStart);
            const bool hasNewline = lineEnd != std::string::npos;
            const size_t end = hasNewline ? lineEnd : content.size();
            std::string line = content.substr(lineStart, end - lineStart);
            const size_t first = line.find_first_not_of(" \t\r");

            if (first != std::string::npos && line[first] == '[')
            {
                const bool nextIsTarget = line.substr(first) == "[BetterCamera]";
                if (inSection && !keyFound && !nextIsTarget)
                {
                    if (!updated.empty() && updated.back() != '\n')
                        updated.push_back('\n');
                    updated += std::string(key) + " = " + value + "\n";
                    keyFound = true;
                }
                inSection = nextIsTarget;
                sectionFound = sectionFound || nextIsTarget;
            }
            else if (inSection && first != std::string::npos && line[first] != ';' && line[first] != '#')
            {
                const size_t equals = line.find('=', first);
                if (equals != std::string::npos)
                {
                    std::string candidate = line.substr(first, equals - first);
                    while (!candidate.empty() && (candidate.back() == ' ' || candidate.back() == '\t'))
                        candidate.pop_back();

                    if (candidate == key)
                    {
                        size_t valueStart = line.find_first_not_of(" \t", equals + 1);
                        if (valueStart == std::string::npos)
                            valueStart = line.size();
                        const size_t comment = line.find_first_of(";#", valueStart);
                        const std::string suffix = comment == std::string::npos
                            ? std::string()
                            : std::string(" ") + line.substr(comment);
                        line = line.substr(0, valueStart) + value + suffix;
                        keyFound = true;
                    }
                }
            }

            updated += line;
            if (hasNewline)
                updated.push_back('\n');

            if (!hasNewline)
                break;
            lineStart = lineEnd + 1;
        }

        if (inSection && !keyFound)
        {
            if (!updated.empty() && updated.back() != '\n')
                updated.push_back('\n');
            updated += std::string(key) + " = " + value + "\n";
            keyFound = true;
        }

        if (sectionFound && keyFound && updated != content &&
            aml->WriteBufferToFile(path, updated.data(), updated.size()))
            logger->Info("Config setting saved: %s=%s", key, value);
    }

    int ReadConfigInt(const char* key, int defaultValue)
    {
        char value[128] = {};
        return ReadConfigValue(key, value, sizeof(value)) ? std::atoi(value) : defaultValue;
    }

    float ReadConfigFloat(const char* key, float defaultValue)
    {
        char value[128] = {};
        return ReadConfigValue(key, value, sizeof(value)) ? static_cast<float>(std::atof(value)) : defaultValue;
    }

    bool ReadConfigBool(const char* key, bool defaultValue)
    {
        return ReadConfigInt(key, defaultValue ? 1 : 0) != 0;
    }

    ISAUtils* g_sautils = nullptr;
    bool g_invertSwipeCam = false;
    int g_modeSwipe = 1;
    bool g_cameraTouchActive = false;
    bool g_swipeTriggeredDuringTouch = false;
    bool g_swipeLookLeft = false;
    bool g_swipeLookRight = false;
    bool g_arrowLookLeft = false;
    bool g_arrowLookRight = false;
    bool g_swipeArrowLatchedLeft = false;
    bool g_swipeArrowLatchedRight = false;
    bool g_holdLookLeft = false;
    bool g_holdLookRight = false;
    bool g_tvArrowLeftReady = false;
    bool g_tvArrowRightReady = false;
    bool g_arrowPngReady = false;
    bool g_arrowPngAttempted = false;
    bool g_arrowPngMissingLogged = false;
    bool g_arrowPngLoadFailureLogged = false;
    RwTexture* g_arrowPngTexture = nullptr;
    int g_appliedArrowTexture = -1;
    bool g_arrowTextureFailureLogged = false;
    float g_swipeDistance = 60.0f;
    float g_arrowOffset = 30.0f;
    float g_arrowSize = 55.0f;
    int g_arrowOpacity = 100;
    int g_arrowTexture = 0;
    int g_delayHoldMs = 0;
    bool g_holdReturnPending = false;
    std::chrono::steady_clock::time_point g_holdReturnDeadline;
    CSprite2d g_tvArrowLeft;
    CSprite2d g_tvArrowRight;
    CSprite2d g_arrowPng;
    unsigned int g_swipeLeftCount = 0;
    unsigned int g_swipeRightCount = 0;

    void SaveIntConfig(const char* key, int value)
    {
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%d", value);
        SaveConfigValue(key, buffer);
    }

    void SaveFloatConfig(const char* key, float value)
    {
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%g", static_cast<double>(value));
        SaveConfigValue(key, buffer);
    }

    void OnInvertChanged(int, int value, void*)
    {
        g_invertSwipeCam = value != 0;
        SaveIntConfig("Invert Swipe Cam", g_invertSwipeCam ? 1 : 0);
    }

    void OnModeSwipeChanged(int, int value, void*)
    {
        g_modeSwipe = value ? 1 : 0;
        SaveIntConfig("Mode Swipe", g_modeSwipe);
        g_holdLookLeft = g_holdLookRight = false;
        g_swipeLookLeft = g_swipeLookRight = false;
        g_arrowLookLeft = g_arrowLookRight = false;
        g_swipeArrowLatchedLeft = g_swipeArrowLatchedRight = false;
        g_holdReturnPending = false;
    }

    void OnSwipeDistanceChanged(int, int value, void*) { g_swipeDistance = (float)value; SaveFloatConfig("Swipe Distance", g_swipeDistance); }
    void OnArrowOffsetChanged(int, int value, void*) { g_arrowOffset = (float)value; SaveFloatConfig("Arrow Offset", g_arrowOffset); }
    void OnArrowSizeChanged(int, int value, void*) { g_arrowSize = (float)value; SaveFloatConfig("Arrow Size", g_arrowSize); }
    void OnArrowOpacityChanged(int, int value, void*)
    {
        g_arrowOpacity = value < 0 ? 0 : (value > 100 ? 100 : value);
        SaveIntConfig("Arrow Opacity", g_arrowOpacity);
    }
    void OnArrowTextureChanged(int, int value, void*)
    {
        g_arrowTexture = value == 1 ? 1 : 0;
        g_appliedArrowTexture = -1;
        g_arrowTextureFailureLogged = false;
        SaveIntConfig("Arrow Texture", g_arrowTexture);
    }

    void RegisterSautilsSettings()
    {
        g_sautils = reinterpret_cast<ISAUtils*>(GetInterface("SAUtils"));
        if (!g_sautils) { logger->Info("SAUtils unavailable; menu settings skipped"); return; }
        static const char* onOff[] = { "OFF", "ON" };
        static const char* modes[] = { "HOLD", "SWIPE" };
        static const char* textures[] = { "TvArrow", "Arrow" };
        g_sautils->AddClickableItem(SetType_Mods, "Invert Camera Swipe", g_invertSwipeCam ? 1 : 0, 0, 1, onOff, OnInvertChanged, nullptr);
        g_sautils->AddClickableItem(SetType_Mods, "Mode Camera Swipe", g_modeSwipe, 0, 1, modes, OnModeSwipeChanged, nullptr);
        g_sautils->AddClickableItem(SetType_Mods, "Arrow Texture", g_arrowTexture, 0, 1, textures, OnArrowTextureChanged, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Swipe Distance", (int)g_swipeDistance, 1, 200, OnSwipeDistanceChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Offset", (int)g_arrowOffset, 0, 300, OnArrowOffsetChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Size", (int)g_arrowSize, 8, 128, OnArrowSizeChanged, nullptr, nullptr);
        g_sautils->AddSliderItem(SetType_Mods, "Arrow Opacity", g_arrowOpacity, 0, 100, OnArrowOpacityChanged, nullptr, nullptr);
    }

    // Keep the original 1.1.0 camera input target.
    // Do not route swipe input through alternate look widgets used by aircraft layouts.
    struct VehicleSwipeWidget { CWidget* widget; CTouchInterface::WidgetIDs id; };

    VehicleSwipeWidget GetVehicleSwipeWidget()
    {
        return {
            CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_CAM_TOGGLE],
            CTouchInterface::WIDGET_CAM_TOGGLE
        };
    }

    bool IsPlayerInVehicle()
    {
        CPlayerPed* player = FindPlayerPed(0);
        return player != nullptr && player->bInVehicle;
    }

    void LoadArrowTextures(CWidget* cameraWidget)
    {
        // Use the native CWidget::SetTexture path from the working 1.1.0 code.
        // Directly attaching texdb pointers did not reliably render the sprites.
        const bool oldLeft = g_tvArrowLeftReady;
        const bool oldRight = g_tvArrowRightReady;
        const bool oldCustom = g_arrowPngReady;

        if (cameraWidget && !g_tvArrowLeftReady)
        {
            cameraWidget->SetTexture(g_tvArrowLeft, const_cast<char*>("TVArrow_Left"), true);
            g_tvArrowLeftReady = g_tvArrowLeft.m_pTexture != nullptr;
        }
        if (cameraWidget && !g_tvArrowRightReady)
        {
            cameraWidget->SetTexture(g_tvArrowRight, const_cast<char*>("TVArrow_Right"), true);
            g_tvArrowRightReady = g_tvArrowRight.m_pTexture != nullptr;
        }

        // Arrow.png is a loose PNG in AML's config directory, not a texdb entry.
        // Keep the exact path and each loading stage visible in ginput-diagnosis-style logs.
        if (!g_arrowPngReady && !g_arrowPngAttempted && aml && aml->GetConfigPath())
        {
            char path[512] = {};
            std::snprintf(path, sizeof(path), "%s/Arrow.png", aml->GetConfigPath());
            const bool fileExists = aml->FileExists(path);
            if (fileExists)
            {
                g_arrowPngAttempted = true;
                logger->Info("Arrow.png found: path=%s; starting PNG decode", path);
                g_arrowPngTexture = TextureUtils::LoadPNG(path, "BetterCameraArrow");
                g_arrowPngReady = g_arrowPngTexture != nullptr && g_arrowPngTexture->raster != nullptr;
                logger->Info("Arrow.png decode result: texture=%p raster=%p ready=%d",
                    g_arrowPngTexture,
                    g_arrowPngTexture ? g_arrowPngTexture->raster : nullptr,
                    g_arrowPngReady ? 1 : 0);
                if (!g_arrowPngReady && !g_arrowPngLoadFailureLogged)
                {
                    logger->Print(LogP_Warn, "Arrow.png exists but TextureUtils::LoadPNG failed to create a usable texture");
                    g_arrowPngLoadFailureLogged = true;
                }
            }
            else if (!g_arrowPngMissingLogged)
            {
                logger->Print(LogP_Warn, "Arrow.png not found at AML config path: %s", path);
                g_arrowPngMissingLogged = true;
            }
        }

        if (oldLeft != g_tvArrowLeftReady || oldRight != g_tvArrowRightReady || oldCustom != g_arrowPngReady)
            logger->Info("Arrow textures: TVArrow_Left=%d TVArrow_Right=%d Arrow=%d",
                g_tvArrowLeftReady ? 1 : 0, g_tvArrowRightReady ? 1 : 0, g_arrowPngReady ? 1 : 0);
    }

    // Match GInput's live icon-style refresh: remember the applied style and
    // update the persistent sprite texture only when the SAUtils selection changes.
    void RefreshArrowTextureSelection()
    {
        if (g_appliedArrowTexture == g_arrowTexture)
            return;

        if (g_arrowTexture == 1 && g_arrowPngReady)
        {
            // Loose PNG textures are created by TextureUtils on the render thread;
            // unlike GInput's texdb keys, attach the returned RwTexture directly.
            g_arrowPng.m_pTexture = g_arrowPngTexture;
            logger->Info("Arrow sprite attached: spriteTexture=%p loadedTexture=%p raster=%p",
                g_arrowPng.m_pTexture,
                g_arrowPngTexture,
                g_arrowPngTexture ? g_arrowPngTexture->raster : nullptr);
        }

        g_appliedArrowTexture = g_arrowTexture;
        logger->Info("Arrow texture selection refreshed: selected=%s ready=%d",
            g_arrowTexture == 1 ? "Arrow" : "TvArrow",
            g_arrowTexture == 1 ? (g_arrowPngReady ? 1 : 0) : 1);
    }

    void DrawArrowSprite(CSprite2d& sprite, bool flipHorizontal, const CRect& rect, const CRGBA& color)
    {
        if (flipHorizontal)
            sprite.Draw(rect, color, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
        else
            sprite.Draw(rect, color, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
    }

    bool IsCameraSwipeLeft(CWidget* cameraWidget)
    {
        const int touchIndex = cameraWidget->m_nTouchIndex;
        if (touchIndex < 0 || touchIndex >= CTouchInterface::m_nMaxTouches)
            return false;
        if (CWidget::m_pInitialTouchWidget[touchIndex] != cameraWidget ||
            !CTouchInterface::IsTouchDown(touchIndex))
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CWidget::m_vecTouchAnchor[touchIndex];
        return current.x < anchor.x - g_swipeDistance;
    }

    bool IsCameraSwipeRight(CWidget* cameraWidget)
    {
        const int touchIndex = cameraWidget->m_nTouchIndex;
        if (touchIndex < 0 || touchIndex >= CTouchInterface::m_nMaxTouches)
            return false;
        if (CWidget::m_pInitialTouchWidget[touchIndex] != cameraWidget ||
            !CTouchInterface::IsTouchDown(touchIndex))
            return false;

        const CVector2D current = CTouchInterface::GetTouchPosition(touchIndex);
        const CVector2D anchor = CWidget::m_vecTouchAnchor[touchIndex];
        return current.x > anchor.x + g_swipeDistance;
    }
}

// Track the camera widget's initial touch slot and its release event.
DECL_HOOK(void, CTouchInterface__Update)
{
    CTouchInterface__Update();

    const VehicleSwipeWidget swipeWidget = GetVehicleSwipeWidget();
    CWidget* cameraWidget = swipeWidget.widget;
    if (!IsPlayerInVehicle() || !cameraWidget)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_swipeLookLeft = false;
        g_swipeLookRight = false;
        g_arrowLookLeft = false;
        g_arrowLookRight = false;
        g_swipeArrowLatchedLeft = false;
        g_swipeArrowLatchedRight = false;
        g_cameraTouchActive = false;
        g_swipeTriggeredDuringTouch = false;
        g_holdReturnPending = false;
        return;
    }

    const int touchIndex = cameraWidget->m_nTouchIndex;
    const bool ownsTouch = touchIndex >= 0 && touchIndex < CTouchInterface::m_nMaxTouches &&
        CWidget::m_pInitialTouchWidget[touchIndex] == cameraWidget && CTouchInterface::IsTouchDown(touchIndex);
    const auto now = std::chrono::steady_clock::now();
    if (ownsTouch && !g_cameraTouchActive)
    {
        g_cameraTouchActive = true;
        g_swipeTriggeredDuringTouch = false;
        g_holdReturnPending = false;
        if (touchIndex >= 0 && touchIndex < CTouchInterface::m_nMaxTouches)
        {
        }
    }

    if (g_holdReturnPending && now >= g_holdReturnDeadline)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
        g_holdReturnPending = false;
    }
    const bool swipedLeft = IsCameraSwipeLeft(cameraWidget);
    const bool swipedRight = IsCameraSwipeRight(cameraWidget);
    if (swipedLeft || swipedRight) g_swipeTriggeredDuringTouch = true;
    g_arrowLookLeft = swipedLeft;
    g_arrowLookRight = swipedRight;
    // SWIPE mode keeps the last physical swipe arrow visible after finger release.
    // HOLD mode uses only the live touch state and hides the arrow on release.
    if (g_modeSwipe == 1 && swipedLeft != swipedRight)
    {
        g_swipeArrowLatchedLeft = swipedLeft;
        g_swipeArrowLatchedRight = swipedRight;
    }
    else if (g_modeSwipe == 1 && ownsTouch)
    {
        // The finger returned to the camera button's neutral center zone.
        // Clear the persistent arrow because the camera is back to its normal view.
        g_swipeArrowLatchedLeft = false;
        g_swipeArrowLatchedRight = false;
    }

    // Both modes use GTA's native touch-anchor threshold while the finger is down.
    // Their difference is the release behavior, not the live look input.
    if (swipedLeft != swipedRight)
    {
        if (g_invertSwipeCam)
        {
            g_holdLookLeft = swipedRight;
            g_holdLookRight = swipedLeft;
        }
        else
        {
            g_holdLookLeft = swipedLeft;
            g_holdLookRight = swipedRight;
        }
    }
    else if (ownsTouch)
    {
        g_holdLookLeft = false;
        g_holdLookRight = false;
    }

    // Restore the release handling from the confirmed 0.3.9 behavior:
    // HOLD uses widget ownership; SWIPE uses GTA's actual IsReleased event.
    CVector2D releasePosition;
    const bool touchReleased = (g_modeSwipe == 0)
        ? (!ownsTouch && g_cameraTouchActive)
        : CTouchInterface::IsReleased(swipeWidget.id, &releasePosition, 0);

    if (touchReleased)
    {
        g_arrowLookLeft = false;
        g_arrowLookRight = false;

        if (g_modeSwipe == 0)
        {
            g_swipeArrowLatchedLeft = false;
            g_swipeArrowLatchedRight = false;

            // Delay Hold applies only to HOLD mode. SWIPE always keeps the
            // reached camera angle immediately, with no return-delay timer.
            if (g_delayHoldMs > 0 && (g_holdLookLeft || g_holdLookRight))
            {
                g_holdReturnPending = true;
                g_holdReturnDeadline = now + std::chrono::milliseconds(g_delayHoldMs);
            }
            else
            {
                g_holdLookLeft = false;
                g_holdLookRight = false;
                g_holdReturnPending = false;
            }
        }
        else
        {
            g_holdLookLeft = false;
            g_holdLookRight = false;
            g_holdReturnPending = false;
            // SWIPE leaves its last arrow visible and does not reset the reached camera angle.
        }

        g_cameraTouchActive = false;
        g_swipeTriggeredDuringTouch = false;
    }

    g_swipeLookLeft = g_holdLookLeft && !g_holdLookRight;
    g_swipeLookRight = g_holdLookRight && !g_holdLookLeft;
}

// Draw arrow feedback around the existing camera widget, without creating a control.
DECL_HOOK(void, CTouchInterface__DrawAll, bool enabled)
{
    CTouchInterface__DrawAll(enabled);

    const bool showLeftArrow = g_arrowLookLeft || (g_modeSwipe == 1 && g_swipeArrowLatchedLeft);
    const bool showRightArrow = g_arrowLookRight || (g_modeSwipe == 1 && g_swipeArrowLatchedRight);
    if (!enabled || (!showLeftArrow && !showRightArrow))
        return;

    const VehicleSwipeWidget swipeWidget = GetVehicleSwipeWidget();
    CWidget* cameraWidget = swipeWidget.widget;
    if (!cameraWidget)
        return;

    LoadArrowTextures(cameraWidget);
    RefreshArrowTextureSelection();

    const CRect& bounds = cameraWidget->m_RectScreen;
    const float centerY = (bounds.top + bounds.bottom) * 0.5f;
    const float arrowSize = g_arrowSize;
    const float centerX = (bounds.left + bounds.right) * 0.5f;
    const float halfButtonWidth = (bounds.right - bounds.left) * 0.5f;
    const float gap = g_arrowOffset;
    const unsigned char arrowAlpha = static_cast<unsigned char>((g_arrowOpacity * 255 + 50) / 100);
    const CRGBA arrowColor(255, 255, 255, arrowAlpha);

    if (showLeftArrow)
    {
        const float x = centerX - halfButtonWidth - gap - arrowSize;
        const CRect rect(x, centerY - arrowSize * 0.5f, x + arrowSize, centerY + arrowSize * 0.5f);
        if (g_arrowTexture == 1)
        {
            if (g_arrowPngReady)
                DrawArrowSprite(g_arrowPng, true, rect, arrowColor);
            else if (!g_arrowTextureFailureLogged)
            {
                logger->Print(LogP_Warn, "Arrow selected but Arrow.png texture is unavailable; TvArrow fallback is disabled");
                g_arrowTextureFailureLogged = true;
            }
        }
        else if (g_tvArrowLeftReady)
            DrawArrowSprite(g_tvArrowLeft, false, rect, arrowColor);
    }
    else if (showRightArrow)
    {
        const float x = centerX + halfButtonWidth + gap;
        const CRect rect(x, centerY - arrowSize * 0.5f, x + arrowSize, centerY + arrowSize * 0.5f);
        if (g_arrowTexture == 1)
        {
            if (g_arrowPngReady)
                DrawArrowSprite(g_arrowPng, false, rect, arrowColor);
            else if (!g_arrowTextureFailureLogged)
            {
                logger->Print(LogP_Warn, "Arrow selected but Arrow.png texture is unavailable; TvArrow fallback is disabled");
                g_arrowTextureFailureLogged = true;
            }
        }
        else if (g_tvArrowRightReady)
            DrawArrowSprite(g_tvArrowRight, false, rect, arrowColor);
    }
}

// Preserve physical/controller input and add the swipe as a native look input.
DECL_HOOK(bool, CPad__GetLookLeft, CPad* self, bool bCheckWidget)
{
    return CPad__GetLookLeft(self, bCheckWidget) || g_swipeLookLeft;
}

DECL_HOOK(bool, CPad__GetLookRight, CPad* self, bool bCheckWidget)
{
    return CPad__GetLookRight(self, bCheckWidget) || g_swipeLookRight;
}

ON_MOD_LOAD()
{
    logger->SetTag("BetterCamera");
    EnsureDefaultConfigFile();
    g_invertSwipeCam = ReadConfigBool("Invert Swipe Cam", false);
    g_modeSwipe = ReadConfigInt("Mode Swipe", 1) != 0 ? 1 : 0;
    g_swipeDistance = ReadConfigFloat("Swipe Distance", 60.0f);
    g_arrowOffset = ReadConfigFloat("Arrow Offset", 30.0f);
    g_arrowSize = ReadConfigFloat("Arrow Size", 55.0f);
    g_arrowOpacity = ReadConfigInt("Arrow Opacity", 100);
    g_delayHoldMs = ReadConfigInt("Delay Hold", 0);
    g_arrowTexture = ReadConfigInt("Arrow Texture", 0) == 1 ? 1 : 0;
    if (g_swipeDistance < 1.0f) g_swipeDistance = 1.0f;
    if (g_swipeDistance > 200.0f) g_swipeDistance = 200.0f;
    if (g_arrowOffset < 0.0f) g_arrowOffset = 0.0f;
    if (g_arrowOffset > 300.0f) g_arrowOffset = 300.0f;
    if (g_arrowSize < 8.0f) g_arrowSize = 8.0f;
    if (g_arrowSize > 128.0f) g_arrowSize = 128.0f;
    if (g_arrowOpacity < 0) g_arrowOpacity = 0;
    if (g_arrowOpacity > 100) g_arrowOpacity = 100;
    if (g_delayHoldMs < 0) g_delayHoldMs = 0;
    if (g_delayHoldMs > 10000) g_delayHoldMs = 10000;
    RegisterSautilsSettings();

    HOOK(CTouchInterface__Update, CTouchInterface::Update);
    HOOK(CTouchInterface__DrawAll, CTouchInterface::DrawAll);
    HOOKSYM(CPad__GetLookLeft, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad11GetLookLeftEb");
    HOOKSYM(CPad__GetLookRight, aml->GetLibHandle("libGTASA.so"), "_ZN4CPad12GetLookRightEb");

    logger->Info("BetterCamera 1.1.7 loaded. VehicleScope=original-1.1.0-camera-toggle Invert=%d ModeSwipe=%d ArrowTexture=%d SAUtils=%d SwipeDistance=%.1f DelayHold=%d ArrowOffset=%.1f ArrowSize=%.1f ArrowOpacity=%d",
        g_invertSwipeCam ? 1 : 0, g_modeSwipe, g_arrowTexture, g_sautils ? 1 : 0, g_swipeDistance, g_delayHoldMs, g_arrowOffset, g_arrowSize, g_arrowOpacity);
}
