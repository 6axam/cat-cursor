# Cat Cursor for Linux

A little cat follows your pointer on **Arch Linux with Hyprland**, including **Omarchy**.
It runs after the pointer, swats at clicks and hangs on while you drag.
Leave the pointer still and it will stretch, play with yarn and fall asleep.
The normal pointer stays visible. The overlay passes clicks through to the desktop.

![Midnight, Marmalade, Tuxedo, Calico, Siamese and Smoke](docs/linux.png)

This fork of [brocketdesign/cat-cursor](https://github.com/brocketdesign/cat-cursor)
adds a native C++17, GTK 4 and Cairo implementation in [linux/](linux/).
It uses Hyprland's local cursor position socket and Wayland layer-shell.
No root access or input device permissions are needed to run it.

## Install on Arch or Omarchy

Run inside your Hyprland session. Install the build tools if needed.

```sh
sudo pacman -S --needed base-devel git
git clone https://github.com/6axam/cat-cursor.git
cd cat-cursor/linux
makepkg -si
```

Launch **Cat Cursor** from the Omarchy app launcher. Launch it again to turn it off.
For a custom coat or size, stop the running cat first, then run:

```sh
cat-cursor --style marmalade --size 100
```

Use Ctrl+C in the terminal or `cat-cursor --toggle` from another terminal to stop it.
The default size is 88 logical pixels (range 40–240). Coats from left to right
are `midnight` (default), `marmalade`, `tuxedo`, `calico`, `siamese` and `smoke`.

To try it without installing the package, with GTK 4.12+, gtk4-layer-shell,
Cairo, pkg-config and a C++17 compiler installed, run `make check` and
`./cat-cursor` in `linux/`. After editing packaged sources, regenerate checksums
with `updpkgsums` from pacman-contrib before rebuilding. Remove the installed
package with `sudo pacman -R cat-cursor`.

## Mouse reactions

![Click, drag, roll, stretch, play and sleep poses](docs/linux-reactions.png)

| Try this | What the cat does |
| --- | --- |
| Left or right click | Swats with the corresponding paw |
| Middle click | Raises both paws |
| Hold the left button and move more than 6 logical pixels | Hangs on until you release |
| Scroll up or down | Rolls in the direction of the wheel |
| Move back and forth five times in 1.3 seconds | Purrs with hearts, or gets dizzy if you shake quickly |
| Leave the mouse still | Stretches at 7 seconds, plays with yarn at 12 and naps at 40 |

The app registers temporary, non-consuming mouse bindings through Hyprland's
Lua API and receives the resulting events via its local socket. This requires
a Lua-enabled Hyprland with `hyprctl eval`. It does not edit your config, read
keyboard events or access raw input devices. On normal exit the app removes
its bindings. If killed abruptly, restart it and toggle it off to clean up.
Without Lua support the cat can still follow the pointer, but button and
wheel reactions are unavailable.

## Scope of this port

Tested on Omarchy 4.6.0 with Hyprland 0.57.2 on x86-64. Other compositors and
X11 are unsupported. The Linux renderer uses six cat coats and a yarn toy.
The style editor, other animals, sounds, extra toys and pointer replacement
described below belong to the upstream apps.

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
