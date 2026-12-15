Doom RPG - Miyoo A30 (data-free build)
======================================

This package contains only the A30 executable, launcher and documentation.
DoomRPG.zip and gm.sf2 are NOT included.  Put both in the game folder before
launching.

Install (spruceOS):

1. Extract the contents of this archive into the A30PORTS folder on your SD card:

       /mnt/SDCARD/Roms/A30PORTS/

   After extracting you should have:

       /mnt/SDCARD/Roms/A30PORTS/DoomRPG.sh
       /mnt/SDCARD/Roms/A30PORTS/DoomRPG/doomrpg
       /mnt/SDCARD/Roms/A30PORTS/DoomRPG/DoomRPG.zip   (you supply this)
       /mnt/SDCARD/Roms/A30PORTS/DoomRPG/gm.sf2        (you supply this)

2. Put your converted DoomRPG.zip in the game folder:

       /mnt/SDCARD/Roms/A30PORTS/DoomRPG/DoomRPG.zip

   DoomRPG.zip is generated from the BREW game file doomrpg.bar with
   BarToZip.exe from the PC release (see the DoomRPG-RE README).  A copy in
   DoomRPG/data/ or next to this script also works.

3. Put the gm.sf2 soundfont from the PC release in the game folder:

       /mnt/SDCARD/Roms/A30PORTS/DoomRPG/gm.sf2

4. Launch Doom RPG from Games -> Ports.

Controls:

  D-pad / stick  walk and turn
  A              attack / talk / use / select; type a number-pad digit
  B              back out of menus; close the number pad
  X              next weapon
  Y              previous weapon
  L1             strafe left
  L2             number pad overlay (0-9)
  R1             strafe right
  R2             pass turn
  START          open menu / back; close the number pad
  SELECT         automap
  MENU (HOME)    exit the game and return to the ports menu

In menus, up/down pick an entry, left/right change pages, A selects and B goes
back.  START also opens/closes the menu.  During play A is the action button;
B is not used.  The game's own Options > Input > Bindings screen can remap
every button; the defaults above are written for the A30.

Number pad:

  Press L2 to open the number pad (the button is configurable as
  Options > Input > Bindings > Number Pad).  The D-pad selects a digit, A
  types it, and B, START or L2 closes the pad.  It stays open between digits
  so you can enter a whole code; the TYPED line shows what has been entered.
  Strafe left is on L1 so it does not conflict with the pad.

Vibration:

  Options > Input > Controller > Rumble sets the in-game rumble level to
  off, weak, medium or strong.  The choice is saved in data/Config.  Weak is
  a light 3 ms pulse every 19.2 ms, Medium is 10 ms every 15.238 ms, and
  Strong is continuous.

Saves:

  Config, Player, Player2 and World are in DoomRPG/data/.  The game's own
  Save Game / Load Game menu writes and reads them.

Menu artwork:

  The first launch writes the Doom RPG logo to A30PORTS/Imgs/DoomRPG.png for
  the Ports menu.  It is only created when missing, so a player's own image is
  kept; delete it to have the next launch put the original back.

Logs:

  DoomRPG/data/console.log (the last run), console.1.log / console.2.log.

Music uses gm.sf2 through a small built-in MIDI synthesizer.  This package
does not include gm.sf2, so place it in the game folder.  Sound effects use
the game's WAV files from DoomRPG.zip.  If DoomRPG.zip is missing the game
shows an error screen and exits.

No game data or soundfont is included in this package.  You need your own
DoomRPG.zip and gm.sf2.
