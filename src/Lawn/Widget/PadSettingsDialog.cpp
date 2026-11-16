#include "PadSettingsDialog.h"
#include "GameButton.h"
#include "../LawnCommon.h"
#include "../../LawnApp.h"
#include "../../Resources.h"
#include "../../ConstEnums.h"
#include "PvzpLib/PvzpCommon.h" // Upstream header for PvzpDrawString
#include "../Lawn/Board.h"

using namespace Sexy;

PadSettingsDialog::PadSettingsDialog(LawnApp* theApp) : 
    Dialog(nullptr, nullptr, Dialogs::DIALOG_PAD_SETTINGS, true, "Controller Settings", "", "", Dialog::BUTTONS_NONE)
{
    mApp = theApp;
    
    // 1. Create the Large Bottom Confirmation Button
    mBackToOptionsButton = MakeNewButton(
		Dialog::ID_OK,
		this,
		"[DIALOG_BUTTON_OK]",
		nullptr,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON0,
		IMAGE_OPTIONS_BACKTOGAMEBUTTON2
	);
	mBackToOptionsButton->mTranslateX = 0;
	mBackToOptionsButton->mTranslateY = 0;
	mBackToOptionsButton->mTextOffsetX = -2;
	mBackToOptionsButton->mTextOffsetY = -5;
	mBackToOptionsButton->mTextDownOffsetX = 0;
	mBackToOptionsButton->mTextDownOffsetY = 1;
	mBackToOptionsButton->SetFont(FONT_DWARVENTODCRAFT36GREENINSET);
	mBackToOptionsButton->SetLabelColor(Color::White);
	mBackToOptionsButton->SetLabelHiliteColor(Color::White);
	mBackToOptionsButton->mHiliteFont = FONT_DWARVENTODCRAFT36BRIGHTGREENINSET;

    // 2. Create the Stone Reset Button
    mResetButton = MakeButton(PadSettingsDialog::PadSettingsDialog_Reset, this, "DEFAULTS");
    
    // 3. Create the Sensitivity Slider Component
    mSensSlider = std::make_unique<Slider>(IMAGE_OPTIONS_SLIDERSLOT, IMAGE_OPTIONS_SLIDERKNOB2, PadSettingsDialog::PadSettingsDialog_Sensitivity, this);
    double normalizedSens = (mApp->mControllerSensitivity - 0.5f) / 1.5f;
    mSensSlider->SetValue(std::max(0.0, std::min(1.0, normalizedSens)));

    // 4. Create the Boolean Checkbox Option Components
    // 'this' now safely converts to CheckboxListener* and SliderListener*
    mSmoothDpadCheckbox = MakeNewCheckbox(PadSettingsDialog::PadSettingsDialog_SmoothDpad, this, mApp->mForceSmoothDPadOnLawn);
    mL3SafetyCheckbox = MakeNewCheckbox(PadSettingsDialog::PadSettingsDialog_FastModeKeybind, this, mApp->mFastForwardKeybind);
}

PadSettingsDialog::~PadSettingsDialog()
{
    // std::unique_ptr automatically cleans up. No manual delete needed!
}

int PadSettingsDialog::GetPreferredHeight(int theWidth)
{
    (void)theWidth;
    return IMAGE_OPTIONS_MENUBACK->mWidth;
}

void PadSettingsDialog::AddedToManager(Sexy::WidgetManager* theWidgetManager)
{
    Dialog::AddedToManager(theWidgetManager);
    AddWidget(mSensSlider.get());
    AddWidget(mSmoothDpadCheckbox.get());
    AddWidget(mL3SafetyCheckbox.get());
    AddWidget(mResetButton.get());
    AddWidget(mBackToOptionsButton.get());
}

void PadSettingsDialog::RemovedFromManager(Sexy::WidgetManager* theWidgetManager)
{
    Dialog::RemovedFromManager(theWidgetManager);
    RemoveWidget(mSensSlider.get());
    RemoveWidget(mSmoothDpadCheckbox.get());
    RemoveWidget(mL3SafetyCheckbox.get());
    RemoveWidget(mResetButton.get());
    RemoveWidget(mBackToOptionsButton.get());
}

void PadSettingsDialog::Resize(int theX, int theY, int theWidth, int theHeight)
{
    Dialog::Resize(theX, theY, theWidth, theHeight);
    
    mSensSlider->Resize(199, 116, 135, 40);
    mSmoothDpadCheckbox->Resize(283, 165, 46, 45);
    mL3SafetyCheckbox->Resize(284, 210, 46, 45);

    mResetButton->Resize(107, 315, 209, 46);
    mBackToOptionsButton->Resize(30, 381, mBackToOptionsButton->mWidth, mBackToOptionsButton->mHeight);
}

void PadSettingsDialog::Draw(Sexy::Graphics* g)
{
    g->DrawImage(IMAGE_OPTIONS_MENUBACK, 0, 0);

    Sexy::Color aTextColor(107, 109, 145);
    int aSliderLabelsX = mApp->GetInteger("OPTION_DLG_SLIDER_LABELS_OFFSET_X", 186);
    int aCheckboxLabelsX = mApp->GetInteger("OPTION_DLG_CHECKBOX_LABELS_OFFSET_X", 274);

    // Reverted to upstream's PvzpDrawString
    PvzpDrawString(g, "Sensitivity", aSliderLabelsX, 140, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
    PvzpDrawString(g, "Smooth D-Pad", aCheckboxLabelsX, 187, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
    PvzpDrawString(g, "L3 Fast Mode", aCheckboxLabelsX, 233, FONT_DWARVENTODCRAFT18, aTextColor, DrawStringJustification::DS_ALIGN_RIGHT);
}

void PadSettingsDialog::SliderVal(int theId, double theVal)
{
    if (theId == PadSettingsDialog::PadSettingsDialog_Sensitivity)
    {
        mApp->mControllerSensitivity = 0.5f + static_cast<float>(theVal) * 1.5f;
    }
}

void PadSettingsDialog::CheckboxChecked(int theId, bool checked)
{
    switch (theId)
    {
    case PadSettingsDialog::PadSettingsDialog_SmoothDpad:
        mApp->mForceSmoothDPadOnLawn = checked;
        mApp->PlaySample(SOUND_BUTTONCLICK);
        break;

    case PadSettingsDialog::PadSettingsDialog_FastModeKeybind:
        mApp->mFastForwardKeybind = checked;
        mApp->PlaySample(SOUND_BUTTONCLICK);
 
        if (!mApp->mFastForwardKeybind && gFastMo) {
            mApp->ToggleFastMo();
        }
        break;
    }
}

void PadSettingsDialog::ButtonPress(int theId)
{
    (void)theId;
    mApp->PlaySample(SOUND_GRAVEBUTTON);
}

void PadSettingsDialog::ButtonDepress(int theId)
{
    Dialog::ButtonDepress(theId);

    if (theId == PadSettingsDialog::PadSettingsDialog_OK)
    {
        mApp->WriteToRegistry();
        mApp->KillDialog(Dialogs::DIALOG_PAD_SETTINGS); 
    }
    else if (theId == PadSettingsDialog::PadSettingsDialog_Reset)
    {
        mApp->mForceSmoothDPadOnLawn = false;
        mApp->mControllerSensitivity = 1.0f;
        mApp->mFastForwardKeybind = false;

        mSmoothDpadCheckbox->SetChecked(false, false);
        mL3SafetyCheckbox->SetChecked(false, false);
        
        mSensSlider->SetValue(0.33333);

        mApp->PlaySample(SOUND_BUTTONCLICK);
    }
}

void PadSettingsDialog::KeyDown(Sexy::KeyCode theKey)
{
    if (mApp->mBoard)
    {
        mApp->mBoard->DoTypingCheck(theKey);
    }

    if (theKey == KeyCode::KEYCODE_SPACE || theKey == KeyCode::KEYCODE_RETURN)
    {
        ButtonDepress(PadSettingsDialog::PadSettingsDialog_OK);
    }
    else if (theKey == KeyCode::KEYCODE_ESCAPE)
    {
        ButtonDepress(PadSettingsDialog::PadSettingsDialog_OK);
    }
}