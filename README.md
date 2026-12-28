# Cat Cursor for Linux

A little cat chases your **normal mouse pointer** on Arch Linux and Omarchy.
It turns in 3D, runs to catch up, taps the tip of the cursor and rolls with
the wheel or a two-finger swipe. The transparent overlay passes input through
to the window underneath.

![Linux renderer showing running, paw taps, dragging and rolling](docs/linux-demo.gif)

This fork of [brocketdesign/cat-cursor](https://github.com/brocketdesign/cat-cursor)
ports the original follower, spring animation, 3D rig and shader to C++ and
OpenGL. The preview uses the Linux renderer with a scripted pointer path.
On your desktop the pointer keeps its own theme, size and shape.

## Install on Arch Linux or Omarchy

Tested on Omarchy 4.6.0, Hyprland 0.57.2 and x86-64. Requires a Hyprland
Wayland session with the Lua API, GTK 4.12+, gtk4-layer-shell and OpenGL 3.3.
The Arch package includes a small Hyprland plugin for touchpad scrolling.
It loads into the compositor when you launch the app. See below for a
wheel-only build without the plugin.

```sh
sudo pacman -S --needed base-devel git
git clone https://github.com/6axam/cat-cursor.git
cd cat-cursor/linux
makepkg -si
```

Open **Cat Cursor** from your launcher. Open it again to stop it. You can
also run `cat-cursor --toggle` in a terminal. The app does not enable autostart.

To build for just your user, install the dependencies listed in
[PKGBUILD](linux/PKGBUILD) and run the following from `linux/`:

```sh
make check
make PREFIX="$HOME/.local" install
# Optional, for smooth scrolling and touchpad gestures
make PREFIX="$HOME/.local" install-scroll
```

Stop Cat Cursor before reinstalling. After a Hyprland upgrade, rebuild
the plugin against matching headers with `make -B PREFIX="$HOME/.local" install-scroll`
or rebuild the Arch package with `makepkg -Cfsi` after restarting Hyprland.
The plugin checks the host ABI before registering its listener.

## Optional Linux editor and sounds

After installing the overlay, run these commands from the clone’s `linux/`
directory. The editor and its assets are installed for your user only.

```sh
sudo pacman -S --needed pyside6 pipewire-audio
make install-local-studio
"$HOME/.local/bin/cat-cursor-studio"
```

Customize the pet, preview animations, import an image or emoji and try the
throwable yarn ball. Changes apply to the running pet. Enable pet sounds
and the volume reaction to hear a different meow when the default output
volume changes. The monitor uses PulseAudio or PipeWire with pipewire-pulse.
The cat shuffles [four recordings](linux/meows/CREDITS.md) without immediate
repeats. Rapid changes are limited to one meow every 450 ms.

## Try it

| Action | Reaction |
| --- | --- |
| Move slowly or quickly in any direction | Walk or run, turn, then settle facing the viewer |
| Click the left, right or middle button | Tap the pointer with one paw or both |
| Hold the left button and move more than six logical pixels | Reach forward with both paws and push with the hind legs |
| Scroll vertically or horizontally | Roll 30° per wheel notch, or proportionally to two-finger travel |
| Reverse direction five times in 1.3 seconds | Purr with hearts or tumble with stars, depending on speed |
| Leave the pointer still | Sit after six seconds, play around 12 seconds and nap after 80 seconds |

Stop the current instance before selecting a different character or toy.

```sh
cat-cursor --style marmalade --size 95 --toy fish
cat-cursor --style midnight --toy any
cat-cursor --wheel-only
```

- `--size` accepts 40–240. The default is 72 percent of the rig’s native scale.
- `--style` accepts `midnight` (default), `marmalade`, `tuxedo`, `calico`,
  `siamese`, `smoke`, `fox`, `bunny`, `bear`, `puppy` and `santa`.
- `--toy` accepts `yarn` (default), `mouse`, `feather`, `fish`, `any` or `none`.
  With toys disabled the cat naps after 40 seconds.
- `--wheel-only` skips loading the scroll plugin and uses Hyprland wheel bindings.
  These bindings do not receive two-finger scrolling.

## How input works

The app reads the pointer position over local Hyprland IPC. It registers
temporary, non-consuming button bindings and removes them at normal exit.
[The scroll plugin](linux/scroll.cpp) observes the compositor's axis signal and
forwards signed distances to Hyprland’s local event socket. A full turn takes
12 wheel notches or 180 touchpad axis units. The cat holds its angle for
0.55 seconds after the last movement, then settles back on its paws.
It never cancels scrolling. The plugin also reports busy cursors, menus,
fullscreen state and whether any typing occurred since the last poll.
The keyboard callback sets a flag without reading or storing key codes.
The app needs no raw input device access or root privileges at runtime.

Run `CAT_CURSOR_TRACE=1 cat-cursor` to print changes of pose for diagnosis.
Run `make check` for motion and rig tests. [preview.cpp](linux/preview.cpp)
renders an eight-second example offscreen via EGL. Build it with `make preview`.
After changing packaged files, run `updpkgsums` from pacman-contrib.

The Linux overlay currently supports Hyprland only.

<details>
<summary>Original macOS and Windows README</summary>

# Cat Cursor

Your mouse pointer, replaced by a little cat that runs after your mouse. Or a fox. Or a bunny.

![Characters running and talking](docs/demo.gif)

**[Download for Mac](https://github.com/brocketdesign/cat-cursor/releases/latest/download/Cat-Cursor.zip)** · macOS 14 or later, Apple Silicon and Intel

**[Download for Windows](https://github.com/brocketdesign/cat-cursor/releases/latest/download/Cat-Cursor-Windows.zip)** · Windows 10 or 11, new and a little less tested

[Watch the video](https://github.com/brocketdesign/cat-cursor/releases/latest/download/cat-cursor-square.mp4)

## Install on a Mac

1. Download and open the zip, then drag **Cat Cursor** to your Applications folder.
2. Open it. macOS blocks it the first time, because the app isn't registered with Apple (that needs a paid developer account).
3. Go to **System Settings > Privacy & Security**, scroll down and click **Open Anyway**. You only do this once.

## Install on Windows

1. Download the zip, right-click it and choose **Extract All**.
2. Open **Cat Cursor.exe**. Windows shows a blue warning, because the app isn't signed (that needs a paid certificate). Click **More info > Run anyway**.

There is nothing else to install. The cat's icon sits next to the clock, and Control-Alt-Shift-C turns it on or off. To remove the app, quit it from that icon and delete the file.

## Turning it off

The app asks for no permissions and never goes online. On a Mac, to turn the cat off, press Control-Option-Command-C or use its menu bar icon. Quitting brings your normal arrow back.

## What it does

![Every reaction](docs/reactions.png)

Clicks, scrolling, purring and dizzy falls have soft sound effects, and each animal has its own voice. Turn them on or off in the app's icon menu, or set the volume in the **Cursor** tab.

It also has a ball of yarn you can throw around the screen (in the same menu).

## Toys

![Batting yarn, stalking a wind-up mouse, swatting a feather, hugging a plush fish](docs/toys.png)

Leave the mouse alone for a few seconds and your cat starts to play. Pick its toy in the **Cursor** tab: a ball of yarn, a wind-up mouse, a feather, a plush fish, a surprise, or nothing.

## 12 characters

![The built-in characters](docs/characters.png)

## 6 superheroes (Mac only for now)

![Voltpaw, Emberfox, Frostbun, Bouldor, Duskclaw and Novahound](docs/heroes.png)

Move fast or click to see their powers: lightning, fire, ice, earthquakes, shadow smoke and stars. They're at the end of the **Styles** row. You can also give a cape, a hero suit or a power to your own characters.

[Watch them in action](https://www.youtube.com/shorts/15-0VEQwVsY)

## Your language

![The language picker, where every language has its own meow](docs/languages.png)

English, 简体中文, Français, 日本語 and Español. The app follows your computer, and the speech bubble at the top of its window changes it.

Yours isn't there? Click the speech bubble, then **Create a language…**. You get a small text file to translate, and **Add a language…** puts it in the app right away. To share it with everyone, see [how to translate](Languages/README.md).

## Make your own

Change the colours, pattern, eyes, ears, tail and accessories, use any emoji or your own picture, or press **Surprise me**. The app's icons change to match.

The settings come in two designs, red yarn and golden cat parts. Switch between them at the top of the window.

![The settings in both designs](docs/make-your-own.png)

## Build it yourself

`./build.sh` builds the app, zips it and installs it in `~/Applications`. It needs Xcode's command line tools and nothing else.

| File | What's in it |
|---|---|
| `Pose.swift` | The moves |
| `Rig.swift` | The bones |
| `Renderer.swift` | The GPU drawing |
| `Follower.swift` | Reactions to the mouse |
| `Style.swift` | The built-in characters |
| `Powers.swift` | The superheroes' powers |
| `Toys.swift` | The toys, and how they are played with |
| `Play.swift` | The two designs of the settings, and the Mac menu |
| `Lang.swift` | Languages, with one file each in `Languages/` |

The Windows version is in `windows/` (C#, no extra packages). `dotnet build windows` makes it on a Windows PC, and GitHub builds and tests every change.

On a Mac, your own styles are saved in `~/Library/Application Support/Cat Cursor/styles.json`. `CATCURSOR_DIR=$(mktemp -d) "build/Cat Cursor.app/Contents/MacOS/CatCursor" --logictest` runs the checks without moving your pointer. `promo/` draws the video and pictures, and `promo/sound.py` makes every sound and the music.

Inspired by the "Cat cursor" concept by [bitan paul (@bitan_builds)](https://x.com/bitan_builds/status/2136065279038029899). All code and drawings here were made from scratch.

</details>
