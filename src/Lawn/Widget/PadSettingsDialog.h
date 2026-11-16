#pragma once

#include "SexyAppFramework/widget/Dialog.h"
#include "SexyAppFramework/widget/Checkbox.h"
#include "SexyAppFramework/widget/Slider.h"
#include "widget/CheckboxListener.h"
#include "widget/SliderListener.h"
#include <memory>

class LawnApp;
class NewLawnButton;
class LawnStoneButton;

// Inherit from CheckboxListener and SliderListener to satisfy upstream's strict typing
class PadSettingsDialog : public Sexy::Dialog, public Sexy::CheckboxListener, public Sexy::SliderListener
{
public:
    enum PadSettingsDialogCommands
    {
        PadSettingsDialog_OK = 100,
        PadSettingsDialog_Reset,
        PadSettingsDialog_Sensitivity,
        PadSettingsDialog_SmoothDpad,
        PadSettingsDialog_FastModeKeybind
    };

    LawnApp* mApp;
    
    std::unique_ptr<NewLawnButton> mBackToOptionsButton;
    std::unique_ptr<LawnStoneButton> mResetButton;
    std::unique_ptr<Sexy::Slider> mSensSlider;
    std::unique_ptr<Sexy::Checkbox> mSmoothDpadCheckbox;
    std::unique_ptr<Sexy::Checkbox> mL3SafetyCheckbox;

    PadSettingsDialog(LawnApp* theApp);
    ~PadSettingsDialog() override;

    int GetPreferredHeight(int theWidth) override;
    void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;
    void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;
    void Resize(int theX, int theY, int theWidth, int theHeight) override;
    void Draw(Sexy::Graphics* g) override;
    
    void SliderVal(int theId, double theVal) override;
    void CheckboxChecked(int theId, bool checked) override;
    void ButtonPress(int theId) override;
    void ButtonDepress(int theId) override;
    void KeyDown(Sexy::KeyCode theKey) override;
};