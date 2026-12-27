# Big Clock

A Mac app that is a big clock and can keep your Mac awake, like `caffeinate`. It's written in [Blood](https://github.com/anomalyco/blood), with about 60 lines of C for the macOS calls.

![Big Clock keeping the Mac awake](screenshots/keep-awake.png)

The screenshot is from a Linux test build, so fonts look a little different on a Mac.

## Build

You need an Apple Silicon Mac with macOS 15 or newer, Apple's command line tools 16.3 or newer (`xcode-select --install`), and Blood 0.0.24:

```sh
curl -fsSLO https://github.com/anomalyco/blood/raw/v0.0.24/tools/install/install.sh
sh install.sh --version 0.0.24
```

Then, in this folder:

```sh
./make-app.sh
open "Big Clock.app"
```

Blood is at an early stage and changes often, so other versions may not work.

## Keys

| Key | Does |
| --- | --- |
| A | Keep the Mac awake, or let it sleep |
| D | Keep the screen on too, or let it sleep |
| T | Time limit: none, 30 minutes, 1, 2 or 4 hours |
| H | 12 or 24 hour clock |
| S | Show or hide seconds |
| F | Full screen |

To check that it's working, run `pmset -g assertions | grep "Big Clock"`.

## Tests

```sh
blood pkg fetch
blood test
```
