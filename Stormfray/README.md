# Stormfray

A first-person melee and magic game for Unreal Engine 5.9. This first playable version is one stone arena with six training dummies. You strike with your right fist and cast fire and ice with your left hand.

Everything is built from C++ using shapes and materials that ship with the engine, so there are no assets to import and nothing to set up in the editor.

> **Status:** the first playable version has been compiled and played in Unreal 5.9. The frost and thunder ground circles, the fire bolt look, the sky lightning and the frost ground shards have not been compiled or checked in Unreal yet. If a build fails, see [If the build fails](#if-the-build-fails).

## 1. Install what you need

1. **Unreal Engine 5.9**, from the Epic Games Launcher.
2. **Visual Studio 2026** (Community is free). Visual Studio 2022 version 17.14 or later also works.

In the **Visual Studio Installer**, click **Modify** and tick these on the **Workloads** tab:

- .NET desktop development
- Desktop development with C++
- .NET Multi-platform App UI development
- Game development with C++

With **Game development with C++** selected, also tick these in the panel on the right:

- C++ profiling tools
- C++ AddressSanitizer
- Windows 11 SDK (10.0.26100 recommended, 10.0.22621 or later required)
- Unreal Engine installer

**Check the compiler version.** Unreal 5.9 recommends the MSVC **14.50** compiler (14.50.35723 or later) and does not support **14.51**, which newer Visual Studio 2026 updates install. On the **Individual components** tab, search for `14.50` and tick the **MSVC v14.50** C++ x64/x86 build tools.

## 2. Get the project

Until this change is merged, `main` still has only the old README. Download the branch ZIP from [https://github.com/stylesbr0/Car1/archive/refs/heads/cursor/stormfray-first-playable.zip](https://github.com/stylesbr0/Car1/archive/refs/heads/cursor/stormfray-first-playable.zip), or open the pull request and use **Code**, then **Download ZIP**. Extract it into a short folder path such as `C:\Dev\Car1`. Avoid OneDrive folders and very long paths. The game itself is the `Stormfray` folder inside that download. The steps below are done inside `Stormfray`, so `Stormfray.uproject` means `Stormfray\Stormfray.uproject`. After the pull request is merged, the same steps apply to a download of `main`.

## 3. Generate the Visual Studio files

In the `Stormfray` folder, right-click `Stormfray.uproject` and choose **Generate Visual Studio project files**. On Windows 11 you may need **Show more options** first.

This creates a solution file called `Stormfray` next to the `.uproject`. If you don't see the menu option, start the Epic Games Launcher once and try again.

## 4. Build

1. Open the `Stormfray` solution in Visual Studio.
2. In the toolbar, choose **Development Editor** and **Win64**.
3. In **Solution Explorer**, right-click **Stormfray** (under **Games**) and choose **Build**.
4. Wait for the **Output** window to say the build succeeded.

## 5. Play

1. Double-click `Stormfray.uproject`. The first launch is slow while Unreal prepares shaders.
2. The editor opens on an empty black level. That is expected, because the arena is built when you press Play.
3. Press **Play** in the toolbar, or Alt+P.
4. If the mouse doesn't turn the view, click once inside the game view.

Press **Esc** to stop.

### Controls

| Action | Input |
| --- | --- |
| Move | W A S D |
| Look | Mouse |
| Jump | Space |
| Strike | Left click |
| Fire bolt | Right click or 1 |
| Arm frost | Q, 2 or middle click |
| Place frost | Left click, while frost is armed |
| Cancel frost | Q, 2 or middle click again |
| Arm thunder | E |
| Place thunder | Left click the ground, while thunder is armed |
| Cancel thunder | E again, before the click |
| Reset all targets | R |
| Stop playing | Esc |

Hold strike or fire to repeat it. Frost and thunder do not repeat while held.

- **Strike** does the most damage, but only at arm's length.
- **Fire** is a fast bolt from the hand and keeps burning the target for 4 seconds.
- **Frost** is armed first. While it waits for the click, a circle on the ground shows where it will freeze. The next left click sends a slow frost bolt there, and every standing dummy inside that circle freezes for 4 seconds. When frost lands, ice shards burst up from the ground inside that circle, then sink away after the freeze. The circle goes away when frost is placed or cancelled. Press the frost key again to cancel.
- **Thunder** is armed with E. Left click places the circle on the ground. A wall, a dummy or anything raised does not count, and that click does nothing. The circle stays where it was placed. For 2 seconds the circle is there without the glow. Then the ground inside it glows. At 6 seconds after the click, the lightning strikes every standing dummy inside. The size of the circle is what limits how many dummies it can catch. Thunder's circle is wider than frost's. After the strike, thunder is ready again in 0.4 seconds. Press E again before the click to cancel.
- Fire thaws a frozen target, and ice puts out a burning one.
- Targets get back up 6 seconds after they fall.

## If the build fails

- **Build errors** appear in Visual Studio's **Output** window (**View > Output**, with **Show output from: Build**). Use that rather than the **Error List**, which can show extra follow-on errors that hide the real cause. Scroll up to the **first** line containing `error`, because later ones are often caused by it.
- **The wrong compiler is used.** Near the top of the output, Unreal names the compiler it picked. If it is 14.51, install 14.50 as described in step 1. If Unreal still picks 14.51, create the file `%APPDATA%\Unreal Engine\UnrealBuildTool\BuildConfiguration.xml` with this content, using the 14.50 version you installed:

```xml
<?xml version="1.0" encoding="utf-8" ?>
<Configuration xmlns="https://www.unrealengine.com/BuildConfiguration">
  <WindowsPlatform>
    <CompilerVersion>14.50.35723</CompilerVersion>
  </WindowsPlatform>
</Configuration>
```

- **Unreal says modules are missing or need rebuilding.** Close the message and do step 4 again, where the errors are easier to read.
- **The editor opens but something is wrong in the game.** Open **Window > Output Log** in Unreal, or the file `Stormfray\Saved\Logs\Stormfray.log`. Messages from this project start with `LogStormfray`.
- **Play shows an empty level.** Open **Edit > Project Settings > Maps & Modes** and check that **Default GameMode** is `StormfrayGameMode`.

## For developers

- `Source/Stormfray/CombatRules.h` holds damage, timings and cooldowns. It uses no Unreal code.
- `StormfrayGameMode` creates the arena and dummies, `StormfrayCharacter` is the player, and `StormfrayHUD` draws the screen text.
- The combat rules have tests that run without Unreal, using any C++20 compiler. Run this from the `Stormfray` folder:

```bash
g++ -std=c++20 -Wall -Wextra Tests/CombatRulesTests.cpp -o Tests/CombatRulesTests && Tests/CombatRulesTests
```
