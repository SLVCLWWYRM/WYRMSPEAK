WYRMSPEAK for DOS - the voice of the WYRM486M
=============================================
SilverClaw Gaming. WYRMSPEAK is a fork of eSpeak NG.

LICENSE
  WYRMSPEAK is free software under the GNU General Public License,
  version 3 or later (see COPYING). Parts carry their own compatible
  licenses: COPYING.UCD (Unicode data), COPYING.APACHE, COPYING.BSD2.
  You may copy, change and share it under those terms.

SOURCE CODE
  The complete source for this exact version is free for everyone at:
      https://github.com/SLVCLWWYRM/WYRMSPEAK   (branch: wyrm-dos)
  It is also on this disk in WYRMSPK\SOURCE (when shipped with WYRMDOS).

HOW OTHER PROGRAMS USE IT
  WYRMSPEAK is its own program. Games, WYRMDESK and the WYRM BIOS do not
  contain any WYRMSPEAK code; they send it one line of text through an
  open, documented call (INT 2Fh, see the WYRMSPEAK call spec), the way a
  program talks to a sound driver. Anyone may write a program that uses
  this call, or replace WYRMSPEAK with their own changed version.

VOICES
  Uses eSpeak NG's own voices only. MBROLA voices are not included
  (their license does not allow commercial use).

BUILDING
  Engine:  cd WYRM\DOS   then   WMAKE        (Open Watcom 2.0)
  Data:    see MKDATA.TXT (compiles the English voice data from source)
