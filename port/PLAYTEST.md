# Reference build

This branch combines the playtested Turbo Max build, the Episode 1 Level 5 spawn fix, and three follow-up changes.

- **Checkpoints.** Save Checkpoint in the pause menu writes one mid-level slot to `HOCUS.CHK`. Load Checkpoint is available from the pause and title menus and works after a restart. It restores position, collected crystals, health, inventory, and the level state. The original save slots in `HOCUS.SAV` still resume at the start of a level.
- **General MIDI.** The SoundFont mix has more headroom and rounds off the highest peaks when music and effects overlap. The offline mix had no clipped samples across the ten level tracks at the tested volumes, including maximum. Some crackling was still heard on an earlier level during playtesting, so this is a clipping fix and the remaining crackling needs investigation.
- **Windows icon.** `hocus.ico` crops the silver-and-blue H from the original title splash. The executable icon contains nine sizes from 16×16 to 256×256.
- **View Zoom.** In Change game options, choose 100% for the original DOS framing, 75% for the view that feels normal to me on a 27-inch desktop monitor, or 50% if you want the widest view on a 50-inch or larger TV. At 75%, the world appears 25% smaller and you can see about a third more in each direction. Nearest-neighbor scaling keeps pixel edges crisp and the HUD stays full size. I verified that 75% and 50% stay in effect through the Escape fade and wizard dialogue.

In an MSYS2 UCRT64 shell with GCC, Make, Binutils, and SDL2 available, run this from the repository root.

```sh
make -C port CC=gcc
```

Place your registered `HOCUS.DAT`, the SDL runtime DLLs required by your build, and `GeneralUser-GS.sf2` beside `port/hocus.exe`. Launch from that directory. For the checkpoint smoke test, collect a crystal, choose Save Checkpoint, close the game, restart it, and choose Load Checkpoint.
