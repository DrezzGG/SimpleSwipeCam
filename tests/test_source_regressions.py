#!/usr/bin/env python3
"""Source-level regression checks for BetterCamera's texture and touch routing."""
from pathlib import Path
code = (Path(__file__).resolve().parents[1] / "main.cpp").read_text(encoding="utf-8")

def section(start, end):
    return code[code.index(start):code.index(end, code.index(start))]

assert 'cameraWidget->SetTexture(g_tvArrowLeft, const_cast<char*>("TVArrow_Left"), true);' in code
assert 'cameraWidget->SetTexture(g_tvArrowRight, const_cast<char*>("TVArrow_Right"), true);' in code
assert 'TextureUtils::LoadPNG(path, "BetterCameraArrow")' in code
assert "Arrow.png found: path=%s; starting PNG decode" in code
assert "Arrow.png decode result: texture=%p raster=%p ready=%d" in code
assert "Arrow.png not found at AML config path: %s" in code
assert "g_arrowPng.m_pTexture = g_arrowPngTexture;" in code
assert "Arrow sprite attached: spriteTexture=%p loadedTexture=%p raster=%p" in code
assert "g_arrowPng.SetTexture(path);" not in code
assert "g_arrowPng.SetTexture(\"BetterCameraArrow\")" not in code
assert 'std::snprintf(path, sizeof(path), "%s/Arrow.png", aml->GetConfigPath())' in code
assert "AddSliderItem(SetType_Mods, \"Arrow Opacity\", g_arrowOpacity, 0, 100" in code
assert "(g_arrowOpacity * 255 + 50) / 100" in code
assert "static_cast<unsigned char>(g_arrowOpacity)" not in code
assert "g_arrowTexturesAttempted" not in code
assert "LoadArrowTextures(cameraWidget);" in code
assert "CTouchInterface__CreateAll" not in code
assert "CTouchInterface__LoadAllTextureDBs" not in code


selection = section("void OnArrowTextureChanged(", "void RegisterSautilsSettings()")
assert 'SaveIntConfig("Arrow Texture", g_arrowTexture);' in selection
assert "g_appliedArrowTexture = -1;" in selection
assert "ResetArrowTextures" not in selection
assert "Arrow selected but Arrow.png texture is unavailable; TvArrow fallback is disabled" in code
assert "g_appliedArrowTexture == g_arrowTexture" in code
assert 'static const char* textures[] = { "TvArrow", "Arrow" };' in code

routing = section("VehicleSwipeWidget GetVehicleSwipeWidget()", "bool IsPlayerInVehicle()")
assert "WIDGET_CAM_TOGGLE" in routing
assert "WIDGET_LOOK" not in routing
assert "WIDGET_SHOOT_LOOK" not in routing
assert "IsReleased(swipeWidget.id, &releasePosition, 0)" in code
assert "BetterCamera, 1.1.7" in code
print("BetterCamera source regression checks: PASS")
