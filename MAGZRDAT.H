/*****************************************************************************
 *                                                                           *
 *    Zone Raiders II                                                        *
 *                                                                           *
 *    magzrdat.h                                                             *
 *                                                                           *
 *    Zone RAIDERS by Sean Puckett, Codesmiths, Inc. (1989)                  *
 *    Zone Raiders II by Crystal Vision, Inc. and MagiComm, Inc. (1993)      *
 *    Source reconstructed from the 1993 release: Rick Hadsall 2026          *
 *                                                                           *
 * Copyright (C) 2026 Rick Hadsall.  All Rights Reserved.                    *
 *                                                                           *
 * This program is free software: you can redistribute it and/or modify      *
 * it under the terms of the GNU Affero General Public License as published  *
 * by the Free Software Foundation, either version 3 of the License, or      *
 * (at your option) any later version.                                       *
 *                                                                           *
 * This program is distributed in the hope that it will be useful,           *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of            *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the              *
 * GNU Affero General Public License for more details.                       *
 *                                                                           *
 * You should have received a copy of the GNU Affero General Public License  *
 * along with this program. If not, see <https://www.gnu.org/licenses/>.     *
 *                                                                           *
 *****************************************************************************/

/* Record layouts and static tables of the 1993 release.
   Message numbers come from MAGZR.H, which must be included first.            */
#ifndef MAGZRDAT_H
#define MAGZRDAT_H

#define NSLOTS      10          /* inventory slots                          */
#define NSEEN       20          /* floor items a player remembers seeing    */
#define MAXDRONE     8
#define NSIDES       3          /* Alpha, Bravo and the drones              */
#define EDGE        25          /* grid runs from -EDGE to +EDGE            */

typedef struct {                /* inventory slot, 8 bytes                  */
    short item;                 /* 0  item number, -1 = empty               */
    short count;                /* 2  rounds or uses left                   */
    short cond;                 /* 4  condition, percent                    */
    short on;                   /* 6  charge while switched on              */
} ZRSLOT;

typedef struct {                /* player or drone, 224 bytes               */
    char    userid[30];         /* 00 */
    short   offslot;            /* 1e slot being offered for sale           */
    short   knife;              /* 20 slot of the hand weapon, -1 = fist    */
    short   gun;                /* 22 slot of the firearm                   */
    short   stoned;             /* 24 directions wander while set           */
    short   dead;               /* 26 dead; for a drone, respawn countdown  */
    short   firepower;          /* 28 energy gun setting (the "fp" command) */
    short   shop;               /* 2a shop or bar being visited             */
    short   dartband;           /* 2c tracer band planted by an X-dart      */
    short   darttime;           /* 2e tracer life, counted every 10 seconds */
    short   cooloff;            /* 30 seconds before the game may be re-entered */
    short   unk32[3];           /* 32 */
    short   deaf;               /* 38 seconds of deafness left              */
    short   xc;                 /* 3a */
    short   yc;                 /* 3c */
    short   side;               /* 3e 0 Alpha, 1 Bravo, 2 drones            */
    short   timeout;            /* 40 seconds until the player may act      */
    short   ep;                 /* 42 energy                                */
    short   hp;                 /* 44 health                                */
    short   bagged;             /* 46 kills                                 */
    short   shots;              /* 48 */
    short   hits;               /* 4a */
    short   bux;                /* 4c */
    short   look;               /* 4e pending look: range                   */
    short   lookd;              /* 50 pending look: direction, -2 = floor   */
    short   lookrnd;            /* 52 */
    short   offer;              /* 54 price offered                         */
    short   timer56;            /* 56 counts down every second              */
    short   seen[NSEEN];        /* 58 floor items already noticed           */
    short   fast;               /* 80 seconds of speed drug                 */
    short   high;               /* 82 seconds of strength drug              */
    short   roids;              /* 84 seconds of roids (random harm)        */
    short   fatigue;            /* 86 = strain - 5 * stim                   */
    short   strain;             /* 88 accumulated effort                    */
    short   stim;               /* 8a seconds of stimulant                  */
    ZRSLOT  inv[NSLOTS];        /* 8c */
    long    seconds;            /* dc time played                           */
} ZRUSER;

typedef struct {                /* item lying on the grid, 14 bytes         */
    ZRSLOT  s;                  /* 0 */
    short   x, y;               /* 8 */
    short   active;             /* c */
} ZRFLOOR;

typedef struct {                /* live grenade or landmine, 8 bytes        */
    short   x, y;
    short   time;
    short   damage;
} ZRPYRO;

typedef struct {                /* side headquarters, 10 bytes              */
    short   homx, homy;         /* Alpha 0,-10; Bravo 0,10; drones 0,5      */
    short   unk4, unk6;
    short   nply;
} ZRTEAM;

typedef struct {                /* war memorial entry, 48 bytes             */
    char    userid[30];
    short   shots, hits, pct, kills, mins, secs;
    short   fate;               /* index into zrfate                        */
    long    score;
} ZRTOP;                        /* magzrtt.dat holds ten of these           */

/* saved records must keep the 1993 sizes on every platform                  */
typedef char zrusersize[sizeof(ZRUSER) == 224 ? 1 : -1];
typedef char zrtopsize[sizeof(ZRTOP) == 48 ? 1 : -1];

typedef struct {
    char *name;
    short desc;    /* message number                                   */
    short price;   /* -1 ends the table                                */
    short count;   /* rounds or uses when new                          */
    short show;    /* inventory: 0 plain, 1 percent, 2 condition word  */
    short shop;    /* index into zrshop; 99 = not sold                 */
    short flags;   /* 1,16 metal detector odds; 2 free to get, unsellable; 4 never spawns; 8 fixed */
    short ammo;    /* bows and guns: index into the am* tables         */
} ZRITEM;

typedef struct { char *name; short greet; short x, y; } ZRSHOP;
typedef struct { short name; short gun; short knife; } ZRDRONE;   /* name is a message number */

#define NITEMS 58
#define NSHOPS 9

ZRITEM zritem[NITEMS+1]={
    {"Pulsegun",        I0, 10, 0, 2, 0, 1, 0},   /* 0 */
    {"Disruptor",       I1, 50, 0, 2, 0, 1, 0},   /* 1 */
    {"Lasgun",          I2, 110, 0, 2, 0, 1, 0},   /* 2 */
    {"Laser-rifle",     I3, 170, 0, 2, 0, 16, 0},   /* 3 */
    {"Phaser",          I4, 180, 0, 2, 0, 1, 0},   /* 4 */
    {"Plasmagun",       I5, 300, 0, 2, 0, 16, 0},   /* 5 */
    {"Gaussrifle",      I6, 540, 0, 2, 0, 16, 0},   /* 6 */
    {"Medikit",         I7, 35, 3, 0, 3, 1, 0},   /* 7 */
    {"Epak",            I8, 20, 1, 1, 2, 1, 0},   /* 8 */
    {"Powercell",       I9, 135, 0, 1, 2, 1, 0},   /* 9 */
    {"Binoculars",      I10, 85, 0, 2, 2, 1, 0},   /* 10 */
    {"2kx-Grenade",     I11, 5, 1, 2, 1, 1, 0},   /* 11 */
    {"7kx-Grenade",     I12, 15, 1, 2, 1, 1, 0},   /* 12 */
    {"15kx-Grenade",    I13, 30, 1, 2, 1, 16, 0},   /* 13 */
    {"Lm2-Landmine",    I14, 4, 1, 2, 1, 1, 0},   /* 14 */
    {"Lm7-Landmine",    I15, 12, 1, 2, 1, 1, 0},   /* 15 */
    {"Lm15-Landmine",   I16, 24, 1, 2, 1, 16, 0},   /* 16 */
    {"Tri-Ox",          I17, 60, 5, 0, 3, 1, 0},   /* 17 */
    {"Medipak",         I18, 72, 1, 0, 3, 1, 0},   /* 18 */
    {"Bandaids",        I19, 10, 7, 0, 3, 0, 0},   /* 19 */
    {"RF-Detector",     I20, 45, 0, 2, 2, 1, 0},   /* 20 */
    {"WalkieTalkie",    I21, 35, 0, 2, 2, 1, 0},   /* 21 */
    {"Transponder",     I22, 15, 0, 0, 7, 0, 0},   /* 22 */
    {"Scanner",         I23, 68, 0, 2, 7, 1, 0},   /* 23 */
    {"I/R Goggles",     I24, 120, 0, 2, 2, 1, 0},   /* 24 */
    {"Starlite-Scope",  I25, 240, 0, 2, 2, 1, 0},   /* 25 */
    {"Roids",           I26, 75, 1, 0, 4, 0, 0},   /* 26 */
    {"Nucaine",         I27, 230, 2, 0, 4, 0, 0},   /* 27 */
    {"Bloodhype",       I28, 125, 1, 0, 4, 0, 0},   /* 28 */
    {"Stims",           I29, 35, 3, 0, 3, 0, 0},   /* 29 */
    {"Metal-Detector",  I30, 85, 0, 2, 2, 16, 0},   /* 30 */
    {"Decoy",           I31, 28, 0, 2, 2, 1, 0},   /* 31 */
    {"Rocks",           I32, 0, 0, 0, 99, 6, 0},   /* 32 */
    {"Dirt",            I33, 0, 0, 0, 99, 6, 0},   /* 33 */
    {"Bowie",           I34, 9, 0, 2, 5, 1, 0},   /* 34 */
    {"Stiletto",        I35, 24, 0, 2, 5, 1, 0},   /* 35 */
    {"Comblade",        I36, 46, 0, 2, 5, 1, 0},   /* 36 */
    {"Crysknife",       I37, 135, 0, 2, 5, 4, 0},   /* 37 */
    {"Sword",           I38, 52, 0, 2, 5, 16, 0},   /* 38 */
    {"Simple-bow",      I39, 17, 0, 2, 5, 0, 0},   /* 39 */
    {"Compound-bow",    I40, 32, 0, 2, 5, 1, 1},   /* 40 */
    {"Crossbow",        I41, 73, 0, 2, 5, 1, 2},   /* 41 */
    {"Arrows",          I42, 5, 20, 2, 5, 0, 0},   /* 42 */
    {"Bolts",           I43, 6, 12, 2, 5, 1, 0},   /* 43 */
    {"Trip-wire",       I44, 12, 5, 2, 7, 1, 0},   /* 44 */
    {"Alarm",           I45, 30, 0, 2, 7, 1, 0},   /* 45 */
    {"X-dart",          I46, 60, 0, 2, 7, 1, 0},   /* 46 */
    {"Walther-PPK",     I47, 120, 0, 2, 6, 1, 3},   /* 47 */
    {"Baretta-9",       I48, 210, 0, 2, 6, 16, 4},   /* 48 */
    {"Wildey-Long",     I49, 430, 0, 2, 6, 16, 5},   /* 49 */
    {"Mini14",          I50, 350, 0, 2, 6, 16, 6},   /* 50 */
    {"380-clip",        I51, 12, 7, 2, 6, 1, 0},   /* 51 */
    {"9mm-clip",        I52, 13, 15, 2, 6, 1, 0},   /* 52 */
    {"475-clip",        I53, 25, 7, 2, 6, 1, 0},   /* 53 */
    {"Clip-223",        I54, 20, 20, 2, 6, 1, 0},   /* 54 */
    {"Snail-223",       I55, 90, 100, 2, 6, 16, 0},   /* 55 */
    {"Silencer",        I56, 89, 0, 2, 7, 1, 0},   /* 56 */
    {"Wire",            I57, 0, 0, 0, 99, 12, 0},   /* 57 */
    {"",                0, -1, 0, 0, 0, 0, 0},   /* 58 */
};

ZRSHOP zrshop[NSHOPS]={
    {"Guns 'R' Us",            DEP1, -5, -5},
    {"The Blasterman",         DEP2, -5, 5},
    {"Minor's Market",         DEP3, 5, -5},
    {"'Spensive Medics",       DEP4, 5, 5},
    {"The Black Market",       DEP5, 0, 0},
    {"SportsHaven",            DEP6, -7, 0},
    {"Gun'n'Pawn",             DEP7, 7, 0},
    {"Security Specialties",   DEP8, 0, -7},
    {"Kelly's Bar & Grill",    DEP9, 0, 7},
};

ZRDRONE zrdrone[MAXDRONE]={
    {ZRDRN01, 3, 35},   /* Laser-rifle, Stiletto */
    {ZRDRN02, 4, 36},   /* Phaser, Comblade */
    {ZRDRN03, 5, 37},   /* Plasmagun, Crysknife */
    {ZRDRN04, 6, 38},   /* Gaussrifle, Sword */
    {ZRDRN05, 3, 35},   /* Laser-rifle, Stiletto */
    {ZRDRN06, 4, 36},   /* Phaser, Comblade */
    {ZRDRN07, 5, 37},   /* Plasmagun, Crysknife */
    {ZRDRN08, 6, 38},   /* Gaussrifle, Sword */
};

short gunpow[7]={1, 2, 3, 3, 4, 5, 8};   /* energy guns (items 0-6): highest power level */
short gunrng[7]={6, 6, 5, 7, 4, 4, 9};   /* energy guns: range */
short gunep[7]={7, 6, 5, 6, 4, 3, 2};   /* energy guns: energy used per power level */
short gunloud[7]={7, 7, 6, 8, 5, 5, 10};   /* energy guns: loudness at power 1 */
short gunjam[7]={99, 12, 16, 22, 99, 4, 3};   /* energy guns: jams one time in n */
short hhdmg[6]={1, 2, 4, 5, 6, 7};   /* hand weapons (fist, then items 34-38): damage roll */
short hhbrk[6]={0, 2, 8, 3, 0, 3};   /* hand weapons: breaks when the wear roll is below this */
short hhsecs[6]={1, 2, 2, 3, 2, 5};   /* hand weapons: recovery seconds */
short hhhit[6]={40, 70, 55, 46, 60, 70};   /* hand weapons: hits when the roll is at or below this */
short hhwork[6]={2, 5, 4, 7, 3, 15};   /* hand weapons: strain added */
short amdmg[7]={4, 6, 9, 5, 9, 13, 8};   /* bows and guns (item field ammo): extra damage roll */
short amrng[7]={5, 7, 12, 15, 15, 15, 15};   /* bows and guns: range */
short amfall[7]={1, 3, 5, 3, 5, 6, 8};   /* bows and guns: distance subtracted before the miss roll */
short amload[7]={2, 2, 5, 3, 3, 3, 4};   /* bows and guns: reload seconds */
short amsil[7]={0, 0, 0, 1, 2, 0, 0};   /* bows and guns: silencer wear per shot, 0 = cannot be silenced */
short amloud[7]={2, 2, 3, 6, 8, 10, 7};   /* bows and guns: loudness */
short ammis[7]={35, 30, 150, 40, 90, 20, 90};   /* bows and guns: misfires one time in n */
short amcap[7]={1, 1, 1, 7, 15, 7, 90};   /* bows and guns: magazine size */
short dirx[8]={0, 1, 1, 1, 0, -1, -1, -1};   /* x step for N NE E SE S SW W NW */
short diry[8]={-1, -1, 0, 1, 1, 1, 0, -1};   /* y step */
short gaitloud[3]={3, 8, 1};   /* walk, run, crawl: loudness */
short gaitsecs[3]={3, 1, 5};   /* walk, run, crawl: seconds */
short talkloud[3]={4, 12, 2};   /* say, yell, whisper: loudness */
short gaitmax[3]={500, 300, 1000};   /* walk, run, crawl: fatigue limit (doubled when high) */
short gaitwork[3]={1, 4, 0};   /* walk, run, crawl: strain added */
short gaitlook[3]={2, 1, 3};   /* walk, run, crawl: skill at noticing floor items */
short deafsecs[8]={15, 30, 60, 120, 240, 480, 960, 1920};   /* deafness added by very loud sounds */

char *zrammo[7]={
    "arrow",
    "arrow",
    "bolt",
    "bullet",
    "bullet",
    "bullet",
    "bullet"
};
char *zrtired[7]={
    "",
    " Winded",
    " Tired",
    " Fatigued",
    " Exhausted",
    " Faint",
    " Half-dead"
};
char *zrcond[10]={
    "dead",
    "ext. poor",
    "v. poor",
    "poor",
    "marginal",
    "good",
    "v. good",
    "ext. good",
    "new",
    "brand new"
};
char *zrfate[4]={
    "Killed",
    "Retired",
    "A.W.O.L.",
    "Discharged"
};
char *zrcomp[8]={
    "N",
    "NE",
    "E",
    "SE",
    "S",
    "SW",
    "W",
    "NW"
};
char *zrsound[36]={
    "walking",
    "running",
    "crawling",
    "explosions",
    "howls of pain",
    "shrieks...and a body hitting the ground",
    "radio static",
    "pulsegun whine",
    "disruptor static",
    "lasgun fire",
    "laser fire",
    "phaser bursts",
    "plasma crackle",
    "gaussrifle fire",
    "parachute landing",
    "thud",
    "crashing thud",
    "rustling thump",
    "rustling leaves",
    "beeping",
    "metallic click",
    "flapping wings",
    "rustle in the branches",
    "\042oof\042",
    "snapping twig",
    "groan",
    "owl hoot",
    "breeze",
    "wolf howling",
    "creaking",
    "movement",
    "door slam",
    "shockwave",
    "twang",
    "gunfire",
    "alarm"
};
char *zrvolume[14]={
    "Barely audible",
    "Distant",
    "Faint",
    "Quiet",
    "Attenuated",
    "You hear",
    "Distinct",
    "Loud",
    "Very loud",
    "Painfully loud",
    "Deafening",
    "Ear shattering",
    "Concussive",
    "Skull-splitting"
};
char *zrdist[10]={
    "tremendously far away ",
    "very far off ",
    "far away ",
    "fairly far off ",
    "somewhat distant ",
    "distinct ",
    "",
    "near ",
    "very near ",
    "proximal "
};
char *zrvoice[3]={
    "voice",
    "yell",
    "whisper"
};
char *zrsaid[3]={
    "Uttered.\015",
    "Yelled.\015",
    "Whispered.\015"
};
char *zrsndfmt[1]={
    "\033[32m%s %s from the %s.\015\033[37m"
};
char *zrsndhere[1]={
    "\033[32m%s %s.\015\033[37m"
};
char *zrsayfmt[1]={
    "\033[36mA %s%s \042%s\042 from the %s.\015\033[37m"
};
char *zrsayhere[1]={
    "\033[36m%s's %s: \042%s\042\015\033[37m"
};

#endif
