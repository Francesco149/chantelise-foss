chantelise-foss: Chantelise - A Tale of Two Sisters, on open source code
========================================================================

chantelise-standalone.exe runs Chantelise without any of the original game's code. It takes only DATA out of your own copy
of the game (pictures, sounds, tables, maps); every instruction it executes is this project's own program
(https://github.com/Francesco149/chantelise-foss). It contains nothing of the game: you need your own copy.

What you need
-------------
- The Steam release of Chantelise (version 1.16), its chantelise.exe unchanged:
  35,105,280 bytes, sha256 25df5de0927667eaebd6e6ce6d28fadddd8207e42eed11ca08f08cec3c7ca202
  Any other file is refused, and the message says what was found.
- Windows, or Wine on Linux. The game starts without Steam running.
- A sound device. Like the original, the game does not start on a computer that has none.

Install
-------
1. Copy chantelise-standalone.exe into the game's folder, beside chantelise.exe
   (Steam: right-click Chantelise, Manage, Browse local files).
2. Start chantelise-standalone.exe.

To take it away again, delete it and the folder chantelise-foss it made. Nothing of the game is changed.

It can stand elsewhere too: give it the path of the game's folder, or put a file chantelise-standalone.ini beside it with
one line:   exe=C:\path\to\Chantelise\chantelise.exe
The folders can have any name, in any language.

Saves and settings
------------------
They are the game's own: save.dat and chante.ini in the game's folder. The original reads what this one saves and the other
way round. Keep a copy of save.dat while this is a test version.

Buttons and screen are set with the game's own custom.exe, or by hand in chante.ini, section [setup]:

  winmode=1     in a window; 0: full screen. The screen keeps its resolution and the picture is enlarged to its height, so
                this also works on graphics cards where the original crashes at the start
  screen=2      0: 640x480, 1: 800x600, 2: 1024x768, 3: 1280x960
  fps=0         0: 60 pictures a second, 1: 30, 2: 20 (the game keeps its speed)
  dispfps=1     0: show the pictures a second in the corner
  windowpos=1   the window opens where it was closed

The window can be made larger with the mouse or its Display menu. There is no setting for vertical sync: the game never asks
for it. Your graphics driver's own setting works.

If something goes wrong
-----------------------
A message box says what happened. The log is chantelise-foss\chantelise-standalone.log in the game's folder, or in
%LOCALAPPDATA%\chantelise-foss\ when the game was not found or its folder cannot be written to. Beside it,
standalone_audit.txt lists what was taken from your chantelise.exe. The log holds the path of your game's folder and nothing
else about you.

"the game reached retail code at ..." means the game came to a place this project has not written yet. Please report it with
the log and what you were doing: https://github.com/Francesco149/chantelise-foss/issues

The program is not signed, so Windows may warn at the first start.
