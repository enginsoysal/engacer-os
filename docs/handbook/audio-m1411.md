# Play audio in Engacer OS M14.11

Open a supported PCM WAV file from Files. The native player uses a compatible
audio device. Use 16-bit PCM WAV at 44.1 or 48 kHz, mono or stereo.
These M14.11 screenshots were captured in a QEMU guest with
an HDA audio controller.

## Open a file

In **Files**, select the WAV from Music or another folder. Double-click it
or press **Enter**. A supported file shows its name, source sample rate,
channels and duration.

![WAV selected in Files](images/m1411/audio-file-selected.png)

![M14.11 Media Player ready to play a supported sample](images/m1411/audio-ready.png)

Opening Media Player directly from Start can show a misleading **Open ZIP**
label. The tested route is to open the WAV through Files. When the test opened
a malformed WAV using that route, the player returned to its empty view
without a visible error message. If that happens, try a known good PCM WAV.

![M14.11 Media Player opened from Start, with the incorrect Open ZIP label](images/m1411/audio-start-window.png)

![The empty player after opening a malformed WAV](images/m1411/audio-invalid-wav.png)

## Play, pause and stop

Choose **Play** to begin. The primary control changes to **Pause** during
playback and **Resume** after you pause. The progress display shows the
position and duration. **Stop** ends playback.

![M14.11 Media Player during playback](images/m1411/audio-playing.png)

![M14.11 Media Player paused with Resume available](images/m1411/audio-paused.png)

![M14.11 Media Player after resuming playback](images/m1411/audio-resumed.png)

![M14.11 Media Player after stopping](images/m1411/audio-stopped.png)

## Diagnose missing audio output

A valid file can open but fail to play if no supported output is present.
The 44.1 kHz stereo example opens successfully on a QEMU guest without an
HDA output device. **Play** then reports the unavailable output. In the VM,
check the emulated sound controller and output configuration.

![The source is identified as 44.1 kHz stereo](images/m1411/audio-stereo-44100.png)

![Media Player reports that it cannot use an audio output](images/m1411/audio-no-output.png)

## Adjust output volume

Use **Quieter** and **Louder** to change the output in ten-point steps.
**Mute** sets it to zero. **Unmute** restores the previous level. The
percentage in the player shows the selected volume.

![M14.11 Media Player muted at zero percent](images/m1411/audio-muted.png)

![Volume after selecting Quieter](images/m1411/audio-quieter.png)

![Volume after selecting Louder](images/m1411/audio-louder.png)

![Mute selects zero volume](images/m1411/audio-quiet-muted.png)

![Unmute restores the prior level](images/m1411/audio-unmuted.png)

[Archives and sample files](media-files-m1411.md) Â· [Built-in app gallery](gallery-m1411.md)
