# Force Spawn

Always spawns you at one chosen start-area spawn point (for example one of the 5 Grass Fields spawns).
HUB spawns, respawn points and other start areas are left alone.

Untested: written against SatisfactoryModLoader master (SML 3.12.1, game version >= 520140, November 2026).

## Build

1. Copy this `ForceSpawn` folder into your Starter Project's `Mods` folder.
2. Close the editor, right-click `FactoryGame.uproject` > Generate Visual Studio project files,
   then build the `Development Editor` configuration in Visual Studio.
3. Open the editor. In Alpakit, find ForceSpawn, click Edit and check:
   - the SML version and game version match your Starter Project (they are set for SML 3.12.1),
   - only the Windows (client) target is ticked (preset in `Config/Alpakit.ini`; the server
     targets need extra toolchains),
   - your name in the author field.
4. Click **Alpakit Release** for ForceSpawn. The upload zip is `ForceSpawn.zip`, the biggest zip in the output folder.

## Settings

Add to `%LOCALAPPDATA%\FactoryGame\Saved\Config\Windows\Game.ini`:

```
[/Script/ForceSpawn]
AreaTag=<start area tag from the log>
TargetX=<world X of the spawn you want>
TargetY=<world Y of the spawn you want>
```

With no settings the mod only writes to the log. Start a game, open
`%LOCALAPPDATA%\FactoryGame\Saved\Logs\FactoryGame.log` and search for `LogForceSpawn`
to see the area tag and every spawn point's world coordinates (Unreal units, cm).
