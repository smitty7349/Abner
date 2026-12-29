# Abner Worlds 0.2.1

## Start a game

1. Open [Abner Worlds](https://abner-worlds.vercel.app). Enter your email address and type the six-digit code in the same browser. Only the latest code works. It lasts ten minutes. On first sign-in, choose a public player name.
2. Choose **Host game** on Abner or Empires. Choose two, three or four seats and a map. Empires also lets you pick the climate.
3. Choose **Copy invite link**. Send the link privately to your friends. They can also use **Join with code** and the seven-character room code. Anyone with the invitation can claim an open seat before the game starts.
4. Guests sign in and choose **Ready**. In 0.2.1 the default **Human players only** waits for a real person in every seat. Choose **Fill open seats with AI** to play immediately against the computer. In 0.2.0 wait for **Start game** before launching to avoid filling a seat with AI.

## During a match

**Abner** is a ten-minute real-time Frontier battle. Train an engineer at HQ, build extractors and power, then use your army to take and hold outposts. Select escorts, press **F** or choose **Follow**, and tap a mobile leader. There are 12 battlefields. A missing player's connection pauses a battle after about 25 seconds. Rejoin within three minutes of the pause.

**Empires** is a turn-based campaign on one of five world sizes. Use **Orders** to review units, choose city production, queue research and select **End turn** to pass play. The game saves after accepted changes. Rejoin before the campaign has been idle for 24 hours. An absent player's turn waits for them.

To return after a disconnect, use the same sign-in and invite link or choose **Resume** from the lobby. A player has one room at a time. A guest who disconnects midgame retains the seat until the match ends, the host closes it or it expires. A guest can leave a finished game independently. The host can return the remaining players to the lobby for a rematch.

## Player records

Choose your name in the lobby for each game's wins, losses, draws and best finish plus your last 12 results across both games. Abner records control points and elapsed time. Empires records culture and rounds. The engine decides victory according to the game's rules. Closing the room early discards the unfinished game. Previously recorded results remain.

The public preview supports up to eight simultaneous matches. Games are invitation-based. It does not import desktop saves or synchronize local campaign progress. Players on the same local network can still use [LAN multiplayer](browser-rooms.md) without online accounts.

## Rebuild and deploy

[ADR 0025](../decisions/0025-worlds.md) explains the two services. [Test record](../validation/worlds.md) covers the public preview's scope.

Use Windows x64, Node 24, pnpm 12.16.1 and the repository's MSVC and Sculta prerequisites. In PowerShell at the repository root, generate the game assets and both server modules.

```powershell
.\web\build.cmd
.\online\build-abner.ps1
.\online\build-empires.ps1
Set-Location online
pnpm install --frozen-lockfile
pnpm assets
node --test abner.test.mjs empires.test.mjs email.test.mjs ../web/test.mjs
```

The PowerShell scripts verify the pinned WASI SDK archive before extraction. The package uses the existing Convex project `abner-worlds` in Corporate Synergy Solutions. Confirm the target in the CLI before deploying. Configure `BETTER_AUTH_SECRET`, `RESEND_API_KEY`, `SENDER_EMAIL` and `SITE_URL` in Convex for each environment separately. Use a verified sender and the exact web origin. Keep secrets out of the browser assets, logs and source tree.

For development, use the project's development deployment, set `CONVEX_URL` to its public cloud URL and use the configured local origin. For production, use the existing project link and run the following commands from `online` after approval and checks.

```powershell
pnpm typecheck
pnpm exec convex deploy --yes
$env:CONVEX_URL = 'https://hallowed-fennec-458.convex.cloud'
pnpm build
node --test assets.test.mjs
New-Item -ItemType Directory -Force -Path dist/.vercel | Out-Null
Copy-Item -LiteralPath .vercel/project.json -Destination dist/.vercel/project.json
Set-Location dist
vercel deploy --prod --yes --scope corporate-synergy-solutions
```

Inspect the generated directory before uploading. It should only contain the web modules, styles, HTML, crest, compressed roster and routing configuration plus local Vercel project metadata. The build derives the content security policy from the selected Convex deployment. After deployment check the public alias, a room link, account restoration, results and sign-out.
