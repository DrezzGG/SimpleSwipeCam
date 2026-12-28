#!/usr/bin/env python3
"""Source-level regression checks for BetterCamera's texture and touch routing."""
from pathlib import Path
code = (Path(__file__).resolve().parents[1] / "main.cpp").read_text(encoding="utf-8")

def section(start, end):
    return code[code.index(start):code.index(end, code.index(start))]

assert "TextureDatabaseRuntime::GetTexture(textureName)" in code
assert 'AttachMobileTexture(g_tvArrowLeft, "TVArrow_Left")' in code
assert 'AttachMobileTexture(g_tvArrowRight, "TVArrow_Right")' in code
assert "TextureUtils::LoadPNG(path, \"BetterCameraArrow\")" in code
assert 'std::snprintf(path, sizeof(path), "%s/Arrow.png", aml->GetConfigPath())' in code
assert "AddSliderItem(SetType_Mods, \"Arrow Opacity\", g_arrowOpacity, 0, 100" in code
assert "(g_arrowOpacity * 255 + 50) / 100" in code
assert "static_cast<unsigned char>(g_arrowOpacity)" not in code
assert "g_arrowTexturesAttempted" not in code
assert "RwTextureAddRef(texture)" in code
assert "DECL_HOOK(int, CTouchInterface__CreateAll)" in code
assert "const int result = CTouchInterface__CreateAll();" in code
assert "LoadArrowTextures();" in section("DECL_HOOK(int, CTouchInterface__CreateAll)", "// Track the camera widget") 
assert "HOOK(CTouchInterface__CreateAll, CTouchInterface::CreateAll)" in code
assert "CTouchInterface__LoadAllTextureDBs" not in code


selection = section("void OnArrowTextureChanged(", "void RegisterSautilsSettings()")
assert 'SaveIntConfig("Arrow Texture", g_arrowTexture);' in selection
assert "ResetArrowTextures" not in selection
assert 'static const char* textures[] = { "TvArrow", "Arrow.png" };' in code

routing = section("VehicleSwipeWidget GetVehicleSwipeWidget()", "bool IsPlayerInVehicle()")
assert "WIDGET_CAM_TOGGLE" in routing
assert "WIDGET_LOOK" not in routing
assert "WIDGET_SHOOT_LOOK" not in routing
assert "IsReleased(swipeWidget.id, &releasePosition, 0)" in code
assert "BetterCamera, 1.1.5" in code
print("BetterCamera source regression checks: PASS")
