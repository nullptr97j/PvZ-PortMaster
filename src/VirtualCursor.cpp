#include "VirtualCursor.h"
#include "../LawnApp.h"
#include "./Lawn/Board.h"
#include "graphics/Graphics.h"
#include "widget/WidgetManager.h"
#include "./Lawn/CursorObject.h"
#include "./Lawn/Cutscene.h"
#include "imagelib/ImageLib.h"
#include <algorithm>
#include <iostream>

#include "assets/cursor.h"
#include "assets/selector.h"
#include "assets/controller_icon.h"

namespace Sexy {
    Image* IMAGE_CURSOR = nullptr;
    Image* IMAGE_SELECTOR_CORNER = nullptr;
    Image* IMAGE_CONTROLLER_ICON = nullptr;
}

void InjectControllerImages(LawnApp* theApp) {
    ImageLib::RegisterMemoryImage("cursor", __assets_cursor_png, __assets_cursor_png_len);
    theApp->InjectImageDescriptor("Init", "CURSOR", "cursor");

    ImageLib::RegisterMemoryImage("selector_corner", __assets_selector_png, __assets_selector_png_len);
    theApp->InjectImageDescriptor("Init", "SELECTOR_CORNER", "selector_corner");

    ImageLib::RegisterMemoryImage("controller_icon", __assets_controller_icon_png, __assets_controller_icon_png_len);
    theApp->InjectImageDescriptor("Init", "CONTROLLER_ICON", "controller_icon");
}

VirtualCursor::VirtualCursor(LawnApp* theApp) : Widget()
{
    mApp = theApp;
    mX = 400.0f;
    mY = 300.0f;
    mWidth = 16;
    mHeight = 16;
    mVisible = false;
    mDirty = true;
    mDoFinger = false;
    mClip = false;
}

void VirtualCursor::SetVelocity(float vx, float vy)
{
    mVX = vx;
    mVY = vy;
}

void VirtualCursor::Enable()
{
    mEnabled = true;
    mVisible = true;
    MarkDirty();

    if (mApp->mIsPortmaster) {
        SDL_HideCursor(); // SDL3 CHANGE: Replaces SDL_ShowCursor(SDL_DISABLE)
    }
}

void VirtualCursor::Disable()
{
    mEnabled = false;
    mVisible = false;
    MarkDirty();

    if (mApp->mIsPortmaster) {
        SDL_ShowCursor(); // SDL3 CHANGE: Replaces SDL_ShowCursor(SDL_ENABLE)
    }
}

void VirtualCursor::Update()
{
    Widget::Update();
    if (!mEnabled) return;
    
    float SPEED = 400.0f;
    float dt = 1.0f / 60.0f;

    Board* board = mApp->mBoard;
    bool showLawnCursor = !mApp->mInShop &&
                    board &&  
                    mApp->mGameScene == GameScenes::SCENE_PLAYING && 
                    mApp->mDialogList.size() == 0 &&
                    !board->mPaused;

    if (board && board->mCutScene->IsInShovelTutorial()) {
        showLawnCursor = true;
    }

    bool inLawn = mApp->mGameMode != GAMEMODE_TREE_OF_WISDOM &&
        mApp->mGameMode != GAMEMODE_CHALLENGE_ZOMBIQUARIUM;

    bool inGameplay = inLawn && showLawnCursor;

    if (!showLawnCursor) SPEED *= 0.8f;
    if (gFastMo) SPEED *= 0.5f;

    SPEED *= mApp->mControllerSensitivity;

    mVX = mApp->mJoyX * SPEED;
    mVY = mApp->mJoyY * SPEED;

    bool isSmoothZenGarden = (mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN && 
                              board && board->mBackground != BACKGROUND_GREENHOUSE);

    if (inGameplay && !isSmoothZenGarden && !mApp->mForceSmoothDPadOnLawn) 
    {
        constexpr float DPAD_SMOOTH_DELAY = 0.25f;

        bool dpadXJustPressed = (mApp->mDPadX != 0.0f && mLastDPadX == 0.0f);
        bool dpadYJustPressed = (mApp->mDPadY != 0.0f && mLastDPadY == 0.0f);

        // Initial tap: start or extend a persistent tile snap.
        // This does NOT teleport mX/mY. It only changes the target tile.
        if (dpadXJustPressed || dpadYJustPressed)
        {
            if (!mDPadTileSnapActive)
            {
                mDPadTileSnapTargetX = mGridX;
                mDPadTileSnapTargetY = mGridY;
                mDPadTileSnapActive = true;
            }

            if (dpadXJustPressed)
            {
                mDPadTileSnapTargetX = std::clamp(
                    mDPadTileSnapTargetX + static_cast<int>(mApp->mDPadX),
                    0,
                    MAX_GRID_SIZE_X - 1
                );
            }

            if (dpadYJustPressed)
            {
                mDPadTileSnapTargetY = std::clamp(
                    mDPadTileSnapTargetY + static_cast<int>(mApp->mDPadY),
                    0,
                    board->mGridSizeY - 1
                );
            }

            mDPadSnapping = true;
        }

        // X axis hold behavior.
        if (mApp->mDPadX != 0.0f)
        {
            if (dpadXJustPressed)
            {
                mDPadHoldTimerX = 0.0f;
            }
            else
            {
                mDPadHoldTimerX += dt;

                // After holding for 0.25s, abandon tile-snapping and move like joystick.
                if (mDPadHoldTimerX >= DPAD_SMOOTH_DELAY)
                {
                    mDPadTileSnapActive = false;
                    mVX += mApp->mDPadX * SPEED;
                }
            }
        }
        else
        {
            mDPadHoldTimerX = 0.0f;
        }

        // Y axis hold behavior.
        if (mApp->mDPadY != 0.0f)
        {
            if (dpadYJustPressed)
            {
                mDPadHoldTimerY = 0.0f;
            }
            else
            {
                mDPadHoldTimerY += dt;

                if (mDPadHoldTimerY >= DPAD_SMOOTH_DELAY)
                {
                    mDPadTileSnapActive = false;
                    mVY += mApp->mDPadY * SPEED;
                }
            }
        }
        else
        {
            mDPadHoldTimerY = 0.0f;
        }

        mLastDPadX = mApp->mDPadX;
        mLastDPadY = mApp->mDPadY;
    } 
    else 
    {
        // Existing smooth logic for Zen Garden or when smooth D-pad is forced ON
        if (mVX == 0.0f) mVX = mApp->mDPadX * SPEED;
        if (mVY == 0.0f) mVY = mApp->mDPadY * SPEED;

        mDPadHoldTimerX = 0.0f;
        mDPadHoldTimerY = 0.0f;
        mLastDPadX = mApp->mDPadX;
        mLastDPadY = mApp->mDPadY;
        mDPadTileSnapActive = false;
    }

    mX += mVX * dt;
    mY += mVY * dt;
    
    mX = std::clamp(mX, 0.0f, (float)mApp->mWidth);
    mY = std::clamp(mY, 0.0f, (float)mApp->mHeight);
    
    if (inGameplay)
        UpdateLawnMovement();
    else
        UpdateFreeMovement();

    bool oldHasGoldWaterCan = mHasGoldWaterCan;
    mHasGoldWaterCan = !mApp->mInShop && board && board->mCursorObject->mCursorType == CURSOR_TYPE_WATERING_CAN && mApp->mPlayerInfo->mPurchases[StoreItem::STORE_ITEM_GOLD_WATERINGCAN];

    if (mIsMoving || mDPadSnapping || mDPadTileSnapActive || oldHasGoldWaterCan != mHasGoldWaterCan) {
        UpdatePos();
        mDPadSnapping = false;
    }
    MarkDirty();

    mCanClick = !mOnLawn;
    mVisible = mCanClick;

    unsigned char clickkey = KEYCODE_PAD_A;
    switch (mApp->mGameMode) {
        case GAMEMODE_CHALLENGE_ZOMBIQUARIUM:
            if (showLawnCursor) clickkey = KEYCODE_PAD_X;
        break;
        case GAMEMODE_CHALLENGE_BEGHOULED:
        case GAMEMODE_CHALLENGE_BEGHOULED_TWIST:
            if (showLawnCursor) clickkey = KEYCODE_PAD_X;
            mCanClick = true;
        break;
        default:
        break;
    }

    if (mApp->mWidgetManager->mKeyDown[clickkey])  {
        if (!mIsDown) {
            MouseDown();
        }
    }
    else if (mIsDown) {
        MouseUp();
    }
}

void VirtualCursor::GetPos(int& px, int& py) {
    px = (int)mX, py = (int)mY;
    if (mHasGoldWaterCan) {
        px += 35;
        py += 40;
    }
}

void VirtualCursor::UpdatePos() {
    int px, py;
    GetPos(px, py);
    // Note: Ensure VirtualMouseMove exists in your target WidgetManager, 
    // or fallback to mApp->mWidgetManager->MouseMoved(px, py, 0);
    mApp->mWidgetManager->VirtualMouseMove(px, py);
}

static void FakeMouseClick(int px, int py, bool isDown) {
    SDL_Event event{}; // Modern C++ zero-initialization
    
    // SDL3 CHANGE: The event type inherently defines the state. No 'state' field needed!
    if (isDown) {
        event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    } else {
        event.type = SDL_EVENT_MOUSE_BUTTON_UP;
    }
    
    event.button.button = SDL_BUTTON_LEFT;
    
    // SDL3 CHANGE: Mouse coordinates are now float
    event.button.x = static_cast<float>(px);
    event.button.y = static_cast<float>(py);
    
    // SDL3 CHANGE: 'which' is now Uint32 (mouse instance ID). 0 is fine for virtual.
    event.button.which = VIRTUAL_CURSOR_ID; 

    SDL_PushEvent(&event);
}

void FakeMouseDown(int px, int py) {
    FakeMouseClick(px, py, true);
}

void FakeMouseUp(int px, int py) {
    FakeMouseClick(px, py, false);
}

void VirtualCursor::MouseDown() {
    if (!mCanClick) return;
    int px, py;
    GetPos(px, py);
    FakeMouseDown(px, py);
    mIsDown = true;
}

void VirtualCursor::MouseUp() {
    if (!mCanClick) return;
    int px, py;
    GetPos(px, py);
    FakeMouseUp(px, py);
    mIsDown = false;
}

void VirtualCursor::UpdateFreeMovement()
{
    mOnLawn = false;
    if (mVX != 0.0f || mVY != 0.0f) {
        mIsMoving = true;
    }
}

void VirtualCursor::UpdateLawnMovement()
{
    Board* board = mApp->mBoard;
    int cellW = board->mCellW;
    int cellH = board->mCellH;
    int gridSizeY = board->mGridSizeY;

    float lawnLeft   = board->mX + LAWN_XMIN;
    float lawnTop    = board->mY + LAWN_YMIN;
    float lawnRight  = lawnLeft + MAX_GRID_SIZE_X * cellW;
    float lawnBottom = lawnTop + gridSizeY * cellH;
    
    mX = std::clamp(mX, lawnLeft, lawnRight);
    mY = std::clamp(mY, lawnTop, lawnBottom);
    
    mOnLawn = true;
    float dt = 1.0f / 60.0f;
    bool isZenGarden = mApp->mGameMode == GAMEMODE_CHALLENGE_ZEN_GARDEN;

    if (mVX != 0.0f || mVY != 0.0f)
    {
        // Joystick / smooth-held D-pad movement takes over.
        mDPadTileSnapActive = false;

        mIsMoving = true;
        mStillTimer = 0;

        int mathTx = (int)((mX - lawnLeft) / cellW);
        int mathTy = (int)((mY - lawnTop) / cellH);
        mGridX = std::clamp(mathTx, 0, MAX_GRID_SIZE_X - 1);
        mGridY = std::clamp(mathTy, 0, gridSizeY - 1);
    }
    else
    {
        mStillTimer++;
        mIsMoving = (mStillTimer < 15) || mDPadTileSnapActive;
        
        if (mDPadTileSnapActive)
        {
            // Keep the tap target alive until we actually land on it.
            mGridX = std::clamp(mDPadTileSnapTargetX, 0, MAX_GRID_SIZE_X - 1);
            mGridY = std::clamp(mDPadTileSnapTargetY, 0, gridSizeY - 1);
        }
        else if (!isZenGarden)
        {
            int boardPixelX = (int)mX - board->mX;
            int boardPixelY = (int)mY - board->mY;
            mGridX = std::clamp(board->PixelToGridX(boardPixelX, boardPixelY), 0, MAX_GRID_SIZE_X - 1);
            mGridY = std::clamp(board->PixelToGridY(boardPixelX, boardPixelY), 0, gridSizeY - 1);
        }
        else
        {
            int ourCurrentGridX = std::clamp((int)((mX - lawnLeft) / cellW), 0, MAX_GRID_SIZE_X - 1);
            int ourCurrentGridY = std::clamp((int)((mY - lawnTop) / cellH), 0, gridSizeY - 1);

            int bestBoardGridX = mGridX;
            int bestBoardGridY = mGridY;
            float shortestDistanceSq = 999999.0f;

            for (int nx = ourCurrentGridX - 1; nx <= ourCurrentGridX + 1; ++nx)
            {
                for (int ny = ourCurrentGridY - 1; ny <= ourCurrentGridY + 1; ++ny)
                {
                    int checkOurX = std::clamp(nx, 0, MAX_GRID_SIZE_X - 1);
                    int checkOurY = std::clamp(ny, 0, gridSizeY - 1);

                    float ourCellCenterX = lawnLeft + (checkOurX * cellW) + (cellW / 2.0f);
                    float ourCellCenterY = lawnTop  + (checkOurY * cellH) + (cellH / 2.0f);

                    int boardPixelX = (int)ourCellCenterX - board->mX;
                    int boardPixelY = (int)ourCellCenterY - board->mY;

                    int popcapTileX = std::clamp(board->PixelToGridX(boardPixelX, boardPixelY), 0, MAX_GRID_SIZE_X - 1);
                    int popcapTileY = std::clamp(board->PixelToGridY(boardPixelX, boardPixelY), 0, gridSizeY - 1);

                    float popcapTileCenterX = board->mX + board->GridToPixelX(popcapTileX, popcapTileY) + cellW / 2.0f;
                    float popcapTileCenterY = board->mY + board->GridToPixelY(popcapTileX, popcapTileY) + cellH / 2.0f;

                    float dx = mX - popcapTileCenterX;
                    float dy = mY - popcapTileCenterY;
                    float distSq = (dx * dx) + (dy * dy);

                    if (distSq < shortestDistanceSq)
                    {
                        shortestDistanceSq = distSq;
                        bestBoardGridX = popcapTileX;
                        bestBoardGridY = popcapTileY;
                    }
                }
            }
            mGridX = bestBoardGridX;
            mGridY = bestBoardGridY;
        }

        float snapX = board->mX + board->GridToPixelX(mGridX, mGridY) + cellW / 2.0f;
        float snapY = board->mY + board->GridToPixelY(mGridX, mGridY) + cellH / 2.0f;
        
        mX += (snapX - mX) * 15.0f * dt;
        mY += (snapY - mY) * 15.0f * dt;

        if (mDPadTileSnapActive)
        {
            float dx = snapX - mX;
            float dy = snapY - mY;

            // Close enough: commit exactly to the tile center.
            if (dx * dx + dy * dy < 0.25f)
            {
                mX = snapX;
                mY = snapY;
                mGridX = mDPadTileSnapTargetX;
                mGridY = mDPadTileSnapTargetY;
                mDPadTileSnapActive = false;
                mDPadSnapping = true;
                mStillTimer = 0;
            }
        }
    }
}

void VirtualCursor::Draw(Graphics* g)
{
    if (!mEnabled) return;
    DeferOverlay(0x7FFFFFFF);
    if (mOnLawn) DrawLawnCursor(g);
    else DrawFreeCursor(g);
}

void VirtualCursor::DrawOverlay(Graphics* g)
{
    if (!mEnabled) return;
    if (mOnLawn) DrawLawnCursor(g);
    else DrawFreeCursor(g);
}

void DrawTileSelector(Sexy::Graphics* g, int x, int y, int w, int h, float scale) 
{
    Sexy::Image* corner = Sexy::IMAGE_SELECTOR_CORNER;
    if (!corner) return;

    int cw = corner->GetWidth();
    int ch = corner->GetHeight();
    Sexy::Rect srcRect(0, 0, cw, ch);

    int scw = (int)(cw * scale);
    int sch = (int)(ch * scale);

    if (scw <= 0 || sch <= 0) return;

    Sexy::Rect destTopLeft(x, y, scw, sch);
    g->DrawImageMirror(corner, destTopLeft, srcRect, false);

    Sexy::Rect destTopRight(x + w - scw, y, scw, sch);
    g->DrawImageMirror(corner, destTopRight, srcRect, true);

    Sexy::Rect destBottomLeft(x, y + h, scw, -sch);
    g->DrawImageMirror(corner, destBottomLeft, srcRect, false);

    Sexy::Rect destBottomRight(x + w - scw, y + h, scw, -sch);
    g->DrawImageMirror(corner, destBottomRight, srcRect, true);
}

void VirtualCursor::DrawLawnCursor(Graphics * g) {
    Board* board = mApp->mBoard;
    int cellW = board->mCellW;
    int cellH = board->mCellH;
    int px = (int)mX - cellW/2;
    int py = (int)mY - cellH/2;
    DrawTileSelector(g, px, py, cellW, cellH);
}

void VirtualCursor::DrawFreeCursor(Graphics* g)
{
    if (!Sexy::IMAGE_CURSOR) {
        return;
    }
    int cx = (int)mX, cy = (int)mY;
    
    g->DrawImage(Sexy::IMAGE_CURSOR, cx, cy);
}