# Settings in Engacer OS M14.11

Open **Settings** from Start. Choose a category or click **Find a setting**
and type a term, such as wallpaper, scale, keyboard or contrast. Clear the
search to return to the categories. Searching does not apply preferences.
Press **F1** for context help on the focused control.

![Settings search results for wallpaper](images/m1411/settings-search-results.png)

![Settings search with no matching controls](images/m1411/settings-search-no-matches.png)

## Appearance

Choose Mint, Lavender, Amber or the distribution default for the accent.
Select Light or Dark for windows, and Ocean, Night or Paper for the wallpaper.
The pattern control cycles through Gradient, Solid and Horizon. Changes are
previewed. **Apply and save** keeps the result for your profile. **Cancel
preview** restores the prior appearance. Closing the Settings window that
owns the preview also cancels it.

![M14.11 Appearance settings](images/m1411/settings-appearance.png)

![Appearance controls in the compact M14.11 VMware guest](images/m1411/vmware-shared-components.png)

If two Settings windows are open, only the one that started the preview
can save or cancel it. Switch back to that window. **Restore defaults**
previews the distribution defaults. Choose **Apply and save** there if
you want to keep those values.

![A dark appearance preview before saving](images/m1411/appearance-preview.png)

![A second Settings window asks you to resolve the existing preview](images/m1411/appearance-other-window.png)

![The previous theme after Cancel preview](images/m1411/appearance-cancelled.png)

![Settings confirms the applied appearance was saved](images/m1411/appearance-applied.png)

![Saved appearance on an independent disk-only restart](images/m1411/appearance-after-restart.png)

### Compare accent, wallpaper and pattern choices

The accent changes selected controls and desktop accents. The wallpaper
color and pattern change the background. Select a color and use the
pattern control to cycle through its three modes. **Default** selects
the edition's accent. **Restore defaults** stages the edition settings
together for review.

![Mint accent preview](images/m1411/appearance-accent-mint.png)

![Lavender accent preview](images/m1411/appearance-accent-lavender.png)

![Amber accent preview](images/m1411/appearance-accent-amber.png)

![Distribution default accent selected](images/m1411/appearance-accent-default.png)

![Night wallpaper selected](images/m1411/appearance-wallpaper-night.png)

![Paper wallpaper selected](images/m1411/appearance-wallpaper-paper.png)

![Ocean wallpaper selected](images/m1411/appearance-wallpaper-ocean.png)

![Ocean wallpaper with the Solid pattern](images/m1411/appearance-pattern-solid.png)

![Ocean wallpaper with the Horizon pattern](images/m1411/appearance-pattern-horizon.png)

![Ocean wallpaper with the Gradient pattern](images/m1411/appearance-pattern-gradient.png)

![Distribution appearance defaults staged for review](images/m1411/appearance-defaults-staged.png)

### Recover from an appearance save error

If Settings cannot save, the active preview stays visible. Retry
**Apply and save** after resolving the storage error, or choose
**Cancel preview** to restore the previous appearance. The QEMU test
used one injected write error. Cancelling preserved the existing
unsaved text in another window.

![Settings reports a failed save and keeps the preview](images/m1411/appearance-save-error.png)

![Cancel restores the earlier appearance after the write error](images/m1411/appearance-failed-preview-cancelled.png)

![The Text Editor retains its unsaved text during the Settings incident](images/m1411/appearance-write-error-editor-kept.png)

### Screensaver

Open **Screensaver** from Appearance. Choose whether it is enabled, then
select a timeout and style. Use **Preview** to try it and move the pointer
or press a key to wake the desktop. **Apply** saves these choices separately
from your theme. **Cancel changes** restores your previous screensaver choices.

![M14.11 Screensaver settings](images/m1411/settings-screensaver-settings.png)

The VMware release test opened Preview, observed the running saver, then
woke the desktop with guest input. The original Settings panel returned.

![Blank screensaver preview in the M14.11 VMware guest](images/m1411/vmware-screensaver-preview.png)

![Settings returned after waking the screensaver preview](images/m1411/vmware-screensaver-wake.png)

Choose **Off** or **On**, a delay of **1**, **5** or **10 minutes** and
the **Engacer logo**, **Clock** or **Blank** style. Preview and wake can
be tried before applying the settings. The screensaver is a presentation
option. It leaves access to the existing session available.

![Preview of the Engacer logo style](images/m1411/screensaver-logo-preview.png)

![Screensaver showing the time in Clock style](images/m1411/screensaver-clock-preview.png)

![Blank style on the QEMU guest](images/m1411/screensaver-blank-preview.png)

![Screensaver choices saved](images/m1411/screensaver-applied.png)

![Off and ten minutes selected during an unsaved change](images/m1411/screensaver-unsaved-off.png)

![Cancel restores the previous saved options](images/m1411/screensaver-settings-cancelled.png)

![Restore defaults stages the default options for review](images/m1411/screensaver-defaults-preview.png)

## Display

Try **Automatic**, **100%**, **150%** or **200%**. The panel reports the current
logical desktop size. Save a comfortable size or cancel the preview. If a
size leaves too little room, Settings refuses it. Finish any open file dialog
before changing the scale.

![M14.11 Display settings](images/m1411/settings-display.png)

![Display at 150% during preview](images/m1411/settings-display-150-preview.png)

![The previous display size after cancelling the preview](images/m1411/settings-display-cancelled.png)

At 1920 × 1080, the 200% change would yield 960 × 540 logical pixels.
The desktop requires at least 800 × 600 logical pixels, so Settings
refuses that change. Choose a smaller scale, or **Automatic** to
let the desktop use its resolution rules.

![Display refuses 200% when the logical height would be too small](images/m1411/settings-display-200-refused.png)

![Display with Automatic selected](images/m1411/settings-display-automatic.png)

At 3840 × 2160 the 200% choice gives 1920 × 1080 logical pixels.
The QEMU example compares 100% and 200%, saves the larger setting
and then verifies it on a separate disk-only boot.

![A 4K VM using 100% display scaling](images/m1411/settings-4k-at-100.png)

![A 4K VM previewing 200% display scaling](images/m1411/settings-4k-at-200.png)

![200% display scale applied and saved](images/m1411/settings-4k-200-saved.png)

![200% display scale retained after restart](images/m1411/settings-4k-200-after-restart.png)

## Input

Choose the double-click interval that suits you. Fast is 200 ms, Normal is
500 ms and Slow is 900 ms. Choose US QWERTY or US Dvorak for the keyboard.
These choices save when clicked.

![M14.11 Input settings](images/m1411/settings-input.png)

![Slow double-click interval saved](images/m1411/settings-input-slow.png)

![US Dvorak saved in Input](images/m1411/settings-input-dvorak.png)

![Fast double-click interval saved after returning to US QWERTY](images/m1411/settings-input-fast.png)

## System

The System category links to devices and hardware, applications, Start and
taskbar preferences, Quick settings and Interface preview. Use **Interface
preview** to try a normal button, a selection and a text field. The preview
does not change files or preferences.

![M14.11 System settings and shortcuts](images/m1411/settings-system.png)

![M14.11 Interface preview controls](images/m1411/settings-interface-preview.png)

The preview shows active, selected and unavailable states. Click the
sample button to read its feedback. Toggle **Selected** and enter
sample text in the field. Use **Back to System** to leave the preview.

![Sample button feedback in Interface preview](images/m1411/interface-preview-button.png)

![Selection changed in Interface preview](images/m1411/interface-preview-selection.png)

![Sample text entered in Interface preview](images/m1411/interface-preview-text.png)

## Accessibility

Turn on **High contrast** for an alternate display palette or **Reduced motion**
to limit motion. The prior theme is retained when you turn High contrast off.
**Reset accessibility** resets these options. **F6** moves focus between major
desktop areas. Use **Tab** to move between controls and **Enter** to activate.

![M14.11 Accessibility settings](images/m1411/settings-accessibility.png)

## If changes do not save

Read the message before retrying. Complete or cancel active file operations
when prompted. If an appearance write fails, the preview can stay visible
while you retry or cancel. Cancel returns to the preceding appearance.
Keep unrelated unsaved work open and handle a failing disk through the
[recovery guide](recovery.md).

[Desktop walkthrough](use-m1411.md) · [Coverage and remaining capture work](m1411-coverage.md)


![Accessibility after enabling high contrast](images/m1411/settings-high-contrast.png)

![Accessibility with reduced motion and high contrast enabled](images/m1411/settings-reduced-motion.png)

![Accessibility after resetting both options](images/m1411/settings-accessibility-reset.png)