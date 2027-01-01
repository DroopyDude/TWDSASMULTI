# Security

## Which Versions Get Fixes

| Version | Gets fixes |
|---|---|
| Newest version | Yes |
| Older versions | No, please update first |

You can find the newest version on the [releases page](https://github.com/DroopyDude/TWDSASMULTI/releases/tag/Latest).

## Reporting a Security Problem
**Please don't post it publicly**, not as an issue and not in the Discord channels. Do one of these instead:
- Go to the **Security** tab of this repo and press **Report a vulnerability**
- Send "droopydudeyt" a private message on [Discord](https://discord.gg/A5dEg4REcP)

Tell me:
- What the problem is, and what somebody could do with it
- How to make it happen, step by step
- Which version of the mod you have
- If it needs Relay or P2P, and if it affects the host, the other players or both

Please give me time to fix it before you tell other people about it.

Normal bugs and crashes can go in the Discord server like usual.

### What Counts as a Security Problem
- Running code, or reading or changing files, on another player's PC
- Finding out a player's IP address while the server uses Relay
- Joining a server without the code, or after being banned
- Breaking another player's saves on their PC
- Crashing another player's game on purpose

### What Doesn't
- Cheating in a server you were invited to. There is no anti-cheat.
- Players finding out each other's IP address in P2P. That is how P2P works, and the game warns you first.
- Problems in the game itself, Steam, Oculus or Epic Online Services. Please report those to them.

## What the Mod Connects To
- **Epic Online Services**, for servers, joining and voice chat
- **GitHub**, to check if there is a newer version. The Setup also downloads the mod from there.
- **Other players directly**, only if the server uses P2P

The mod's log file, "TWDSASMULTI.log", stays on your PC unless you send it to somebody. It doesn't save IP addresses or server codes. It does have player names in it, and your graphics card, processor, Windows version and mods.

## Staying Safe
- Only download the mod from the [releases page](https://github.com/DroopyDude/TWDSASMULTI/releases). Don't trust copies from anywhere else.
- Only share your server code with people you trust. If somebody you don't want gets in, the host can kick or ban them.
- A player who cheats can mess with the story of your server. The host can go back to an older save with **Load From Save**.
- Servers use Relay by default, which hides players' IP addresses from each other. With P2P, players connect directly, so other players can find out your IP address. Only use P2P with people you trust.
- Don't send anybody "TWDMP_PlayerId.txt". That file is how servers know it's you.
