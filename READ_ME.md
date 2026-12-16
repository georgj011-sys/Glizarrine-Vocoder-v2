# Glizzarine Transmitter 2 - test 1

Version 2 is a separate plugin. It has its own name, file, plugin code and settings folder, and installs next to version 1.
Do not delete or overwrite `Glizzarine Transmitter.vst3`: songs made with version 1 still need it.

## Build

1. Make a **new** GitHub repository, e.g. `GlizzarineTransmitter2`. Do not use the one of version 1.
2. Upload all files from this folder except `build.yml`.
3. On GitHub: **Add file -> Create new file**. As the name type exactly `.github/workflows/build.yml`,
   paste in the content of `build.yml` and commit.
4. **Actions** tab: wait until the job **build** is green. Download `GlizzarineTransmitter2-Windows` under **Artifacts**.
5. Copy `VST3/Glizzarine Transmitter 2.vst3` to `C:\Program Files\Common Files\VST3\` and let Cakewalk scan for plugins.

The second job, **tests**, checks the sound. If something is red, copy the log to Claude.

## Link test in Cakewalk (please do this first, in an empty or copied project)

1. Three audio tracks with different sounds, each with the plugin in its FX rack.
2. Open one of them and press **ENDING**. Top left it should say **3 tracks linked**.
3. Switch **Ending** on, set the explosion bar to 9 and the build to 4 bars.
4. Open another copy: bar and build must show the same values.
5. Play from bar 1. The build starts at bar 5, the explosion lands on bar 9.
6. Play it again: it must sound the same. Then change **Ending Variation**: it must sound different.
7. On one track choose another track under **Fuse with** and turn up **Fuse**.
8. Save, close and reopen the project: still 3 tracks linked, same settings?

## Ending

- **Ending, Explosion Bar, Build, Explosion, Finish, Afterwards, Ending Variation** and the four **Sound** knobs are the same on every linked track.
- **Role, Strength, Fuse, Fuse with** and the name belong to one track. You can also click a track in the list to change its role.
- **ENDING PRESETS** sets the sound and gives every track a role.
- Roles: Scatter, Explode First, Hold Out, Melt to Cloud, Chopper, Final Stop Only (for a reverb bus or the master: plays normally and only does the finish), Not Part of It.
- **EXPLODE** (last pad) while playing: explodes on the next 1. **KEEP THIS BAR** saves that bar.
- Export up to the end of the explosion, otherwise it gets cut off.
- The bar number assumes the same time signature through the whole song. Tempo changes during the explosion itself are not supported yet.

## Changed since version 1

- No constant hiss: it is off in all presets, and if you turn it up it fades out with the sound.
- Chaos and Cloud choose by song position: the same bar gets the same result on every playback. **Variation** on the Chaos page gives another version.
- As long as no Transmitter effect is turned up, the track passes through untouched.
- Input is now Stereo by default. If your microphone is only on one side, choose Left, Right or Mono on the Source page.
- If Cakewalk catches your typing, use the + / - buttons, or switch on the option in the plugin window that sends keystrokes to the plugin.

Not in this test version yet: the cleaner Prophecy preset, the robot voice, drops, the new presets and the finer effect controls.
