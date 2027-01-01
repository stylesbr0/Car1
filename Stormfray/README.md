# Stormfray

A first-person melee and magic game for Unreal Engine 5.9. This first playable version is a forest clearing with six training dummies. You strike with your right fist and cast fire and ice with your left hand.

The forest is built from C++ using shapes, materials, sky, fog and clouds that ship with the engine, so the game runs with nothing extra to import. That generated forest is **not** HD. A photoreal forest needs free Epic content that you add yourself. See [Adding a more realistic forest](#adding-a-more-realistic-forest).

> **Status:** the first playable version has been compiled and played in Unreal 5.9. The frost and thunder ground circles, the fire bolt look, the sky lightning, the frost ground shards, the large forest, the Fab mesh scan and the forest performance limits have not been compiled or checked in Unreal yet. If a build fails, see [If the build fails](#if-the-build-fails).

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
2. The editor opens on an empty black level. That is expected, because the forest clearing is built when you press Play.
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

## Adding a more realistic forest

The generated clearing uses engine shapes. Trees are trunks with cone or sphere crowns, rocks are lumpy generated meshes, and the ground is a coloured rolling mesh with no photo textures. Sun, sky, fog and clouds come from the engine. That is as far as code alone can go without custom assets.

A truly HD forest needs free Epic content from Fab. As of November 2026, Quixel said the full Megascans library is free on Fab under the Fab Standard License. Only add a listing if it shows **Free** and **Standard License**. Do not add paid assets. Do not copy those files into this repository; Fab's license does not allow redistributing them on their own.

These packs were free when checked:

- [European Beech](https://www.fab.com/listings/d11cc01d-9422-41b7-950f-416c9ce79caf)
- [Norway Maple](https://www.fab.com/listings/1f65d477-f44e-4ccb-95c1-788c99e33b56)
- [Common Hazel](https://www.fab.com/listings/81bc7ba6-4686-4f94-9d2b-83eb1fdc4079)
- [Nordic Forest Rock Large](https://www.fab.com/listings/58697649-903a-484b-b6a7-90ea78b0c131)
- [Nordic Forest Rock Medium](https://www.fab.com/listings/b826d7ef-30e3-4cd4-831c-f548e8aa3288)
- [Nordic Forest Rock Small](https://www.fab.com/listings/8a4a9ccd-ab58-44ed-9ec1-d8609d2fe50a)

The tree packs currently list Unreal Engine 5.1 to 5.6. If Fab or Unreal 5.9 refuses one, skip it and try another free Quixel tree or rock listing.

1. Open `Stormfray.uproject` in Unreal 5.9.
2. Open **Window > Fab**. If Fab is missing, open **Edit > Plugins**, enable **Fab**, and restart.
3. Sign in with your Epic Games account.
4. Search for `European Beech`. Open the listing. Confirm it says **Free**. Click **Add to My Library**.
5. Open **My Library**, find European Beech, and click the **+** button to add it to this project.
6. If Unreal asks to enable plugins, accept and restart.
7. Repeat steps 4 to 6 for Norway Maple, Common Hazel, and the three Nordic Forest rocks.
8. Optional: search Fab for a free Quixel ground surface such as forest floor or mossy ground. Add it only if the listing is Free.
9. Press Play. The game scans `Content/EuropeanBeech`, `Content/Megaplant_Library` and any `Content/Nordic_Forest_Rock...` folder. If it finds tree or rock meshes, it uses those. If a pack is missing, it keeps the generated trees or rocks.
10. Open **Window > Output Log**. Lines that start with `LogStormfray` list each Fab mesh that was kept, then the spawned tree, rock and foliage counts. If a count is 0, that part of the forest is still the generated one.
11. The walkable forest is 200 m by 200 m. The dummies stay in a clearing near the middle. Invisible walls stop you at the edge. Distant trees are cheap instances and foliage fades out far away.
12. If Play is slow, open `Stormfray/Config/DefaultGame.ini` and lower `MaxImportedTrees`, `MaxImportedRocks`, `MaxFoliage` or `MaxImportedInstances` under `[/Script/Stormfray.StormfrayForest]`. Save the file, then press Play again.
13. Before each Fab mesh loads, the game checks free memory. If free memory is under 25% of total RAM, or under 3 GB, whichever is larger, it stops loading more Fab meshes and uses the generated trees or rocks. At most 3 different Fab meshes are loaded, and those use their lowest LOD. The Output Log prints free memory before and after that loading.
14. Do not copy the Fab folders into git. They stay on your machine.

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
- `StormfrayGameMode` creates the forest clearing and dummies, `StormfrayCharacter` is the player, and `StormfrayHUD` draws the screen text.
- The combat rules have tests that run without Unreal, using any C++20 compiler. Run this from the `Stormfray` folder:

```bash
g++ -std=c++20 -Wall -Wextra Tests/CombatRulesTests.cpp -o Tests/CombatRulesTests && Tests/CombatRulesTests
```
