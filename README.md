# Big Clock

A big clock that can also keep your computer awake, like `caffeinate` on a Mac. It runs on macOS, Windows and Linux, and it's written in [Blood](https://github.com/anomalyco/blood) with one small C file for the system calls.

![Big Clock keeping a Mac awake](screenshots/mac.png)

![Big Clock keeping a Windows PC awake](screenshots/windows.png)

## Download

Open the newest passing run on `main` under [Actions](https://github.com/calebcauthon/big-clock/actions/workflows/build.yml?query=branch%3Amain+is%3Asuccess) and scroll down to **Artifacts**. You need to be signed in to GitHub, and GitHub deletes the files after 90 days.

- **Windows 10 or 11:** unzip it and open `Big Clock.exe`. It isn't signed, so Windows may warn you the first time. If it says `VCRUNTIME140.dll` is missing, install [Microsoft's Visual C++ files](https://aka.ms/vs/17/release/vc_redist.x64.exe).
- **Linux:** unzip it, unpack `big-clock-linux.tar.gz` and run `big-clock-linux/big-clock`. It needs a Vulkan graphics driver and a system about as new as Ubuntu 24.04 (glibc 2.38).
- **Mac:** build it yourself, as below.

Both downloads are for 64-bit Intel and AMD processors.

## Keys

| Key | Does |
| --- | --- |
| A | Keep the computer awake, or let it sleep |
| D | Keep the screen on too, or let it sleep |
| T | Time limit: none, 30 minutes, 1, 2 or 4 hours |
| H | 12 or 24 hour clock |
| S | Show or hide seconds |
| F | Full screen |

## Keeping awake

Closing the app always lets the computer sleep again. To see whether it's working:

| System | Run |
| --- | --- |
| macOS | `pmset -g assertions` |
| Windows | `powercfg /requests`, as administrator |
| Linux | `systemd-inhibit --list` |

- **Closing a laptop's lid** can still put it to sleep.
- **Windows:** some laptops still sleep on battery, because Windows limits these requests.
- **Linux:** it needs systemd or elogind. Keeping the screen on also needs a desktop with the usual screen saver service, such as GNOME or KDE. If yours doesn't have one, press D so that only the computer stays awake. While it's on, choosing Suspend yourself may be refused.

## Build

Each script makes the app in this folder, and tells you how to install Blood 0.0.24 if you don't have it. Blood is at an early stage and changes often, so other versions may not work.

**Mac:** Apple Silicon, macOS 15 or newer, and Apple's command line tools 16.3 or newer (`xcode-select --install`).

```sh
./make-app.sh
```

**Windows:** LLVM with Clang 18 or newer, and Visual Studio Build Tools with the C++ workload and a Windows SDK.

```powershell
powershell -ExecutionPolicy Bypass -File make-windows.ps1
```

**Linux:** on Ubuntu 24.04, install these first. The script checks for wgpu-native too, and shows how to install it.

```sh
sudo apt install clang-19 lld-19 patchelf unzip libwayland-dev libxkbcommon-dev libxcb1-dev \
  libxcb-randr0-dev libfreetype-dev libharfbuzz-dev libfontconfig-dev
BLOOD_CC=clang-19 ./make-linux.sh
```

## Tests

```sh
blood pkg fetch
blood test
```

On every push, GitHub runs the tests on all three systems, then opens the app, presses A, and checks that the system says it's being kept awake.
