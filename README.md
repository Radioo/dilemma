# dilemma

dilemma is a hook DLL for SOUND VOLTEX that adds various improvements.

## Game support

| game | build | package |
|---|---|---|
| SOUND VOLTEX BOOTH | `2013060300` | x86 |
| SOUND VOLTEX II -infinite infection- | `2014102201` | x86 |
| SOUND VOLTEX III GRAVITY WARS | `2016121200` | x86 |
| SOUND VOLTEX IV HEAVENLY HAVEN | `2019020600` | x86 |
| SOUND VOLTEX V VIVID WAVE | `2020122200` | x64 |

## Changes in every game

- **120 Hz:** the game runs at 120 frames a second. Its speed, timers and judgement stay the same.
- **Knobs:** the knobs go through the filter of SOUND VOLTEX ∇, in songs and in menus.
- **Hi-speed:** goes up to x9.9.
- **Music select:** song previews, file checks and text load in the background, so scrolling does not stutter.
- **Lobby jump:** BT-D on music select moves to a song that has an online lobby waiting for players.
- **ASIO:** optional sound output through an ASIO driver.
- **Sub screen:** optional second screen with player options and song search, see below.
- **Boot:** the boot screen shows the dilemma version, and the update check screen lists newer releases on GitHub.

## Changes per game

### BOOTH

- Hi-speed limit raised from x5.0.
- The lane speed (BPM times hi-speed) is shown in green under the hi-speed.
- FAST/SLOW is shown in songs, and counted on the result screen.
- Audio and video offsets. The audio offset needs ASIO.

### II -infinite infection-

- Hi-speed limit raised from x6.0.
- FAST/SLOW is shown in songs, and counted on the result screen.
- Audio and video offsets.

### III GRAVITY WARS and IV HEAVENLY HAVEN

- Hi-speed limit raised from x7.0.
- With the sub screen, the game's EARLY/LATE display can also show the difference in ms and include CRITICAL.
- Audio and video offsets, in place of the game's own timing adjust.

### V VIVID WAVE

- Hi-speed limit raised from x8.0.
- With the sub screen, the game's EARLY/LATE display can also show the difference in ms and include CRITICAL.
- The offsets are the game's own.

## Audio and video offsets

In BOOTH to IV, the card reader keypad sets them on the matching screen: 8 and 2 for audio, 9 and 3 for video, from -64
to +64 ms.

## Sub screen

A second monitor shows the sub screen of SOUND VOLTEX ∇ in the style of the game. It works with touch or a mouse.

- **Number pad** for the PIN.
- **Options:** place, colours and ms of the FAST/SLOW or EARLY/LATE display, offsets, lane speed and headphone volume.
- **Song search** by title or artist. Touching a song moves the music select to it.

In BOOTH to IV it needs the `spice.exe` from spice2x's `extras\largeaddressaware` folder.

## Settings

`dilemma.ini` sits next to `dilemma.dll`. dilemma writes it with the defaults on the first start.

| section | key | default | meaning |
|---|---|---|---|
| `fps` | `enabled` | `1` | `0` turns off the 120 Hz changes |
| `audio` | `backend` | `directsound` | `directsound` keeps the game's own output, `asio` replaces it |
| `audio` | `asio_device` | empty | ASIO driver name, as listed under `HKLM\SOFTWARE\ASIO`; empty takes the first one |
| `audio` | `asio_outputs` | `2` | `8` adds separate outputs: 1 and 2 speakers, 3 and 4 woofer, 5 and 6 headphones, 7 and 8 speakers |
| `audio` | `offset_ms` | `0` | with ASIO, plays the music this many ms later (negative is earlier) |
| `sub_screen` | `enabled` | `0` | `1` opens the sub screen |

With `asio_outputs=8` the amps run at full volume. Keep `2` if the headphone amp is fed from outputs 1 and 2.

## For server developers

The offsets and the FAST/SLOW or EARLY/LATE choices are saved in the player's profile. The game's save request carries an
extra `dilemma` node, and dilemma reads the same node back from the load response. All values are `s8`: `audio_offset`,
`video_offset`, `fast_slow_place` (0 to 4), `fast_slow_words` (0 to 2), `fast_slow_ms` (0 to 3) and `fast_slow_swapped`
(0 or 1). Without the node they start at 0. V VIVID WAVE keeps its offsets in its own settings.
