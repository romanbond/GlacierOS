# Baseline protocol

Run scripts/test/repository on the Mac. Keep results and guest captures in .local/evidence/.
Record the Git revision, package versions, session type, GPU, renderer, resolution, scale and test time.
Run the same tests after a second setup run. Compare package lists and panel counts.

## Guest

1. Boot from the installed disk and check systemd failures.
2. Verify the account, private address, host key and key-only SSH login.
3. Check requested packages, compile a Qt sample and run the test.
4. Exchange a unique file through the project share in both directions.
5. Confirm the audio output, clipboard in both directions and display resize.

## Desktop manual checks (about 5 minutes)

1. Open the Plasma session and confirm the top panel and bottom tasks appear once.
2. Click Dolphin and confirm that the application menu follows the active window.
3. Open Konsole and enter `printf 'Glacier test\n'`. Confirm the output and copy it to the Mac.
4. Minimize Konsole and click its task icon. Confirm the window returns. Check Alt+Tab and Overview.
5. Open Display Configuration and test 100% and 200% scaling. Confirm readable text and pointer alignment.

## Measurement

After a clean boot, allow 60 seconds of idle time. Record total minus available RAM and CPU usage over 10 seconds.
Record systemd boot duration separately from authentication to a usable Plasma panel.
Measure launch to first visible Dolphin window with no prior window. Time three trials and report the median.
Check Overview frame timing during ten transitions. Record dropped frames if the compositor exposes data.
Separate GPU and software runs. Do not attribute VM delays to the theme without a control run.
Capture a 1920×1080 desktop, active menu and restored window at 100% with no private data.
Use matching dimensions for comparisons. Check theme installation and gallery states after Phase 3 begins.
Follow the recovery rehearsal in docs/security.md after changes. Record untested checks explicitly.

## Guest commands from the Mac

After login, run `scripts/host/ssh 'cd ~/GlacierOS && scripts/test/baseline'`.
The script checks package presence, KWin, Plasma, audio services, VM resources and mounting.
It lists failed services and reports the measured CPU and RAM use.
With all Dolphin windows closed, run `scripts/host/ssh 'cd ~/GlacierOS && scripts/guest/session python3 scripts/test/launch.py'`.
It opens and closes three test windows and toggles Overview ten times.
The measurements use D-Bus, the desktop message service. They describe window registration and effect state changes.
They do not directly measure visible frames.

For a capture, run `scripts/host/ssh 'cd ~/GlacierOS && scripts/guest/session spectacle -b -n -f -o ~/capture.png'`.
Copy the result with `scp glacier-dev:capture.png .local/evidence/capture.png`.
Use the same 1920 × 1080 virtual display and record the scaling setting.

Run `scripts/host/ssh 'cd ~/GlacierOS && scripts/test/display'` on the test account with no private windows open.
This sets the virtual display to 1920 × 1080, captures both scales in ~/evidence and returns to 100%.

## Refinement

Run [scripts/test/refinement](../scripts/test/refinement) in a clean development session.
The [Phase 7 report](../docs/phase-7-review.md) lists the test conditions and results.
The desktop test launches installed applications and closes only windows with its own process marker.
Run the baseline and launch timing checks separately. Do not start a second application test during timing.
