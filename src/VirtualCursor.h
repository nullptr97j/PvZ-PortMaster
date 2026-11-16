#pragma once
#include "widget/Widget.h"
#include "misc/KeyCodes.h"

const uint32_t VIRTUAL_CURSOR_ID = 0xDEADC0DE;

namespace Sexy {
class Graphics;
}
class LawnApp;
class Board;

class LawnApp;

class VirtualCursor: public Sexy::Widget
{
public:
    LawnApp* mApp;
    
    float mX = 400.0f, mY = 300.0f;
    float mVX = 0.0f, mVY = 0.0f;

    float mWidth = 64.0;
    float mHeight = 64.0;
    bool mEnabled = false;
    bool mIsDown = false;
    bool mHasGoldWaterCan = false;
    
    bool mOnLawn = false;
    bool mIsMoving = false;
    bool mCanClick = false;

    int mGridX = 0, mGridY = 0;
    int mStillTimer = 0;

    bool mDPadSnapping = false;
    float mLastDPadX = 0.0f;
    float mLastDPadY = 0.0f;
    
    float mDPadHoldTimerX = 0.0f;
    float mDPadHoldTimerY = 0.0f;
    
    // Persistent one-tile D-pad snap target.
    // This stays active until the cursor actually reaches the tile.
    bool mDPadTileSnapActive = false;
    int  mDPadTileSnapTargetX = 0;
    int  mDPadTileSnapTargetY = 0;

public:
    VirtualCursor(LawnApp* theApp);
    
    void SetVelocity(float vx, float vy);
    void Enable();
    void Disable();
    
    void Update() override;
    void Draw(Sexy::Graphics* g) override;
    void DrawOverlay(Sexy::Graphics* g) override;
    void UpdatePos();

    void MouseDown();
    void MouseUp();
    
    void GetPos(int& x, int& y);
    
private:
    void UpdateFreeMovement();
    void UpdateLawnMovement();
    void DrawLawnCursor(Sexy::Graphics* g);
    void DrawFreeCursor(Sexy::Graphics* g);

    bool WantsFocus() override { return mEnabled; }
};

void InjectControllerImages(LawnApp* theApp);
void DrawTileSelector(Sexy::Graphics* g, int x, int y, int w, int h, float scale = 1.0f);

void FakeMouseDown(int px, int py);
void FakeMouseUp(int px, int py);