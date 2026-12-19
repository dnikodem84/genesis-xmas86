# A Computer Christmas, on the Sega Mega Drive / Genesis

In November 1986 Sierra On-Line sent computer shops a Christmas card: a program to leave running all day by the window, with a fireplace, a sleigh, a snowman, shepherds and
a few words about their new games. Forty years later it runs on a Mega Drive.

![The fireplace](pictures/fireplace.png) ![Deer by the lake](pictures/lake.png) ![Shepherds](pictures/shepherds.png)

This is not a video of it and not a remake: the card's own scripts, pictures and music run on a new interpreter of Sierra's AGI games for the 68000, derived from NAGI.

## Just the card

`rom/christmas86.bin` for an emulator or a flash cartridge (384 KB, saves nothing). It goes straight to the fireplace and runs until the power is switched off.

`rom/christmas86-message.bin` begins as the PC version did and lets you type a message of your own, two lines of 38 letters, which then runs along the
ribbon of the parcel.

| | in the card | where the message is typed |
| --- | --- | --- |
| A | sound on and off | the letters (the d-pad picks one, A takes it) |
| B | | Enter |
| C | start again | takes a letter back |
| Start | pause | Enter |

**Not tried on a real console yet, only in a simulator.**

## Things to look for

- **The presents at the end open by themselves**, one after another, into a computer and its parts. Only in Tandy's version: the card was made for particular shops, the last scene has a sign with the shop's name, and
  for all the other seventeen the presents stay wrapped.
- All eighteen names are still on the disk: Tandy, CSS, Ingram, ABCO, Beamscope, Electronic Boutique, Micro D, Softsel, Softkat, Apex, Navarre, Babbages, Egghead, Lieberman, First Software, Compucentre, Silicon
  Valley, and Sierra itself. The copy of the card that this is made from says Navarre; we switched ours to Tandy, which is one number in the first script and the only thing changed in the card.
- The show takes about six minutes and starts over. Tandy's always has the preview of Space Quest; in the others it takes turns with King's Quest III.

![Tandy's presents, opened](pictures/tandy.png)

## Build it yourself

    node build.js                  # straight into the card
    node build.js --start sierra   # with the opening screens
    node build.js --sign navarre   # the card as it was found; or any of the other shops

Needs [Node](https://nodejs.org) 18 or later and a 68000 compiler (`m68k-elf-gcc`; on a Mac `brew install m68k-elf-gcc`). The card itself is fetched once from the
[ScummVM project's demo page](https://www.scummvm.org/demos/) and checked. The first two give the same files, byte for byte, as those in `rom/` if the compiler is the same (GCC 16.2.0).

`pack/` turns the PC files into one block of data: it draws the pictures ahead and packs them. `engine/` runs the scripts from ROM: the picture is the plane at the back, letters are the one in front,
and what moves is put together again cell by cell. Sierra wrote the music for the PCjr's sound chip, and the Mega Drive has the same one, so its notes are played as they are.

## Whose it is

- The card, with all its pictures, music, texts and scripts, is Sierra On-Line's, 1986, and whoever holds Sierra's rights today. It was made to be given to shops; there is no licence with it, and the one below does
  not cover it. This is a fans' gift: nobody connected with Sierra made or approved it, and it is not to be sold. If it is yours and you want it gone, say so and it goes.
- The interpreter and the builder are by Damian Nikodem, under the GNU General Public License, version 3 or (at your option) any later version (`LICENSE`). The interpreter is
  derived from [NAGI](https://github.com/sonneveld/nagi), the New Adventure Game Interpreter by
  Nick Sonneveld, Gareth McMullin and Ritchie Swann: the comments in the code say which of its files each part follows, and its notice is in `LICENSE` too (NAGI's X11 licence lets its code be part of a GPL work). The letters are Daniel Hepper's font8x8 (public domain).
