# Local Windows battle benchmark

For a separate Performance preset run use **--benchmark-performance**. Copy the previous report first because each run writes the same file.

From a writable directory, run the game's **--benchmark** option. A source build includes the option in the same executable as normal play. From the project root in PowerShell, use

```powershell
$run = Start-Process -FilePath .\out\Abner.exe -ArgumentList '--benchmark' -WindowStyle Hidden -Wait -PassThru
$run.ExitCode
Get-Content -LiteralPath .\build\benchmark.txt
```

The game creates the **build** directory under the current working directory if needed. Each run replaces **build/benchmark.txt**. The benchmark exits before loading profiles, career progress, player options or saves. It sends no report. A slow frame rate does not fail a run. A complete report ends with **Complete**. An initialization, rendering or file error can cause a nonzero exit code.

## Workload

The benchmark stages a four-versus-four battle on Colossal Verdant Delta, seed **4123**, with Medium AI and fixed headquarters. Each commander starts with 100 troops, for 800 across four fronts. Units receive movement orders and fight using the regular simulation. The report includes how many enemies the player's side could identify and how many troops remained. Fog of war, the HUD, combat effects and camera movement use the native client.

Each pass restarts the battle. The client tests **1280 × 720** and **1920 × 1080** with camera spans of **48**, **160** and **560** world units at Balanced quality. Four untimed frames warm the renderer. Each sample runs for about three seconds, with a minimum of 30 and a maximum of 360 measured frames. A scripted pan changes direction every half second of game time.

## Reading the report

- **Frame** measures elapsed time from scripted camera input through the client update, drawing, HUD, unthrottled presentation and completion of that frame's Direct3D work. The window stays hidden. A graphics completion query prevents a queued frame from counting as finished. Waiting on every frame limits CPU and GPU overlap.
- **App update** measures client update time per frame, including however many 20 Hz simulation ticks were due. Use the separate endurance test for individual simulation tick times.
- **Camera CPU** measures time to apply a pan to the camera. Compare camera changes with frame count to confirm the view moved. These values exclude physical keyboard, mouse, display and compositor latency.
- **Elapsed clamps** counts updates where the client capped elapsed time at 150 ms. A large count means the simulation could not keep up with wall time. **Peak effects** counts active simulation effects, including those outside the camera.

For each measurement, compare the mean, median, 95th and 99th percentiles and worst time in milliseconds. Average FPS is 1,000 divided by mean frame time. Software rendering is labeled **WARP**. Use matching builds, hardware, quality and resolution for comparisons. These short, staged samples do not establish minimum hardware requirements or predict the frame rate of every live match.
