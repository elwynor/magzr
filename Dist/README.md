<pre>
    _____                       ____  ___    ________  __________  _____    ________
   /__  /  ____  ____  ___     / __ \/   |  /  _/ __ \/ ____/ __ \/ ___/   /  _/  _/
     / /  / __ \/ __ \/ _ \   / /_/ / /| |  / // / / / __/ / /_/ /\__ \    / / / /
    / /__/ /_/ / / / /  __/  / _, _/ ___ |_/ // /_/ / /___/ _, _/___/ /  _/ /_/ /
   /____/\____/_/ /_/\___/  /_/ |_/_/  |_/___/_____/_____/_/ |_|/____/  /___/___/

                                 version 2.1
        By: Codesmiths, Inc., Crystal Vision, Inc. & MagiComm, Inc. (MAG)
                    Copyright (c) 2026 Elwynor Technologies
</pre>

## WHAT IS ZONE RAIDERS II?

 Zone RAIDERS is a multi-player combat game originally based on the
 "survivalist" camps popular in the early 1980's.  Players here are given the
 opportunity to be really hostile to each other with no real-life side effects.

 Zone Raiders II is the 1993 successor to Codesmiths' Zone RAIDERS!.  It adds
 computer-controlled drone players, many more weapons and items, eight shops
 and a bar.  This release is the 1993 game as it was, with bugs fixed.

## GAMEPLAY

 Zone RAIDERS II takes place in REAL TIME, on a 50 by 50 playing field.  Each
 field position is a place you can stand, so there are 2500 different locations
 in the game.  Everyone has HEALTH and ENERGY POINTS.  As you are attacked and
 injured, your health decreases.  You can be healed using medical kits.  If
 your health goes below zero, you die, and are out of the game.

 A player may carry up to 10 items.  Everyone starts with a Pulsegun and a
 Bowie Knife.  When you score a hit on someone, you earn 3 "Bux".  If you kill
 someone, you earn 15 "Bux".  Spend them at the supply depots on better
 weapons, medikits and more.

 EP is short for ENERGY POINTS.  When you fire an energy weapon, or use a
 device that requires power, it uses up energy.  Energy points regenerate, 1
 every 2 seconds.  Weapons can use from 3 to 16 EP per shot.  Be judicious, or
 you will run out of EP quickly.

 You can move and fire in 8 different directions: N, NW, W, SW, S, SE, E and NE.

 When you move, you make noise.  Noise can and will be heard by any player
 close enough to hear it.  You can move by RUNNING (very loud), WALKING (fairly
 quiet) or CRAWLING (nearly silent).  You can also make yourself heard by
 speaking: you can YELL, TALK or WHISPER.

 Everyone has a two-channel radio: the "General" channel, which everyone can
 hear, and the "Loyal" channel, which only your side can hear.  Remember:
 speaking into your radio can also be heard!

 There are three teams: ALPHA, BRAVO and CHARLIE.  You choose ALPHA or BRAVO
 when you enter the game.  CHARLIE team are drone players who have vowed to
 kill all humans in Zone RAIDERS!  It makes no difference in the game who you
 shoot, so if you are playing teams, you MUST use your loyal radio and
 whispering to make sure you don't shoot an ally.  Play it as a three-sided
 war, as an every-one-for-themselves free-for-all, or challenge someone to a
 duel.

 The game is played at night, in a lightly wooded forest, so running is very
 loud as the player trips over bushes and runs into branches.  While "sound
 levels" were mentioned, you were not told what these are.  Discovering these
 factors is what separates the beginner from the expert.

 When you exit the game, you are assigned a score and a status.  If you left
 before all the players on the other team were dead, you are "AWOL", and your
 score is divided by three.  If you die, you are "Killed" and receive your full
 score.  If you exit and there are no players on the other team, you are
 "Retired" and receive your full score, though some who retire are
 "Discharged" instead, with the score divided by three.

## COMMANDS

<pre>
 <dir> is a direction: N NW W SW S SE E NE

 Movement ........ Walk: <dir>    Run: R<dir>    Crawl: C<dir>
 Vocalization .... Talk: T msg    Yell: Y msg    Whisper: W msg
 Radio ........... Public: G msg  Loyal: L msg
 Walkie-talkie ... Transmit: R msg    Channel: TUNE 1-40
 Attack .......... Shoot: F<dir>    Firepower: FP 1-8    Knife: A user
 Look/Search ..... Look: L    Look hard: LH    Binoculars: L<dir>
                   Search: SR    Search hard: SH
 Items ........... Use: U item    Inventory: I    Reload: RELOAD
                   Get: GET item    Drop: DROP item    Give: GIVE item to user
 Throwing ........ Grenade: T<dir> 1-6          (USE the grenade first)
                   Anything else: T<dir> 1-6 <item>
 Tracers ......... Set a band: BAND A-Z    Dart band: DBAND A-Z
 Interaction ..... Page: PAGE user    Players: WHO
                   Quit: QUIT  (1 minute cool down)
</pre>

## DEPOTS

<pre>
 N7 00  Security Specialties        N5 E5  Minor's Market
 00 E7  Gun'N'Pawn                  S5 E5  'Spensive Medics
 S7 00  Kelly's Bar &amp; Grill         S5 W5  The Blasterman
 00 W7  SportsHaven                 N5 W5  Guns 'R' Us
</pre>
 Alpha players start out near 15N 0E, Bravo near 15S 0E.

## HINTS AND TIPS

 1) You don't have to type the full name of a person you are attacking or an
    item you are trying to use, drop or purchase.  Usually one or two letters
    will suffice.  Some items will require up to five.

 2) When you have two or more of an item and wish to pick a particular one,
    type . and its inventory number instead of the name, as in USE .5

 3) When you die, your inventory stays in the game on the ground.  If you were
    shot or stabbed, your items will be where you died.  After an explosion,
    they will be scattered to nearby areas.

 4) To throw a dart at another player, that player must be in an adjacent
    square.  USE the object first, then give direction and distance, such as
    TN 2 or TNW 4.  Grenades have a large blast radius, so throw the larger ones
    further.

 5) You receive no bux or score for using landmines or grenades.

## ENHANCED DRONES

 New in 2.1, and on unless you set ZRENHDRN to NO in MAGZR.MSG.  Switch it off
 to play with the drones of the original release.

 * Drones may carry any weapon: energy guns, bows or firearms.  Some pistols
   come silenced.
 * Bows and firearms need ammunition.  A drone starts with its weapon loaded
   and one spare, and must stop to reload.
 * Drones pick up ammunition for their weapon when they come across it.
 * A drone with nothing left to shoot uses its knife and heads back to base,
   where it heals and restocks.

## SYSOP COMMANDS

 These hidden commands are typed on the playing field.  Each needs the key set
 in the MSG file (SYSOP by default).  Give those keys only to people you trust.

 -creset-   (ZRSUPKEY) Starts a new game and upgrades the other players to
            contestants: 24 health, 100 energy and 100 bux.

 -cbegin-   (ZRSUPKEY) Begins tournament play: the other players get 24 health
            and 100 energy, and are moved to their starting areas.

 -depot-    (ZRDEPKEY) Gives you 3000 bux and drops you into a random shop.

## INSTALLATION AND CONFIGURATION

 Unzip the archive to your BBS server directory, add the module to your menu,
 configure the MSG file to your liking, and start the BBS.

 In MAGZR.MSG you can set the keys needed to play, to use the contest commands
 and to use the depot command; the credits consumed per second while on the
 grid (normally 1); the number of drone players (1 to 8) and their names; and
 the seconds before a dead drone returns.  The game text can be edited there
 too.

 Upgrading from the 1993 MagiComm release:
 1. Shut the BBS down and back up your Zone Raiders II files.
 2. Keep your own MAGZRU.DAT in place of the empty one in the ZIP file.
 3. To keep your War Memorial, rename MAGZRTT.D8A to MAGZRTT.DAT.
 4. If you changed settings in your old MAGZR.MSG, make the same changes in the
    new one.  No registration is needed.

## MODULE HISTORY

 Zone RAIDERS! was one of the very earliest multi-user combat games written for
 The Major BBS, designed and developed by Sean M. Puckett of Codesmiths in 1989.
 Skip Potter of Crystal Vision, Inc. brought it to The Major BBS v6 in 1992.
 Zone Raiders II, by Crystal Vision and MagiComm, Inc., followed in 1993 and
 added computer-controlled players.

 In 2026 Elwynor Technologies recovered Zone Raiders II from the MBBSV6 
 version, ported it to Worldgroup 3.2 and The Major BBS v10, retaining support
 for the DOS-based Worldgroup 2. It was made open source.

 This version fixes these bugs of the 1993 release:

 * Tripping over a trip-wire now costs the 10 seconds.
 * Tri-Ox now lasts 60 seconds, not 6.
 * Trying to use an ammunition clip or arrows no longer wastes a round.
 * Idle drones no longer shorten grenade and landmine fuses.
 * A dead decoy no longer reports a dead alarm as well.
 * A retirement with a reduced score is now listed as "Discharged".
 * A "%" in a radio message, or a very long name given to the knife attack,
   can no longer crash the board.
 * Some help and item text now agrees with what the game does.
 * (2.1) A drone that trips a trip-wire now loses the 10 seconds.
 * (2.1) A drone killed by its own exploding gun no longer disarms the drone
   that replaces it.

## LICENSE

 This project is licensed under the AGPL v3. Please see the LICENSE file for
 more details.

## CONTRIBUTING

 We welcome contributions from the community. By contributing, you agree to the
 terms outlined in the CONTRIBUTING file.

## COMPILATION

 This is a Worldgroup 3.2 / Major BBS v10 module. It's compiled using Borland
 C/C++ 5.0 for Worldgroup 3.2. If you have a working Worldgroup 3.2 development
 kit, a simple "make -f MAGZR.MAK" should do it! For Major BBS v10, import this
 project folder in the isv/ subtree of Visual Studio 2026, right click the
 project name and choose build! When ready to build for "release", ensure you
 are building for release.

 This module also supports cross-compilation to the DOS-based Worldgroup 2
 platform using Borland C/C++ 4.52 for DOS. Use the mkv2p.bat file in the
 dev kit to do this: mkv2p MAGZR.  MAGZR.H is generated from Dist/MAGZR.MSG.

## PACKING UP

 The DIST folder includes all of the items that should be packaged up, with
 MAGZR.DLL, in MAGZR-V10.ZIP, MAGZR-WG32.ZIP or MAGZR-WG2.ZIP, with the
 matching FILE_ID file renamed to FILE_ID.DIZ. When unzipped in a Worldgroup or
 Major BBS V10 installation folder, it "installs" the module.

 The WG2 ZIP takes MAGZRU.VIR and MAGZRU.DAT from the DOSDAT folder (copy the
 .VIR for the .DAT), and is the only one that includes GALV3.DLL.
