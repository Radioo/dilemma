# dilemma

dilemma is a hook DLL for SOUND VOLTEX that adds various improvements.

## Game support
- SOUND VOLTEX BOOTH (`2013060300`)
- SOUND VOLTEX II -infinite infection- (`2014102201`)

## Settings

`dilemma.ini` sits next to `dilemma.dll`. dilemma writes it with the defaults on the first start.

| section | key | default | meaning |
|---|---|---|---|
| `fps` | `enabled` | `1` | `0` turns off the 120 Hz changes |
| `audio` | `backend` | `directsound` | `asio` replaces the game's DirectSound output |
| `audio` | `asio_device` | empty | ASIO driver name, as listed under `HKLM\SOFTWARE\ASIO`; empty takes the first one |
| `audio` | `asio_outputs` | `2` | with ASIO, `8` also plays on separate woofer and headphone outputs |
| `audio` | `offset_ms` | `0` | with ASIO, plays the music this many ms later (negative is earlier) |
| `sub_screen` | `enabled` | `0` | BOOTH, -infinite infection-, GRAVITY WARS, HEAVENLY HAVEN and VIVID WAVE: `1` opens a sub screen on a second monitor |

## What dilemma changes in the game

### 120 Hz (`fps.enabled`)

- The game updates 120 times a second instead of 60. Every timer, counter and wait in the game is doubled, so
  each screen, animation and timeout lasts as long as in the unmodified game.
- dilemma paces the frames itself in place of the game's frame limiter, and skips presenting a frame that is too
  late to show. Screens the game updates at a lower rate are drawn again in between.
- Songs run on a 1/120 s tick. The chart is converted after it loads, and scroll, lasers, spins and the song end
  use the finer tick. Judgement is decided exactly as in the unmodified game: the same presses give the same results.
- AFP animations, authored at 60 fps, are drawn interpolated between their frames, the title screen movie
  included. A clip that has just been created is held on its first frame for as long as in the unmodified game.
- Menu state machines, scene timers, the network queue, the lamps and LEDs and the music select wheel follow the
  same doubled timing.

### Knobs

- Knob movement goes through SOUND VOLTEX ∇'s filter (its dead zone, turn limits and reversal hold) in songs and in
  menus. The laser cursor speed and the laser judgement stay BOOTH's.

### Hi-speed

- The highest hi-speed is x9.9 instead of x5.0. The x3.0 step on the way up is unchanged.

### Green number

- The matching screen and the song HUD show the lane speed (BPM times hi-speed) in green under the hi-speed. It
  uses the game's own digits and fades in and out with the hi-speed bar.

### FAST/SLOW

- Each NEAR on a BT chip shows FAST (early, red) or SLOW (late, blue) above the CHAIN counter for 0.75 s. BT chips
  are the only notes BOOTH judges as NEAR.
- The result screen shows the FAST and SLOW counts on the line under the judgement counts.
- The letters and digits are the game's own, recoloured. dilemma ships no images.
- With the sub screen a player can move the display, add the difference in ms, choose which judgements show it, and swap
  the two colours. In GRAVITY WARS, HEAVENLY HAVEN and VIVID WAVE this changes the game's own EARLY/LATE display.

### Lobby jump

- On music select, BT-D moves the cursor straight to a song that has an online lobby waiting for players.

### Sub screen (`sub_screen.enabled=1`, BOOTH, -infinite infection-, GRAVITY WARS, HEAVENLY HAVEN and VIVID WAVE)

- A second monitor shows the sub screen of SOUND VOLTEX ∇ in the style of the game. It is made for touch and works with a mouse.
- On the title it shows the logo. When the game asks for a PIN it opens a number pad, and the button in the top left
  corner opens the number pad at any other time.
- **Options**, on music select, the matching screen and during a song: place, ms and colours of the FAST/SLOW display,
  audio offset (with ASIO), video offset, lane speed and headphone volume.
- **Music search**, on music select: find songs by title or artist with a Japanese or an English keyboard. Touching a
  song moves the music select to it. Charts the player has not unlocked are left out.
- In full screen it uses the second monitor of the graphics card that shows the game. In windowed mode it opens as a second
  window.
- The pictures come from the files of both games, so the folder of a SOUND VOLTEX ∇ install has to sit next to the
  game's folder. dilemma finds it by itself. Without it the sub screen stays closed and the log says so.
- Except for VIVID WAVE, the game needs a `spice.exe` that gives it 4 GB of memory: the one in spice2x's `extras\largeaddressaware` folder. With
  the other one the sub screen stays closed.

### Audio and video offsets

- On the matching screen the card reader keypad sets two offsets in 1 ms steps from -64 to +64: 8 and 2 for audio,
  9 and 3 for video. While either is not 0, they are shown under the green number.
- The video offset moves where notes, long notes, bar lines and lasers are drawn. Judgement does not move.
- The audio offset moves the music. It needs `audio.backend=asio`: with DirectSound the game plays the music itself,
  so keys 8 and 2 do nothing and the audio row is not shown.
- The offsets are saved on the server: `game.save` carries an extra `dilemma` node with `audio_offset` and
  `video_offset`, and dilemma reads them back from the same node in `game.load`. A guest starts at 0, and so does a
  player whose server does not return the node. The FAST/SLOW choices of the sub screen travel in the same node as
  `fast_slow_place` (0 to 4), `fast_slow_words` (0 to 2), `fast_slow_ms` (0 to 3) and `fast_slow_swapped` (0 or 1), all
  `s8`.

### ASIO output (`audio.backend=asio`)

- The game's DirectSound device is replaced by an ASIO output, opened and mixed the way SOUND VOLTEX ∇ does it. If
  the driver cannot be opened, the game keeps DirectSound.
- With `audio.asio_outputs=8` the outputs are laid out as in SOUND VOLTEX ∇: 1 and 2 speakers, 3 and 4 woofer, 5 and 6
  headphones, 7 and 8 speakers again. dilemma sets the game's volumes on these outputs and turns the amps to full. Keep
  `2` if the headphone amp is fed from outputs 1 and 2, or it plays at full volume. A driver with fewer than 8 outputs
  gets stereo.
- The music of a song is started where the song clock says it must be heard, moved by `audio.offset_ms` and the
  audio offset.
