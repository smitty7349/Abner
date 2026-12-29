# Abner Worlds 0.3.0

## Start a game

1. Open [Abner Worlds](https://abner-worlds.vercel.app). Enter your email address and type the six-digit code in the same browser. Only the latest code works. It lasts ten minutes. On first sign-in, choose a public player name.
2. Choose **Host game** on Abner or Empires. Choose two, three or four seats and a map. Empires also lets you pick the climate.
3. Choose **Copy invite link**. Send the link privately to your friends. They can also use **Join with code** and the seven-character room code. Anyone with the invitation can claim an open seat before the game starts.
4. Guests sign in and choose **Ready**. In 0.3.0 the default **Human players only** waits for a real person in every seat. Choose **Fill open seats with AI** to play immediately against the computer. In 0.2.0 wait for **Start game** before launching to avoid filling a seat with AI.

## While you wait

The host can select **Practice vs AI** while alone. Share the same invitation during practice by clicking the room code. The first guest to join clears the practice board, timer and orders. Both players return to the original lobby. Guests choose **Ready**, then the host starts a new match. **End practice** also returns to the lobby. Practice earns no record or XP. **Start with AI** starts a regular game and closes the roster.

## Match settings

Hosts set starting resources and game length when creating a room. Guests see the rules before they ready up. In **More match settings**, choose Easy, Medium or Hard AI and optionally enable career bonuses.

- **Abner** offers 10, 15, 20 or 30 minutes and 500, 700, 1,000 or 2,000 metal. Choose 5, 10 or 20 outposts. Play to the timer or set a 2,000, 4,000 or 8,000 point target. With five outposts, 8,000 requires at least 15 minutes. Pace adjusts income, training, construction and capture from 75% to 150%.
- **Empires** offers 60, 120, 180 or 240 rounds, 115, 250, 500 or 1,000 credits and 16, 50, 100 or 200 ore. Select a climate and world size separately.

## During a match

**Abner** is a real-time Frontier battle. Train an engineer at HQ, build extractors and power, then use your army to take and hold outposts. Select escorts, press **F** or choose **Follow**, and tap a mobile leader. There are 12 battlefields. A missing player's connection pauses a battle after about 25 seconds. Background tabs have 90 seconds to check in. Rejoin within three minutes of the pause.

**Empires** is a turn-based campaign on one of five world sizes. Use **Orders** to review units, choose city production, queue research and select **End turn** to pass play. The game saves after accepted changes. Rejoin before the campaign has been idle for 24 hours. An absent player's turn waits for them.

To return after a disconnect, use the same sign-in and invite link or choose **Resume** from the lobby. A player has one room at a time. A guest who disconnects midgame retains the seat until the match ends, the host closes it or it expires. A guest can leave independently once eliminated or after the game ends. In Empires, if the player whose turn it is has been offline for at least three minutes, a guest can choose **End campaign and leave** to end it for everyone without a score. The host can return the remaining players to the lobby for a rematch.

## Career and player records

Complete a game with another person for 50 XP, plus 50 for a win or 25 for a draw. Solo games earn no XP. Each 100 XP advances a level and grants a point up to 30 points. Open **Career** to train Logistics (Abner metal), Commerce (Empires credits) or Industry (Empires ore). Each rank adds 1% to that starting resource, up to ten ranks per skill. Abner rounds metal to the nearest whole unit. Empires rounds up. Skills lock when you enter a room. They only affect play when the host turns on **Career bonuses**. AI always starts with the base amounts.


Choose your name in the lobby for each game's wins, losses, draws and best finish plus your last 12 results across both games. Abner records control points and elapsed time. Empires records culture and rounds. The engine decides victory according to the game's rules. Closing the room early discards the unfinished game. Previously recorded results remain.

The preview supports up to eight simultaneous real-time battles. Saved campaigns use separate capacity. Games are invitation-based. It does not import desktop saves or synchronize local campaign progress. Players on the same local network can still use [LAN multiplayer](browser-rooms.md) without online accounts.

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
node --test abner.test.mjs empires.test.mjs email.test.mjs rooms.test.mjs signin.test.mjs ../web/test.mjs
```

The PowerShell scripts verify the pinned WASI SDK archive before extraction. The package uses the existing Convex project `abner-worlds` in Corporate Synergy Solutions. Confirm the target in the CLI before deploying. Configure `BETTER_AUTH_SECRET`, `RESEND_API_KEY`, `SENDER_EMAIL` and `SITE_URL` in Convex for each environment separately. Use a verified sender and the exact web origin. Keep secrets out of the browser assets, logs and source tree.

For development, use the project's development deployment, set `CONVEX_URL` to its public cloud URL and use the configured local origin. For production, use the existing project link and run the following commands from `online` after approval and checks.

For this upgrade, use a quiet deployment window. Allow old Abner games to finish before changing the backend. An older action sends a journal without a final batch of orders. The server handles this by halting it and replaying the journal once, which can briefly pause a match. The check below reads only whether any live or starting battles remain. It cannot prevent another player from starting a game, so repeat it after any delay. Keep existing Empires saves.

```powershell
pnpm typecheck
if ($LASTEXITCODE -ne 0) { throw 'Type check failed.' }
$live="(await ctx.db.query('rooms').withIndex('phase',q=>q.eq('phase','running')).filter(q=>q.eq(q.field('settings.game'),'abner')).take(1)).length+(await ctx.db.query('rooms').withIndex('phase',q=>q.eq('phase','starting')).filter(q=>q.eq(q.field('settings.game'),'abner')).take(1)).length"
$active = pnpm exec convex run --prod --inline-query $live
if ($LASTEXITCODE -ne 0 -or "$active".Trim() -ne '0') {
    throw 'Verify all Abner battles have finished before upgrading the runner.'
}
pnpm exec convex deploy --yes
if ($LASTEXITCODE -ne 0) { throw 'Backend deployment failed.' }
$env:CONVEX_URL = 'https://hallowed-fennec-458.convex.cloud'
pnpm build
if ($LASTEXITCODE -ne 0) { throw 'Browser build failed.' }
node --test assets.test.mjs
if ($LASTEXITCODE -ne 0) { throw 'Asset tests failed.' }
New-Item -ItemType Directory -Force -Path dist/.vercel | Out-Null
Copy-Item -LiteralPath .vercel/project.json -Destination dist/.vercel/project.json
Set-Location dist
vercel deploy --prod --yes --scope corporate-synergy-solutions
```

Inspect the generated directory before uploading. It should only contain the web modules, styles, HTML, crest, compressed roster and routing configuration plus local Vercel project metadata. The build derives the content security policy from the selected Convex deployment. After deployment check the public alias, a room link, account restoration, results and sign-out.
