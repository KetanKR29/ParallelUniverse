#include "UIManager.h"

#include <cmath>
#include <sstream>

#include "rlgl.h"
#include "VisualConfig.h"

UIManager::UIManager()
    : m_screen(UIScreen::MAIN_MENU),
      m_menuSelected(0),
      m_pendingAction(UIMenuAction::None),
      m_fadeAlpha(1.0f),   // start fully black, fade IN to menu
      m_fadeDir(-1.0f),    // alpha decreasing: fading in from black
      m_bgTime(0.0f),
      m_titlePulse(0.0f),
      m_bestScore(0.0f) {
    m_buttonHoverAlpha[0] = 0.0f;
    m_buttonHoverAlpha[1] = 0.0f;
    m_buttonHoverAlpha[2] = 0.0f;
    m_buttonHoverAlpha[3] = 0.0f;
    m_screenStack.Push(UIScreen::MAIN_MENU);
}

UIManager::~UIManager() {}

UIMenuAction UIManager::UpdateMenuInput(float dt) {
    UIMenuAction action = UIMenuAction::None;
    m_titlePulse += dt;
    if (m_titlePulse > 6.283185f) m_titlePulse -= 6.283185f;

    UIScreen top = m_screen;

    // ---- Fade transition ----
    // fadeDir = -1.0f: fading IN from black (alpha 1 -> 0, screen appears)
    // fadeDir = +1.0f: fading OUT to black (alpha 0 -> 1, screen disappears)
    if (m_fadeAlpha > 0.0f && m_fadeDir < 0.0f) {
        // Fading in from black: alpha decreases toward 0
        m_fadeAlpha -= dt / VisualConfig::UI::FadeTransitionTime;
        if (m_fadeAlpha < 0.0f) {
            m_fadeAlpha = 0.0f;
            m_fadeDir = 0.0f;  // transition complete, input unblocked
        }
    } else if (m_fadeAlpha < 1.0f && m_fadeDir > 0.0f) {
        // Fading out to black: alpha increases toward 1
        m_fadeAlpha += dt / VisualConfig::UI::FadeTransitionTime;
        if (m_fadeAlpha > 1.0f) {
            m_fadeAlpha = 1.0f;
            // Fade-out complete: deliver the pending action
            if (m_pendingAction != UIMenuAction::None) {
                action = m_pendingAction;
                m_pendingAction = UIMenuAction::None;
                m_fadeDir = -1.0f;  // fade back in for the next screen
                TraceLog(LOG_INFO, "UI: Fade-out complete, delivering pending menu action");
                return action;  // deliver before input-blocking check discards it
            }
        }
    }

    // Block input while any transition is in progress
    if (m_fadeDir != 0.0f) {
        return UIMenuAction::None;
    }

    // ---- MAIN_MENU ----
    if (top == UIScreen::MAIN_MENU) {
        if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
            m_menuSelected = (m_menuSelected + 2) % 3;
        } else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
            m_menuSelected = (m_menuSelected + 1) % 3;
        }

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
            m_fadeDir = +1.0f;   // start fading out to black
            m_fadeAlpha = 0.0f;
            TraceLog(LOG_INFO, "UI: ENTER/SPACE pressed, starting fade-out");
            if (m_menuSelected == 0) { m_pendingAction = UIMenuAction::Play; TraceLog(LOG_INFO, "UI: pending action = Play (ENTER)"); }
            if (m_menuSelected == 1) m_pendingAction = UIMenuAction::Controls;
            if (m_menuSelected == 2) m_pendingAction = UIMenuAction::Quit;
            return UIMenuAction::None;
        }

        // Mouse
        Vector2 mouse = GetMousePosition();
        float btnW = VisualConfig::UI::ButtonWidth;
        float btnH = VisualConfig::UI::ButtonHeight;
        float startY = Config::WINDOW_HEIGHT * 0.55f;
        float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;
        for (int i = 0; i < 3; ++i) {
            float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
            if (ButtonHovered(cx, by, btnW, btnH)) {
                m_buttonHoverAlpha[i] += 0.15f;
                if (m_buttonHoverAlpha[i] > 1.0f) m_buttonHoverAlpha[i] = 1.0f;
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    m_fadeDir = +1.0f;
                    m_fadeAlpha = 0.0f;
                    TraceLog(LOG_INFO, "UI: Mouse clicked on button, starting fade-out");
                    if (i == 0) { m_pendingAction = UIMenuAction::Play; TraceLog(LOG_INFO, "UI: pending action = Play (mouse)"); }
                    if (i == 1) m_pendingAction = UIMenuAction::Controls;
                    if (i == 2) m_pendingAction = UIMenuAction::Quit;
                    return UIMenuAction::None;
                }
            } else {
                m_buttonHoverAlpha[i] -= 0.15f;
                if (m_buttonHoverAlpha[i] < 0.0f) m_buttonHoverAlpha[i] = 0.0f;
            }
        }
        return UIMenuAction::None;
    }

    // ---- CONTROLS / PAUSED / GAME_OVER ----
    // Back via ESC
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (top == UIScreen::CONTROLS) return UIMenuAction::Back;
        if (top == UIScreen::PAUSED) return UIMenuAction::Resume;
        if (top == UIScreen::GAME_OVER) return UIMenuAction::MainMenu;
    }

    // Mouse back / action buttons
    Vector2 mouse = GetMousePosition();
    float btnW = VisualConfig::UI::ButtonWidth;
    float btnH = VisualConfig::UI::ButtonHeight;
    float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;

    if (top == UIScreen::CONTROLS) {
        float panelW = 640.0f;
        float panelH = 420.0f;
        float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
        float by = py + panelH - btnH - 30.0f;
        if (ButtonHovered(cx, by, btnW, btnH)) {
            m_buttonHoverAlpha[3] += 0.15f;
            if (m_buttonHoverAlpha[3] > 1.0f) m_buttonHoverAlpha[3] = 1.0f;
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                return UIMenuAction::Back;
            }
        } else {
            m_buttonHoverAlpha[3] -= 0.15f;
            if (m_buttonHoverAlpha[3] < 0.0f) m_buttonHoverAlpha[3] = 0.0f;
        }
    } else if (top == UIScreen::PAUSED) {
        float panelH = 300.0f;
        float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
        float startY = py + 110.0f;
        const char* labels[3] = {"RESUME", "RESTART", "MAIN MENU"};
        for (int i = 0; i < 3; ++i) {
            float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
            if (ButtonHovered(cx, by, btnW, btnH)) {
                m_buttonHoverAlpha[i] += 0.15f;
                if (m_buttonHoverAlpha[i] > 1.0f) m_buttonHoverAlpha[i] = 1.0f;
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (i == 0) return UIMenuAction::Resume;
                    if (i == 1) return UIMenuAction::Restart;
                    if (i == 2) return UIMenuAction::MainMenu;
                }
            } else {
                m_buttonHoverAlpha[i] -= 0.15f;
                if (m_buttonHoverAlpha[i] < 0.0f) m_buttonHoverAlpha[i] = 0.0f;
            }
        }
    } else if (top == UIScreen::GAME_OVER) {
        float panelH = 360.0f;
        float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
        float startY = py + 200.0f;
        const char* labels[2] = {"RETRY", "MAIN MENU"};
        for (int i = 0; i < 2; ++i) {
            float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
            if (ButtonHovered(cx, by, btnW, btnH)) {
                m_buttonHoverAlpha[i] += 0.15f;
                if (m_buttonHoverAlpha[i] > 1.0f) m_buttonHoverAlpha[i] = 1.0f;
                if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                    if (i == 0) return UIMenuAction::Restart;
                    if (i == 1) return UIMenuAction::MainMenu;
                }
            } else {
                m_buttonHoverAlpha[i] -= 0.15f;
                if (m_buttonHoverAlpha[i] < 0.0f) m_buttonHoverAlpha[i] = 0.0f;
            }
        }
    }

    return UIMenuAction::None;
}

void UIManager::DrawMenuBackground(float dt, const Vector3& /*cameraPos*/) {
    m_bgTime += dt;

    // Cross-fade sky colour between U1 and U2 palettes every ~8 seconds.
    float cycle = std::fmodf(m_bgTime, VisualConfig::UI::MenuPaletteCycleSeconds)
                  / VisualConfig::UI::MenuPaletteCycleSeconds;
    Color topU1 = {77, 153, 255, 255};
    Color topU2 = {89, 26, 140, 255};
    Color horU1 = {192, 230, 255, 255};
    Color horU2 = {230, 102, 51, 255};
    auto lerpC = [](Color a, Color b, float t) {
        return Color{(unsigned char)(a.r + (b.r - a.r) * t),
                     (unsigned char)(a.g + (b.g - a.g) * t),
                     (unsigned char)(a.b + (b.b - a.b) * t), 255};
    };
    Color top = lerpC(topU1, topU2, cycle);
    Color hor = lerpC(horU1, horU2, cycle);

    // 2D gradient sky
    DrawRectangleGradientV(0, 0, GetScreenWidth(), GetScreenHeight(), top, hor);

    // Sun disc (subtle, behind everything)
    int cx = (int)(GetScreenWidth() * 0.75f);
    int cy = (int)(GetScreenHeight() * 0.25f);
    DrawCircle(cx, cy, 60, Fade({255, 200, 120, 255}, 0.15f +
                                0.1f * std::sinf(m_bgTime * 2.0f)));

    // Begin 3D for the road
    Camera3D cam = {0};
    cam.position = {0.0f, 6.0f, 14.0f};
    cam.target = {0.0f, 0.0f, -10.0f};
    cam.up = {0.0f, 1.0f, 0.0f};
    cam.fovy = 45.0f;
    cam.projection = CAMERA_PERSPECTIVE;
    BeginMode3D(cam);

    // Road surface segments scrolling toward camera (-Z is forward)
    Color roadC = VisualConfig::Road::RoadSurfaceU1;
    if (cycle > 0.5f) roadC = VisualConfig::Road::RoadSurfaceU2;
    const float roadW = 12.0f;
    const float y = 0.0f;
    const float scroll = std::fmodf(m_bgTime * 12.0f, 30.0f);
    const float segLen = 6.0f;
    const int segCount = 24;
    for (int i = 0; i < segCount; ++i) {
        float zStart = scroll - i * segLen;
        float zEnd = zStart - segLen;
        if (zEnd > 60.0f) continue;
        if (zStart < -60.0f) continue;
        rlPushMatrix();
        rlBegin(RL_QUADS);
        rlNormal3f(0.0f, 1.0f, 0.0f);
        rlColor4ub(roadC.r, roadC.g, roadC.b, roadC.a);
        rlVertex3f(-roadW * 0.5f, y, zStart);
        rlVertex3f(roadW * 0.5f, y, zStart);
        rlVertex3f(roadW * 0.5f, y, zEnd);
        rlVertex3f(-roadW * 0.5f, y, zEnd);
        rlEnd();
        rlPopMatrix();
    }

    // Lane dashes (white dashed lines)
    for (int lane = 0; lane < 2; ++lane) {
        float dx = (lane == 0) ? -2.0f : 2.0f;
        for (int i = 0; i < segCount; ++i) {
            float zStart = scroll - i * (segLen + 4.0f) - segLen * 0.5f;
            float zEnd = zStart - segLen;
            if (zEnd > 60.0f || zStart < -60.0f) continue;
            rlPushMatrix();
            rlBegin(RL_QUADS);
            rlNormal3f(0.0f, 1.0f, 0.0f);
            rlColor4ub(220, 220, 220, 220);
            rlVertex3f(dx - 0.15f, y + 0.01f, zStart);
            rlVertex3f(dx + 0.15f, y + 0.01f, zStart);
            rlVertex3f(dx + 0.15f, y + 0.01f, zEnd);
            rlVertex3f(dx - 0.15f, y + 0.01f, zEnd);
            rlEnd();
            rlPopMatrix();
        }
    }

    EndMode3D();
}

void UIManager::DrawPanel(float x, float y, float w, float h) const {
    float r = VisualConfig::UI::PanelCornerRadius;
    // Background
    DrawRectangle(x + r, y, w - 2 * r, h, VisualConfig::UI::PanelBg);
    DrawRectangle(x, y + r, w, h - 2 * r, VisualConfig::UI::PanelBg);
    DrawRectangle(x, y, r, r, VisualConfig::UI::PanelBg);
    DrawRectangle(x + w - r, y, r, r, VisualConfig::UI::PanelBg);
    DrawRectangle(x, y + h - r, r, r, VisualConfig::UI::PanelBg);
    DrawRectangle(x + w - r, y + h - r, r, r, VisualConfig::UI::PanelBg);
    // Border
    DrawRectangleLinesEx({x, y, w, h}, 2.0f, VisualConfig::UI::PanelBorder);
}

void UIManager::DrawTitleShadow(const char* text, float x, float y,
                                float fontSize) const {
    // Drop shadow
    DrawText(text, (int)x + 2, (int)y + 2, (int)fontSize, {0, 0, 0, 160});
    // Pulsing glow color
    float pulse = 0.7f + 0.3f * std::sinf(m_titlePulse *
                     (6.283185f / VisualConfig::UI::TitlePulseSeconds));
    Color glow = VisualConfig::UI::TitleGlow;
    glow.a = (unsigned char)(255 * pulse);
    DrawText(text, (int)x, (int)y, (int)fontSize, glow);
}

bool UIManager::DrawButton(const char* label, float x, float y, float w,
                           float h, int index) {
    bool hovered = ButtonHovered(x, y, w, h);
    if (hovered) {
        m_buttonHoverAlpha[index] += 0.15f;
        if (m_buttonHoverAlpha[index] > 1.0f) m_buttonHoverAlpha[index] = 1.0f;
    } else {
        m_buttonHoverAlpha[index] -= 0.15f;
        if (m_buttonHoverAlpha[index] < 0.0f) m_buttonHoverAlpha[index] = 0.0f;
    }

    Color bg = hovered ? VisualConfig::UI::ButtonHover
                       : VisualConfig::UI::ButtonBg;
    Color fg = hovered ? VisualConfig::UI::ButtonTextHover
                       : VisualConfig::UI::ButtonText;
    DrawRectangle(x, y, w, h, bg);
    DrawRectangleLines(x, y, w, h, VisualConfig::UI::ButtonBorder);
    int textW = MeasureText(label, (int)VisualConfig::UI::ButtonFontSize);
    DrawText(label, (int)(x + (w - textW) * 0.5f),
             (int)(y + (h - VisualConfig::UI::ButtonFontSize) * 0.5f),
             (int)VisualConfig::UI::ButtonFontSize, fg);
    return hovered;
}

bool UIManager::ButtonHovered(float x, float y, float w, float h) const {
    Vector2 m = GetMousePosition();
    return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h;
}

void UIManager::DrawKeyHint(const char* keys, const char* desc, float x,
                            float y, float fontSize) const {
    DrawText(keys, (int)x, (int)y, (int)fontSize,
             VisualConfig::UI::TextDim);
    DrawText(desc, (int)(x + 160), (int)y, (int)fontSize,
             VisualConfig::UI::TextPrimary);
}

void UIManager::DrawMainMenu() {
    // Fade overlay during transitions
    if (m_fadeAlpha > 0.0f) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      {0, 0, 0, (unsigned char)(255 * m_fadeAlpha)});
    }

    // Dim overlay
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  VisualConfig::UI::DimOverlay);

    // Title with drop shadow + pulsing glow
    const char* title = "PARALLEL UNIVERSE ESCAPE";
    int titleW = MeasureText(title, (int)VisualConfig::UI::TitleFontSize);
    float tx = Config::WINDOW_WIDTH * 0.5f - titleW * 0.5f;
    float ty = Config::WINDOW_HEIGHT * 0.20f;
    DrawTitleShadow(title, tx, ty, VisualConfig::UI::TitleFontSize);

    const char* subtitle = "Escape the hunter across two universes";
    int subW = MeasureText(subtitle, (int)VisualConfig::UI::SubtitleFontSize);
    DrawText(subtitle,
             (int)(Config::WINDOW_WIDTH * 0.5f - subW * 0.5f),
             (int)(ty + VisualConfig::UI::TitleFontSize + 10),
             (int)VisualConfig::UI::SubtitleFontSize,
             VisualConfig::UI::TextDim);

    // Buttons
    float btnW = VisualConfig::UI::ButtonWidth;
    float btnH = VisualConfig::UI::ButtonHeight;
    float startY = Config::WINDOW_HEIGHT * 0.55f;  // matches UpdateMenuInput hit boxes
    float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;

    const char* labels[3] = {"PLAY", "CONTROLS", "QUIT"};
    for (int i = 0; i < 3; ++i) {
        float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
        DrawButton(labels[i], cx, by, btnW, btnH, i);
    }

    // Quality hint
    const char* qHint = "F2 = quality: ";
    DrawText(qHint, 10, Config::WINDOW_HEIGHT - 30, 18,
             VisualConfig::UI::TextDim);
}

void UIManager::DrawControls() {
    // Fade overlay during transitions
    if (m_fadeAlpha > 0.0f) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      {0, 0, 0, (unsigned char)(255 * m_fadeAlpha)});
    }

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  VisualConfig::UI::DimOverlay);

    float panelW = 640.0f;
    float panelH = 420.0f;
    float px = Config::WINDOW_WIDTH * 0.5f - panelW * 0.5f;
    float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
    DrawPanel(px, py, panelW, panelH);

    const char* title = "CONTROLS";
    int titleW = MeasureText(title, 40);
    DrawTitleShadow(title, px + panelW * 0.5f - titleW * 0.5f, py + 20, 40);

    struct KeyHint { const char* keys; const char* desc; };
    KeyHint hints[] = {
        {"W / S", "Accelerate / brake"},
        {"A / D", "Change lane"},
        {"PORTAL", "Drive through to travel universes"},
        {"F2", "Cycle visual quality (LOW/MED/HIGH)"},
        {"F4", "Toggle lighting (legacy)"},
        {"P", "Pause"},
        {"R", "Restart run"},
        {"ESC", "Pause / back / close"},
    };
    float y = py + 100.0f;
    for (auto& h : hints) {
        DrawKeyHint(h.keys, h.desc, px + 40, y, 22);
        y += 34.0f;
    }

    // BACK button
    float btnW = VisualConfig::UI::ButtonWidth;
    float btnH = VisualConfig::UI::ButtonHeight;
    float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;
    float by = py + panelH - btnH - 30.0f;
    DrawButton("BACK", cx, by, btnW, btnH, 3);
}

void UIManager::DrawPause() {
    // Fade overlay during transitions
    if (m_fadeAlpha > 0.0f) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      {0, 0, 0, (unsigned char)(255 * m_fadeAlpha)});
    }

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  VisualConfig::UI::DimOverlay);

    float panelW = 520.0f;
    float panelH = 300.0f;
    float px = Config::WINDOW_WIDTH * 0.5f - panelW * 0.5f;
    float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
    DrawPanel(px, py, panelW, panelH);

    const char* title = "PAUSED";
    int titleW = MeasureText(title, 40);
    DrawTitleShadow(title, px + panelW * 0.5f - titleW * 0.5f, py + 25, 40);

    float btnW = VisualConfig::UI::ButtonWidth;
    float btnH = VisualConfig::UI::ButtonHeight;
    float startY = py + 110.0f;
    float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;
    const char* labels[3] = {"RESUME", "RESTART", "MAIN MENU"};
    for (int i = 0; i < 3; ++i) {
        float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
        DrawButton(labels[i], cx, by, btnW, btnH, i);
    }
}

void UIManager::DrawGameOver(float score, float distance,
                             Config::Universe universe) {
    // Fade overlay during transitions
    if (m_fadeAlpha > 0.0f) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                      {0, 0, 0, (unsigned char)(255 * m_fadeAlpha)});
    }

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(),
                  VisualConfig::UI::DimOverlay);

    float panelW = 560.0f;
    float panelH = 360.0f;
    float px = Config::WINDOW_WIDTH * 0.5f - panelW * 0.5f;
    float py = Config::WINDOW_HEIGHT * 0.5f - panelH * 0.5f;
    DrawPanel(px, py, panelW, panelH);

    const char* title =
        (universe == Config::Universe::ONE) ? "CAUGHT! GAME OVER"
                                            : "DESTROYED! GAME OVER";
    int titleW = MeasureText(title, 40);
    Color msgColour = (universe == Config::Universe::TWO)
                          ? Config::CaughtColour(Config::Universe::TWO)
                          : VisualConfig::UI::TextPrimary;
    DrawText(title, (int)(px + panelW * 0.5f - titleW * 0.5f),
             (int)(py + 20), 40, msgColour);

    // Score / distance / best / universe
    float y = py + 90.0f;
    auto line = [&](const char* label, const char* value) {
        DrawText(label, (int)(px + 40), (int)y, 22, VisualConfig::UI::TextDim);
        int vw = MeasureText(value, 22);
        DrawText(value, (int)(px + panelW - 40 - vw), (int)y, 22,
                 VisualConfig::UI::TextPrimary);
        y += 32.0f;
    };
    char scoreBuf[32];
    snprintf(scoreBuf, sizeof(scoreBuf), "%d", (int)score);
    line("SCORE", scoreBuf);
    char distBuf[32];
    snprintf(distBuf, sizeof(distBuf), "%d m", (int)distance);
    line("DISTANCE", distBuf);
    char bestBuf[32];
    snprintf(bestBuf, sizeof(bestBuf), "%d", (int)m_bestScore);
    line("BEST (SESSION)", bestBuf);
    line("UNIVERSE",
         (universe == Config::Universe::ONE) ? "1" : "2");

    // Buttons
    float btnW = VisualConfig::UI::ButtonWidth;
    float btnH = VisualConfig::UI::ButtonHeight;
    float startY = py + 200.0f;
    float cx = Config::WINDOW_WIDTH * 0.5f - btnW * 0.5f;
    const char* labels[2] = {"RETRY", "MAIN MENU"};
    for (int i = 0; i < 2; ++i) {
        float by = startY + i * (btnH + VisualConfig::UI::ButtonGap);
        DrawButton(labels[i], cx, by, btnW, btnH, i);
    }
}

void UIManager::DrawHud(Config::Universe universe, Car& prey, Car& hunter,
                        KeySystem& keySystem, UniverseManager& universeManager,
                        WeaponSystem& weaponSystem, FollowLimiter& followLimiter,
                        float score, float distanceTravelled, float survivalTime,
                        float lockedMessageTimer, bool gameOver) {
    // FPS (top-left stays)
    DrawText(("FPS: " + std::to_string(GetFPS())).c_str(), 10, 10, 20,
             VisualConfig::UI::TextPrimary);

    // Universe (top-left stays)
    DrawText(("Universe: " +
              std::string(universe == Config::Universe::ONE ? "1" : "2"))
                 .c_str(),
             10, 35, 20, VisualConfig::UI::TextPrimary);

    // Lane (top-left stays)
    DrawText(("Lane: " + std::to_string(prey.GetCurrentLane() + 1)).c_str(),
             10, 85, 20, VisualConfig::UI::TextPrimary);

    // HP (top-left stays)
    DrawText(("HP: " + std::to_string(prey.GetHP()) + "/" +
              std::to_string(Config::PREY_MAX_HP))
                 .c_str(),
             10, 110, 20, VisualConfig::UI::TextPrimary);

    // Last HP warning: pulsing red text when down to final hit
    if (prey.GetHP() <= 1 && prey.GetHP() > 0) {
        float pulse = 0.5f + 0.5f * std::sinf(GetTime() * 6.0f);
        unsigned char alpha = static_cast<unsigned char>(200 * pulse);
        DrawText("LAST HP!", 10, 135, 24,
                 {255, static_cast<unsigned char>(50 * pulse),
                      static_cast<unsigned char>(50 * pulse), alpha});
    }

    // ---- Speedometer: top-right, dashboard style ----
    float kmh = prey.GetSpeed() * 3.6f;
    std::string speedText = std::to_string(static_cast<int>(kmh)) + " km/h";
    int speedFontSize = 40;
    int speedW = MeasureText(speedText.c_str(), speedFontSize);
    int speedX = Config::WINDOW_WIDTH - speedW - 20;
    int speedY = 20;
    // Dashboard panel behind the number
    DrawRectangle(speedX - 12, speedY - 8, speedW + 24, speedFontSize + 16,
                  {20, 20, 30, 200});
    DrawRectangleLines(speedX - 12, speedY - 8, speedW + 24,
                       speedFontSize + 16, {120, 120, 160, 255});
    // Speed number (larger, brighter)
    DrawText(speedText.c_str(), speedX, speedY, speedFontSize,
             Color{255, 255, 255, 240});

    // Hunter gap with direction arrow (moved down below HP)
    float rawGap = hunter.GetPosition().z - prey.GetPosition().z;
    Color gapColour = (followLimiter.IsBlocked() &&
                       universe == Config::Universe::TWO)
                          ? MAROON
                          : VisualConfig::UI::TextPrimary;
    std::string gapText;
    if (universe == Config::Universe::TWO) {
        // Hunter is ahead when rawGap < 0 (closer to road end / -Z)
        gapText = (rawGap < 0.0f ? "v " : "^ ") +
                  std::string("Hunter ahead: ") +
                  std::to_string(static_cast<int>(-rawGap)) + " u";
    } else {
        // Hunter is behind when rawGap > 0
        gapText = (rawGap > 0.0f ? "^ " : "v ") +
                  std::string("Hunter behind: ") +
                  std::to_string(static_cast<int>(rawGap)) + " u";
    }
    DrawText(gapText.c_str(), 10, 135, 20, gapColour);

    // Follow limiter indicator
    if (universe == Config::Universe::TWO && followLimiter.IsBlocked()) {
        DrawText("LIMITED - matching hunter speed", 10, 160, 20, MAROON);
    }

    // Key status
    std::string keyStatus;
    if (keySystem.IsUnlocked()) {
        keyStatus = "KEY: COLLECTED";
    } else if (keySystem.IsKeyActive()) {
        keyStatus = "KEY: ACTIVE";
    } else {
        keyStatus = "KEY: LOCKED";
    }
    DrawText(keyStatus.c_str(), 10, 185, 20, VisualConfig::UI::TextPrimary);

    // Key distance
    if (keySystem.IsKeyActive()) {
        float keyDist = keySystem.GetKeyPosition().z - prey.GetPosition().z;
        if (keyDist < 0.0f) keyDist = 0.0f;
        DrawText(("KEY " + std::to_string(static_cast<int>(keyDist)) + " m")
                     .c_str(),
                 10, 210, 20, VisualConfig::UI::TextPrimary);
    }

    // Portal status / distance (shown after key collected)
    if (keySystem.IsUnlocked() && keySystem.IsPortalActive()) {
        float portalDist = keySystem.GetPortalPosition().z -
                           prey.GetPosition().z;
        if (portalDist < 0.0f) portalDist = 0.0f;
        DrawText(("PORTAL " + std::to_string(static_cast<int>(portalDist)) +
                  " m").c_str(),
                 10, 235, 20, {0, 255, 255, 255});
    }

    // Fire rate (Universe 2)
    if (universe == Config::Universe::TWO) {
        float fireRate = weaponSystem.GetFireRate();
        DrawText(("FIRE RATE: " +
                  std::to_string(static_cast<int>(fireRate * 10.0f) / 10.0f) +
                  " shots/s")
                     .c_str(),
                 10, 235, 20, VisualConfig::UI::TextPrimary);
    }

    // Switch status
    if (universeManager.IsTransitioning()) {
        DrawText("SWITCHING...", 10, 260, 20, MAROON);
    } else if (!keySystem.IsUnlocked()) {
        DrawText("SWITCH: LOCKED (find key)", 10, 260, 20,
                 VisualConfig::UI::TextPrimary);
    } else {
        float cd = universeManager.GetSwitchCooldownRemaining();
        if (cd > 0.0f) {
            DrawText(("SWITCH IN " +
                      std::to_string(static_cast<int>(cd + 0.5f)) + "s")
                         .c_str(),
                     10, 260, 20, VisualConfig::UI::TextPrimary);
        } else if (keySystem.IsPortalActive()) {
            DrawText("PORTAL AHEAD - DRIVE THROUGH TO SWITCH", 10, 260, 20,
                     VisualConfig::UI::TextPrimary);
        } else {
            DrawText("PORTAL COMING SOON", 10, 260, 20,
                     VisualConfig::UI::TextPrimary);
        }
    }

    // Collect banner
    if (keySystem.GetCollectBannerRemaining() > 0.0f) {
        DrawText("KEY COLLECTED - DRIVE THROUGH PORTAL TO TRAVEL UNIVERSES",
                 Config::WINDOW_WIDTH / 2 - 240,
                 Config::WINDOW_HEIGHT / 2 - 40, 20, {255, 215, 0, 255});
    }

    // Locked message
    if (lockedMessageTimer > 0.0f) {
        DrawText("LOCKED - find the key", Config::WINDOW_WIDTH / 2 - 120,
                 Config::WINDOW_HEIGHT / 2, 20, MAROON);
    }

    // Survival time (Universe 2)
    if (universe == Config::Universe::TWO) {
        int survSec = static_cast<int>(survivalTime);
        int survMin = survSec / 60;
        survSec %= 60;
        DrawText(("SURVIVAL: " + std::to_string(survMin) + ":" +
                  (survSec < 10 ? "0" : "") + std::to_string(survSec))
                     .c_str(),
                 10, 285, 20, VisualConfig::UI::TextPrimary);
    }

    if (!gameOver) {
        DrawText("W/S = accel/brake  A/D = lane  Drive through PORTAL = switch  P = pause  ESC = close",
                 10, Config::WINDOW_HEIGHT - 30, 18,
                 VisualConfig::UI::TextDim);
    }

    DrawText(("Score: " + std::to_string(static_cast<int>(score))).c_str(),
             10, Config::WINDOW_HEIGHT - 60, 20, VisualConfig::UI::TextPrimary);
}
