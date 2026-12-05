/*****************************************************************************
 *                                                                           *
 *    Zone Raiders II                                                  v2.1  *
 *                                                                           *
 *    magzr.c                                                                *
 *                                                                           *
 *    Zone RAIDERS by Sean Puckett, Codesmiths, Inc. (1989)                  *
 *    Zone Raiders II by Crystal Vision, Inc. and MagiComm, Inc. (1993)      *
 *    Source reconstructed from the 1993 release: Rick Hadsall 2026          *
 *    WG3.2 and V10 ports: Rick Hadsall December 2026                        *
 *    v2.1 enhanced drones: Rick Hadsall December 2026                       *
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

#include "gcomm.h"
#include "majorbbs.h"
#include "sys\stat.h"
#include "fcntl.h"
#include "magzr.h"
#include "magzrdat.h"

/* A user's substate is the number of the prompt being shown, so the message
   names from MAGZR.H serve as the state names.                             */

/* item numbers */
#define IMEDKIT   7
#define IEPAK     8
#define IPOWCELL  9
#define IBINOC    10
#define IRFD      20
#define IWALKIE   21
#define IIRGOG    24
#define ISTARLT   25
#define IDECOY    31
#define IBOWIE    34
#define IARROWS   42
#define IBOLTS    43
#define IALARM    45
#define ICLIP380  51
#define ICLIP9    52
#define ICLIP475  53
#define ICLIP223  54
#define ISNAIL    55
#define ISILENCR  56
#define IWIRE     57

#define TOPSIZ    (10*sizeof(ZRTOP))
#define uzr(n)    (&zruser[n])
#define isdrone(n) ((n) >= nterms && (n) < nterms+ndrone)

static VOID zrtime(VOID);
static VOID dronetime(VOID);
static SHORT crszr(VOID);
static VOID hupzr(VOID);
static VOID shtzr(VOID);
static VOID setzr(VOID);
static SHORT gtzrus(SHORT n);
static VOID look(SHORT who, SHORT max, SHORT di);
static VOID blast(ZRPYRO *obj);
static VOID outnot(SHORT side, SHORT user);
static SHORT dirfrom(SHORT xc, SHORT yc, SHORT x, SHORT y);
static VOID hdlsnd(SHORT from, SHORT x, SHORT y, SHORT type, SHORT lvl);
static VOID hdlsndu(SHORT from, SHORT type, SHORT lvl);
static VOID inflict(SHORT from, SHORT who, SHORT damg, SHORT scatter);
static SHORT whereinpak(SHORT who, SHORT item);
static SHORT floornext(ZRUSER *who, SHORT start);
static SHORT floorplace(SHORT active, SHORT x, SHORT y);
static VOID drinit(VOID);
static VOID floorseen(SHORT old, SHORT new);
static VOID tellat(SHORT x, SHORT y, SHORT skip);
static VOID inv(VOID);
static VOID cmdget(VOID);
static VOID cmddrop(VOID);
static VOID cmdgive(VOID);
static VOID cmdreload(VOID);
static VOID use(CHAR *what);
static VOID throwit(CHAR *dir, SHORT range, CHAR *what);
static VOID binox(CHAR *dir);
static VOID attack(VOID);
static VOID fire(CHAR *dir, SHORT power);
static VOID lookfloor(SHORT who, SHORT skill);
static CHAR *knifename(ZRUSER *who);
static SHORT gunitem(ZRUSER *who);
static SHORT getdir(CHAR *s);
static VOID blank(ZRUSER *who);
static VOID homespot(ZRUSER *who, SHORT side);
static VOID drinflict(SHORT from, SHORT who, SHORT damg, SHORT scatter);

static struct module modzr={    /* module interface block                   */
    "",                         /*    name used to refer to this module     */
    NULL,                       /*    user logon supplemental routine       */
    crszr,                      /*    input routine if selected             */
    dfsthn,                     /*    status-input routine if selected      */
    NULL,                       /*    "injoth" routine for this module      */
    NULL,                       /*    user logoff supplemental routine      */
    hupzr,                      /*    hangup (lost carrier) routine         */
    NULL,                       /*    midnight cleanup routine              */
    NULL,                       /*    delete-account routine                */
    shtzr                       /*    finish-up (sys shutdown) routine      */
};

static SHORT zrstt;             /* module state number                      */
static DFAFILE *zrbb;           /* saved players                            */
static HMCVFILE zrmb;           /* message file                             */
static SHORT zrcst,ndrone,zrdead;
static SHORT zrenh;             /* SysOp switch: enhanced drones            */
static ZRUSER *zruser;          /* nterms players followed by the drones    */
static ZRUSER *zrptr;           /* current player                           */
static ZRFLOOR *floorob;
static SHORT nfloor,npyro;
static ZRPYRO *grenade,*landmine;
static ZRTOP *ttever,*ttnow;    /* war memorial: saved list and this run    */
static ZRTEAM team[NSIDES];
static SHORT dist;              /* distance found by dirfrom()              */
static SHORT newsub;            /* substate to move to                      */
static SHORT sidecnt;
static SHORT timing;            /* game timer is running                    */
static CHAR sel;                /* first letter typed at a menu             */

/*--------------------------------------------------------------- helpers --*/

static VOID
outcur(SHORT chan)              /* send the buffer to a channel             */
{
    if (chan >= 0 && chan < nterms) {
        prf("\33[1;37m");
        *prfptr=0;
        outprf(chan);
        clrprf();
        *prfptr=0;
        btupmt(chan,':');
    }
}

static VOID
zrclr(VOID)
{
    clrprf();
    *prfptr=0;
}

static SHORT
rnd(SHORT n)                    /* 0 to n-1                                 */
{
    return(n <= 0 ? 0 : abs(rand())%n);
}

static VOID
unequip(SHORT slot)
{
    if (zrptr->gun == slot) {
        zrptr->gun=-1;
    }
    if (zrptr->knife == slot) {
        zrptr->knife=-1;
    }
}

static SHORT
stonedir(ZRUSER *who, SHORT dir)    /* directions wander while stoned       */
{
    if (who->stoned) {
        dir=(dir+rnd(3)-1)&7;
    }
    return(dir);
}

static VOID
weardown(ZRUSER *who)           /* a random item loses condition            */
{
    SHORT s=rnd(NSLOTS);

    if (who->inv[s].item != -1 && who->inv[s].cond > 0) {
        who->inv[s].cond--;
    }
}

static SHORT
fsign(SHORT a)
{
    if (a < 0) {
        return(0);
    }
    return(a > 0 ? 2 : 1);
}

static VOID
setslot(ZRUSER *who, SHORT slot, SHORT item)
{
    who->inv[slot].item=item;
    who->inv[slot].count=zritem[item].count;
    who->inv[slot].on=(item == IWALKIE ? 101 : 0);
    who->inv[slot].cond=100-rnd(11);
}

static SHORT
gtzrus(SHORT n)                 /* n if that player or drone is on the grid */
{
    if (n >= 0 && n < nterms) {
        if (usroff(n)->usrcls <= SUPIPG || usroff(n)->state != zrstt
         || usroff(n)->substt != PLYZR || uzr(n)->dead) {
            return(-1);
        }
        return(n);
    }
    if (isdrone(n) && !uzr(n)->dead) {
        return(n);
    }
    return(-1);
}

static SHORT
gtzrin(SHORT n)                 /* as gtzrus, anywhere in the module        */
{
    if (n >= 0 && n < nterms) {
        if (usroff(n)->usrcls <= SUPIPG || usroff(n)->state != zrstt || uzr(n)->dead) {
            return(-1);
        }
        return(n);
    }
    if (isdrone(n) && !uzr(n)->dead) {
        return(n);
    }
    return(-1);
}

static SHORT
active(ZRUSER *who, SHORT item) /* carrying one that is switched on         */
{
    SHORT s;

    for (s=0; s < NSLOTS; s++) {
        if (who->inv[s].item == item) {
            return(who->inv[s].on > 0);
        }
    }
    return(0);
}

/*------------------------------------------------- distance, sound, speech --*/

static SHORT
dirfrom(SHORT xc, SHORT yc, SHORT x, SHORT y)
{
    SHORT dx=x-xc,dy=y-yc,i;
    LONG sq,root;

    sq=(LONG)(SHORT)(abs(dx)*abs(dx)+abs(dy)*abs(dy));
    if (sq >= 2) {
        root=sq>>1;
        for (i=0; i < 3; i++) {
            root=(sq/root+root)>>1;
        }
        dist=(SHORT)root;
    }
    else {
        dist=(SHORT)sq;
    }
    if (2*abs(dx) <= abs(dy)) {
        return(dy >= 0 ? 4 : 0);
    }
    if (2*abs(dy) <= abs(dx)) {
        return(dx >= 0 ? 2 : 6);
    }
    if (dx >= 0) {
        return(dy >= 0 ? 3 : 1);
    }
    return(dy >= 0 ? 5 : 7);
}

static VOID
hdlsnd(SHORT from, SHORT x, SHORT y, SHORT type, SHORT lvl)
{
    SHORT a,dr,vol;

    zrclr();
    for (a=0; a < nterms; a++) {
        if (a == from || gtzrus(a) == -1) {
            continue;
        }
        dr=dirfrom(uzr(a)->xc,uzr(a)->yc,x,y);
        vol=min(14,max(0,lvl-dist));
        if (!vol--) {
            continue;
        }
        if (uzr(a)->deaf && vol < 10) {
            vol=max(0,vol-4);
        }
        if (dist) {
            prf(zrsndfmt[0],zrvolume[vol],zrsound[vol > 11 ? 32 : type],zrcomp[dr]);
        }
        else {
            prf(zrsndhere[0],zrvolume[vol],zrsound[vol > 11 ? 32 : type]);
        }
        if (vol > 9) {
            outcur(a);
            inflict(-1,a,vol-9,0);
            if (!uzr(a)->deaf) {
                prf("\33[36mYou've become partially deaf!\r\33[37m");
            }
            uzr(a)->deaf+=deafsecs[vol-9];
        }
        outcur(a);
    }
}

static VOID
hdlsndu(SHORT from, SHORT type, SHORT lvl)
{
    hdlsnd(from,uzr(from)->xc,uzr(from)->yc,type,lvl);
}

static VOID
hdlspk(SHORT x, SHORT y, SHORT type, SHORT lvl, CHAR *msg)
{
    SHORT a,dr,vol;

    zrclr();
    for (a=0; a < nterms; a++) {
        if (a == usrnum || gtzrus(a) == -1) {
            continue;
        }
        dr=dirfrom(uzr(a)->xc,uzr(a)->yc,x,y);
        vol=min(9,max(0,lvl-dist));
        if (vol--) {
            if (dist) {
                prf(zrsayfmt[0],zrdist[vol],zrvoice[type],msg,zrcomp[dr]);
            }
            else {
                prf(zrsayhere[0],usaptr->userid,zrvoice[type],msg);
            }
            outcur(a);
        }
    }
    prf("\33[36m%s\33[37m",zrsaid[type]);
    outcur(usrnum);
}

static VOID
tellat(SHORT x, SHORT y, SHORT skip)    /* everyone at a position           */
{
    SHORT a;

    for (a=0; a < nterms; a++) {
        if (gtzrus(a) != -1 && uzr(a)->xc == x && uzr(a)->yc == y && a != skip) {
            outprf(a);
        }
    }
    zrclr();
}

static VOID
tellhere(SHORT skip)
{
    tellat(zrptr->xc,zrptr->yc,skip);
}

static VOID
tellbar(SHORT skip)
{
    SHORT a;

    for (a=0; a < nterms; a++) {
        if (a != skip && usroff(a)->usrcls > SUPIPG && usroff(a)->state == zrstt
         && usroff(a)->substt == BAR) {
            outprf(a);
        }
    }
    zrclr();
}

static VOID
outnot(SHORT side, SHORT skip)  /* everyone not on "side"                   */
{
    SHORT a;

    for (a=0; a < nterms; a++) {
        if (gtzrus(a) != -1 && a != skip && uzr(a)->side != side) {
            outprf(a);
        }
    }
    zrclr();
}

/* radio message: "notside" is the side left out; 100 and up is a walkie-talkie
   channel; -1 also goes to the bar.  RF detectors beep within range/5.        */
static VOID
rfalert(CHAR *msg, SHORT x, SHORT y, SHORT from, SHORT notside, SHORT range)
{
    SHORT a,dr,p,colon;
    CHAR *cp;

    if (notside == -1) {
        prf("%s",msg);          /* 1993 bug fixed: "%" in a message crashed */
        tellbar(from);
    }
    zrclr();
    for (a=0; a < nterms; a++) {
        if (a == from || gtzrus(a) == -1) {
            continue;
        }
        dr=dirfrom(uzr(a)->xc,uzr(a)->yc,x,y)+1;
        if (uzr(a)->side != notside) {
            prf("%s",msg);
            if (range < dist) {         /* weak signal: letters drop out    */
                colon=0;
                for (cp=prfbuf; *cp != '\0'; cp++) {
                    if (*cp == ':') {
                        colon=1;
                    }
                    else if ((UCHAR)*cp > 31 && colon == 1 && rnd(dist) > range) {
                        *cp='*';
                    }
                }
            }
            if (notside < 100
             || ((p=whereinpak(a,IWALKIE)) != -1 && uzr(a)->inv[p].on == notside)) {
                outcur(a);
            }
        }
        zrclr();
        if ((p=whereinpak(a,IRFD)) != -1 && uzr(a)->inv[p].on > 0) {
            if (dist == 0) {
                prf("\33[36mRFD beeps wildly\r\33[37m");
            }
            else if (dist < range && uzr(a)->inv[p].cond/5 > dist) {
                prf("\33[36mRFD beeps %u\r\33[37m",dr);
            }
            else {
                continue;
            }
            outcur(a);
            hdlsndu(a,19,2);
        }
    }
    zrclr();
}

/*--------------------------------------------------------- floor and looks --*/

static SHORT
floornext(ZRUSER *who, SHORT start) /* next item lying where "who" is       */
{
    SHORT i;

    for (i=start; i < nfloor; i++) {
        if (floorob[i].active > 0 && floorob[i].x == who->xc
         && floorob[i].y == who->yc) {
            return(i);
        }
    }
    return(-1);
}

static SHORT
floorfree(VOID)
{
    SHORT i;

    for (i=0; i < nfloor; i++) {
        if (floorob[i].active == 0) {
            return(i);
        }
    }
    return(-1);
}

static SHORT
floorplace(SHORT act, SHORT x, SHORT y)
{
    SHORT i,a,tries;

    if ((i=floorfree()) == -1) {        /* full: reuse one nobody is on     */
        for (tries=0; tries < nfloor; tries++) {
            i=rnd(nfloor);
            for (a=0; a < nterms; a++) {
                if (gtzrus(a) != -1 && uzr(a)->xc == floorob[i].x
                 && uzr(a)->yc == floorob[i].y) {
                    break;
                }
            }
            if (a == nterms) {
                break;
            }
        }
    }
    floorob[i].active=act;
    floorob[i].x=x;
    floorob[i].y=y;
    return(i);
}

static VOID
floordrop(SHORT item, SHORT cond, SHORT count, SHORT on, SHORT x, SHORT y, SHORT act)
{
    SHORT i=floorplace(act,x,y);

    floorob[i].s.item=item;
    floorob[i].s.cond=cond;
    floorob[i].s.count=count;
    floorob[i].s.on=on;
}

static VOID
lookfloor(SHORT who, SHORT skill)
{
    ZRUSER *see;
    SHORT a,i,slot=0,said=0;

    zrclr();
    if (gtzrus(who) == -1) {
        return;
    }
    see=uzr(who);
    for (a=0; a < NSEEN; a++) {
        if ((i=see->seen[a]) != -1) {
            if (!said) {
                prf("\33[36mYou see:\33[37m");
                said=1;
            }
            prf("\33[37m %s",zritem[floorob[i].s.item].name);
        }
    }
    if (said) {
        prf("\r");
    }
    said=0;
    /* 1993 bug fixed: this searched where the current caller stood */
    for (i=floornext(see,0); i != -1; i=floornext(see,i+1)) {
        if (floorob[i].active > 0 && floorob[i].active+rnd(3)-1 < skill) {
            for (a=0; a < NSEEN; a++) {
                if (see->seen[a] == -1) {
                    slot=a;
                }
                if (see->seen[a] == i) {
                    break;
                }
            }
            if (a == NSEEN) {
                if (!said) {
                    prf("\33[36mYou notice:\33[37m");
                    said=1;
                }
                prf("\33[37m %s",zritem[floorob[i].s.item].name);
                see->seen[slot]=i;
            }
        }
    }
    if (said) {
        prf("\r");
    }
    outcur(who);
}

static VOID
look(SHORT who, SHORT max, SHORT di)
{
    ZRUSER *see;
    SHORT a,dir,ms;

    zrclr();
    if (gtzrus(who) == -1) {
        return;
    }
    see=uzr(who);
    if (active(see,IIRGOG)) {
        max+=max/2+1;
        prf("\33[36m..I/R\r\33[37m");
    }
    for (a=0; a < nterms+ndrone; a++) {
        if (gtzrus(a) == -1 || a == who) {
            continue;
        }
        dir=dirfrom(see->xc,see->yc,uzr(a)->xc,uzr(a)->yc);
        ms=max(0,min(9,dist));
        if ((di == -1 || di == dir) && dist+see->lookrnd < max) {
            if (dist) {
                prf("\33[36m> Someone %sto the %s.\r\33[37m",zrdist[10-ms],zrcomp[dir]);
            }
            else {
                prf("\33[36m> %s is here.\r\33[37m",uzr(a)->userid);
            }
            if (who >= 0 && who < nterms) {
                outprf(who);
            }
            else {
                clrprf();
            }
        }
    }
    outcur(usrnum);
}

/*------------------------------------------------------ explosions, damage --*/

static VOID
blast(ZRPYRO *obj)
{
    SHORT a,i,x,y,d=obj->damage,r;

    hdlsnd(-1,obj->x,obj->y,3,d/2+8);
    for (i=0; i < nfloor; i++) {        /* things lying there are scattered */
        if (floorob[i].active > 0 && floorob[i].x == obj->x
         && floorob[i].y == obj->y && rnd(2)) {
            x=obj->x-(d>>1)+rnd(d);
            y=obj->y-(d>>1)+rnd(d);
            floorob[i].s.cond>>=1;
            floorob[i].x=x;
            floorob[i].y=y;
            floorob[i].active=(floorob[i].s.cond ? rnd(5)+1 : 0);
            hdlsnd(-1,x,y,17,2);
        }
    }
    r=d/3;
    for (a=0; a < nterms+ndrone; a++) {
        if (gtzrus(a) != -1) {
            dirfrom(obj->x,obj->y,uzr(a)->xc,uzr(a)->yc);
            if (dist <= r) {
                if (a >= nterms) {
                    drinflict(-1,a,obj->damage-dist*3,r);
                }
                else {
                    inflict(-1,a,obj->damage-dist*3,r);
                }
            }
        }
    }
    obj->damage=0;
}

/* the dead or the badly hit drop what they carry; scatter spreads it */
static VOID
spill(ZRUSER *see, SHORT scatter)
{
    SHORT s,i,x,y,half=0;

    if (scatter) {
        scatter=max(scatter,3);
        if (!(scatter&1)) {
            scatter++;
        }
        half=scatter/2;
    }
    for (s=0; s < NSLOTS; s++) {
        if (see->inv[s].item == -1) {
            continue;
        }
        x=see->xc;
        y=see->yc;
        if (scatter) {
            x=x-half+rnd(scatter);
            y=y-half+rnd(scatter);
            see->inv[s].cond=max(0,see->inv[s].cond-10);
            hdlsnd(-1,x,y,17,2);
        }
        i=floorplace(rnd(5)+1,x,y);
        memmove(&floorob[i].s,&see->inv[s],sizeof(ZRSLOT));
    }
}

static VOID
inflict(SHORT from, SHORT who, SHORT damg, SHORT scatter)
{
    ZRUSER *see,*kil=NULL;
    SHORT hp;

    setmbk(zrmb);
    if (isdrone(who)) {
        drinflict(from,who,damg,scatter);
        rstmbk();
        return;
    }
    if (damg <= 0) {
        rstmbk();
        return;
    }
    if (from >= 0) {
        if (gtzrus(from) == -1) {
            from=-1;
        }
        else {
            kil=uzr(from);
        }
    }
    if (gtzrus(who) == -1) {
        rstmbk();
        return;
    }
    see=uzr(who);
    if (from >= 0) {
        kil->hits++;
    }
    hp=see->hp+(see->high ? 10 : 0);
    weardown(see);
    if (damg > hp) {
        dfaSetBlk(zrbb);
        if (dfaAcqEQ(NULL,see->userid,0)) {
            dfaDelete();
        }
        see->dead=1;
        hdlsndu(who,5,11);
        zrclr();
        prfmsg(YOUDIE);
        btupmt(usrnum,0);
        outcur(who);
        spill(see,scatter);
        prfmsg(scatter ? HEBOOM : HEDIE,see->userid);
        tellat(see->xc,see->yc,who);
        if (from >= 0) {
            prfmsg(YOUKIL,see->userid);
            outcur(from);
            kil->bagged++;
            if (from < nterms) {
                kil->bux+=25;
            }
        }
    }
    else {
        hdlsndu(who,4,rnd(4)+5);
        see->hp-=damg;
        see->timeout=(from >= 0 ? min(kil->timeout,3) : 3);
        see->look=0;
        see->strain+=damg*7;
        prf("\33[31mDmg:\33[33m%d!  \33[32mLeft:\33[33m%d\r\33[37m",damg,see->hp);
        outcur(who);
        if (from >= 0 && from < nterms) {
            kil->bux+=2;
        }
    }
    zrclr();
    rstmbk();
}

/*---------------------------------------------------------------- movement --*/

static SHORT
moveto(SHORT x, SHORT y, SHORT trip)    /* returns seconds lost to a trip-wire */
{
    SHORT a,i,lost=0;

    setmbk(zrmb);
    for (a=0; a < NSEEN; a++) {
        zrptr->seen[a]=-1;
    }
    zrptr->lookrnd=rnd(5)-2;
    zrptr->xc=x;
    zrptr->yc=y;
    prf("\33[36m%s arrives!\r\33[37m",zrptr->userid);
    tellhere(usrnum);
    zrclr();
    for (a=0; a < npyro; a++) {
        if (landmine[a].damage && landmine[a].x == x && landmine[a].y == y) {
            blast(&landmine[a]);
        }
    }
    for (i=floornext(zrptr,0); i != -1; i=floornext(zrptr,i+1)) {
        if (floorob[i].s.item == IALARM && floorob[i].s.on) {
            hdlsnd(-1,x,y,35,floorob[i].s.cond/10+5);
            prf("\33[36mYou set an alarm off!\n\33[37m");
            if (floorob[i].s.count >= 1) {
                floorob[i].s.count--;
            }
            else {
                floorob[i].active=0;
            }
        }
        else if (floorob[i].s.item == IWIRE && trip) {
            hdlsnd(-1,x,y,33,2);
            hdlsndu(usrnum,16,rnd(4)+4);
            inflict(-1,usrnum,rnd(3)+1,0);
            prfmsg(TRIPWIRE);
            lost=10;    /* 1993 bug fixed: the movement timer overwrote this */
            trip=0;
            floorob[i].active=0;
        }
    }
    outcur(usrnum);
    rstmbk();
    return(lost);
}

/*-------------------------------------------------------------- game timer --*/

static VOID
decoy(ZRSLOT *s, SHORT x, SHORT y)
{
    rfalert("\33[36mRF Decoy\r\33[37m",x,y,-1,150,s->cond);
    if (!--s->cond) {
        s->on=0;
    }
}

static VOID
tick(SHORT a, SHORT slow, SHORT regen)  /* one second for one player        */
{
    ZRUSER *tk=uzr(a);
    SHORT s;

    if (tk->deaf && !--tk->deaf) {
        prfmsg(HEARAGN);
        outcur(a);
    }
    if (tk->timeout) {
        tk->timeout--;
        if (tk->fast > 0 && tk->timeout%3 == 1) {
            tk->strain++;
            tk->timeout--;
        }
        if (!tk->timeout) {
            if (tk->look) {
                if (tk->lookd == -2) {
                    lookfloor(a,tk->look);
                    hdlsndu(a,18,2);
                }
                else {
                    look(a,tk->look,tk->lookd);
                }
            }
            tk->look=0;
            prf("\33[1;35mGO!\r\33[37m");
            outcur(a);
        }
    }
    if (tk->strain) {
        tk->strain--;
    }
    tk->fatigue=tk->strain-tk->stim*5;
    if (slow) {                         /* every ten seconds                */
        s=rnd(NSLOTS);
        if (tk->inv[s].item == IDECOY && tk->inv[s].on > 0) {
            decoy(&tk->inv[s],tk->xc,tk->yc);
        }
    }
    if (tk->fast && !--tk->fast) {
        prfmsg(TIMSPB);
        outcur(a);
    }
    if (tk->roids) {
        tk->roids--;
        if (!rnd(25)) {
            prfmsg(TIMROI);
            outcur(a);
            inflict(-1,a,rnd(3)+1,0);
            tk->timeout+=4;
        }
    }
    if (tk->high && !--tk->high) {
        prfmsg(TIMDOWN);
        outcur(a);
    }
    if (tk->stim && !--tk->stim) {
        tk->stoned=0;
        prfmsg(TIMSTIM);
        outcur(a);
    }
    if (slow && tk->darttime) {
        tk->darttime--;
    }
    if (regen && tk->ep < 100) {
        if ((s=whereinpak(a,IPOWCELL)) != -1 && rnd(100) < tk->inv[s].cond) {
            tk->ep++;
        }
        if (tk->ep < 100) {
            tk->ep++;
        }
    }
    tk->seconds++;
}

static VOID
zrtime(VOID)                    /* once a second while anyone is in         */
{
    static SHORT c2,c10;
    SHORT a,i,item,slow,regen;

    setmbk(zrmb);
    if (++c2 >= 2) {
        c2=0;
    }
    regen=(c2 == 0);
    hdlsnd(-1,rnd(51)-25,rnd(51)-25,rnd(10)+21,rnd(4)+2);
    if (++c10 >= 10) {
        c10=0;
        item=rnd(NITEMS);
        if (zritem[item].shop != 4 && !(zritem[item].flags&4)) {
            floordrop(item,rnd(55)+10,rnd(zritem[item].count),0,
                      rnd(51)-25,rnd(51)-25,rnd(9)+1);
        }
    }
    slow=(c10 == 0);
    for (a=0; a < nterms; a++) {
        i=rnd(nfloor);
        if (floorob[i].s.item == IDECOY && floorob[i].s.on > 0) {
            decoy(&floorob[i].s,floorob[i].x,floorob[i].y);
        }
        if (gtzrus(a) != -1) {
            tick(a,slow,regen);
        }
        if (uzr(a)->timer56) {
            uzr(a)->timer56--;
        }
        if (uzr(a)->cooloff) {
            uzr(a)->cooloff--;
        }
    }
    for (i=0; i < npyro; i++) {
        if (grenade[i].damage && !--grenade[i].time) {
            blast(&grenade[i]);
        }
        if (landmine[i].damage && !--landmine[i].time) {
            landmine[i].damage=0;
        }
    }
    rstmbk();
    for (a=0; a < nterms; a++) {
        if (usroff(a)->state == zrstt) {
            timing=1;
            rtkick(1,zrtime);
            return;
        }
    }
    timing=0;
}

static VOID
newgame(VOID)                   /* clear the grid                           */
{
    SHORT a,i;

    for (i=0; i < nfloor; i++) {
        floorob[i].active=0;
    }
    for (i=0; i < npyro; i++) {
        grenade[i].damage=0;
        landmine[i].damage=0;
    }
    for (a=0; a < nterms; a++) {
        if (gtzrin(a) != -1) {
            for (i=0; i < NSEEN; i++) {
                uzr(a)->seen[i]=-1;
            }
        }
    }
}

static VOID
sidesetup(VOID)                 /* where the three headquarters are         */
{
    SHORT s;

    sidecnt=0;
    for (s=0; s < NSIDES; s++) {
        team[s].homx=0;
        team[s].nply=0;
    }
    team[0].homy=-10;
    team[1].homy=10;
    team[2].homy=5;
}

/*------------------------------------------------------------- what's what --*/

static SHORT
knifeitem(ZRUSER *who)
{
    return(who->knife == -1 ? -1 : who->inv[who->knife].item);
}

static CHAR *
knifename(ZRUSER *who)
{
    SHORT i=knifeitem(who);

    return(i == -1 ? "None" : zritem[i].name);
}

static SHORT
gunitem(ZRUSER *who)
{
    return(who->gun == -1 ? -1 : who->inv[who->gun].item);
}

static CHAR *
gunname(ZRUSER *who)
{
    SHORT i=gunitem(who);

    return(i == -1 ? "None" : zritem[i].name);
}

static SHORT
getdir(CHAR *s)
{
    SHORT a;

    for (a=0; a < 8; a++) {
        if (sameas(s,zrcomp[a])) {
            return(a);
        }
    }
    return(-1);
}

static CHAR nschr[]="N0S";
static CHAR wechr[]="W0E";

#define NSCH(y) nschr[fsign(y)],abs(y)
#define WECH(x) wechr[fsign(x)],abs(x)

/*------------------------------------------------------------ status, who --*/

static VOID
shwsta(VOID)
{
    SHORT f=max(0,min(6,zrptr->fatigue/100));

    prf("\r");
    prf("\33[1;36m* Location \33[33m%c%d %c%d  \33[36mLoyalty \33[33m%s\r",
        NSCH(zrptr->yc),WECH(zrptr->xc),zrptr->side ? "Bravo" : "Alpha");
    prf("\33[1;36m* Energy \33[33m%u  \33[36mHealth \33[33m%d%s%s%s%s%s\r",
        zrptr->ep,zrptr->hp,zrtired[f],
        zrptr->fast ? " FAST" : "",zrptr->high ? " HIGH" : "",
        zrptr->stim ? " STIM" : "",zrptr->deaf ? " DEAF" : "");
    prf("\33[1;36m* Firearm \33[33m%s  \33[36mKnife \33[33m%s\r",
        gunname(zrptr),knifename(zrptr));
    prf("\33[1;36m* Bux \33[33m%u  \33[36mBagged \33[33m%u\r",zrptr->bux,zrptr->bagged);
    outcur(usrnum);
    look(usrnum,4,-1);
    lookfloor(usrnum,1);
}

static VOID
shwhlp(VOID)
{
    setmbk(zrmb);
    prfmsg(ZRGHLP);
    outcur(usrnum);
    rstmbk();
}

static VOID
whoply(VOID)
{
    SHORT a,side,n,st;

    setmbk(zrmb);
    prfmsg(BATFLD);
    for (side=0; side < NSIDES; side++) {
        n=0;
        prf("\r");
        switch (side) {
        case 0:
            prf("\33[33mAlpha  \33[37m: ");
            break;
        case 1:
            prf("\r\33[33mBravo  \33[37m: ");
            break;
        default:
            prf("\r\33[33mCharlie\33[37m: ");
            break;
        }
        team[side].nply=0;
        if (side < 2) {
            for (a=0; a < nterms; a++) {
                st=usroff(a)->substt;
                if (usroff(a)->usrcls > SUPIPG && usroff(a)->state == zrstt
                 && (st == PLYZR || st == BAR || (st >= DEPOTM && st <= DSELLIN))
                 && uzr(a)->side == side) {
                    prf(n ? "\33[33m, \33[36m%s" : "\33[36m%s",uacoff(a)->userid);
                    n++;
                    team[side].nply++;
                }
            }
        }
        else {
            for (a=nterms; a < nterms+ndrone; a++) {
                if (!uzr(a)->dead) {
                    prf(n ? "\33[33m, \33[36m%s" : "\33[36m%s",uzr(a)->userid);
                    n++;
                    team[side].nply++;
                }
            }
        }
    }
    prf("\33[37m\r");
    outcur(usrnum);
    rstmbk();
}

/*------------------------------------------------------------ war memorial --*/

static VOID
insttop(ZRTOP *tab, ZRTOP *e)
{
    SHORT i;

    for (i=0; i < 10; i++) {
        if (tab[i].score <= e->score) {
            if (i != 9) {
                memmove(&tab[i+1],&tab[i],(9-i)*sizeof(ZRTOP));
            }
            tab[i]=*e;
            break;
        }
    }
}

static VOID
inst10(SHORT fate)              /* 0 killed, 1 retired, 2 A.W.O.L.          */
{
    static ZRTOP e;

    strcpy(e.userid,usaptr->userid);
    e.kills=zrptr->bagged;
    e.shots=zrptr->shots;
    e.hits=zrptr->hits;
    e.pct=(SHORT)((100L*e.hits)/max(e.shots,1));
    e.secs=(SHORT)(zrptr->seconds%60L);
    e.mins=(SHORT)(zrptr->seconds/60L);
    e.fate=fate;
    e.score=(300L*e.hits)/max(e.shots,1)+1;
    e.score+=(SHORT)(e.kills*250);
    if (e.mins > e.kills) {
        e.score*=(10L*e.kills)/max(e.mins,1)+1;
    }
    if (e.kills*10 > e.hits && fate == 1) {
        e.fate=fate=3;          /* 1993 bug fixed: still listed "Retired"   */
    }
    if (fate > 1) {
        e.score/=3;
    }
    insttop(ttever,&e);
    insttop(ttnow,&e);
}

static VOID
prfwm(ZRTOP *t)
{
    if (t->userid[0] != '\0') {
        prfptr+=sprintf(prfptr,"%-23.23s  %5d  %5d  %3d%%  %5d  %3dm %2ds  %ld (%s)\r",t->userid,
            t->shots,t->hits,t->pct,t->kills,t->mins,t->secs,t->score,zrfate[t->fate]);
    }
}

static VOID
warmem(VOID)
{
    SHORT i;

    setmbk(zrmb);
    prfmsg(WARM1);
    for (i=0; i < 10; i++) {
        prfwm(&ttever[i]);
    }
    prfmsg(WARM2);
    for (i=0; i < 10; i++) {
        prfwm(&ttnow[i]);
    }
    rstmbk();
}

/*--------------------------------------------------------- joining, leaving --*/

static VOID
homespot(ZRUSER *who, SHORT side)
{
    who->xc=team[side].homx+8-rnd(17);
    who->yc=team[side].homy+8-rnd(17);
}

static VOID
blank(ZRUSER *who)
{
    SHORT i;

    for (i=0; i < NSLOTS; i++) {
        who->inv[i].item=-1;
    }
    for (i=0; i < NSEEN; i++) {
        who->seen[i]=-1;
    }
}

static VOID
newply(SHORT side)
{
    SHORT s=side;

    setmbk(zrmb);
    if (side == -1) {
        s=0;
        if (team[0].nply == team[1].nply) {
            s=sidecnt=1-sidecnt;
        }
        else if (team[0].nply > team[1].nply) {
            s=1;
        }
    }
    memset(zrptr,0,sizeof(ZRUSER));
    dfaSetBlk(zrbb);
    if (!dfaAcqEQ(zrptr,usaptr->userid,0)) {
        strncpy(zrptr->userid,usaptr->userid,UIDSIZ);
        blank(zrptr);
        homespot(zrptr,s);
        zrptr->ep=10;
        zrptr->hp=24;
        zrptr->gun=0;
        zrptr->firepower=1;
        setslot(zrptr,0,0);
        zrptr->knife=1;
        setslot(zrptr,1,IBOWIE);
        zrptr->bux=100;
        dfaSetBlk(zrbb);
        dfaInsert(zrptr);
    }
    zrptr->side=s;
    team[s].nply++;
    outcur(usrnum);
    prfmsg(ALYJOI,usaptr->userid);
    outnot(1-s,usrnum);
    prfmsg(ENEJOI,usaptr->userid);
    outnot(s,-1);
    zrclr();
    rstmbk();
}

static VOID
exitgm(SHORT alive)             /* 0 = killed                               */
{
    SHORT side,a,i;

    setmbk(zrmb);
    side=zrptr->side;
    usrptr->crdrat=mmucrr;
    btupmt(usrnum,0);
    inst10(alive ? (team[1-side].nply == 0 ? 1 : 2) : 0);
    dfaSetBlk(zrbb);
    if (dfaAcqEQ(NULL,usaptr->userid,0)) {
        if (alive) {
            dfaUpdate(zrptr);
        }
        else {
            dfaDelete();
        }
    }
    team[side].nply--;
    prfmsg(alive ? ALYQUI : ALYDIE,usaptr->userid);
    outnot(1-side,usrnum);
    prfmsg(alive ? ENEQUI : ENEDIE,usaptr->userid);
    if (team[side].nply == 0 && team[2].nply == 0) {
        prfmsg(HQNPLAY);
    }
    outnot(side,-1);
    prfmsg(ZRP);
    outprf(usrnum);
    zrclr();
    newsub=ZRP;
    for (a=0; a < nterms; a++) {
        if (gtzrus(a) != -1) {
            break;
        }
    }
    if (a == nterms) {
        for (i=0; i < npyro; i++) {
            grenade[i].damage=0;
            landmine[i].damage=0;
        }
    }
    rstmbk();
}

/*------------------------------------------------------------ shops, moves --*/

static VOID
depot(SHORT n)                  /* walk into shop n; 8 is the bar           */
{
    setmbk(zrmb);
    if (n < 0 || n > 8) {
        n=8;
    }
    if (n == 8) {
        prfmsg(ENTRBAR+rnd(3),usaptr->userid);
        tellbar(usrnum);
    }
    hdlsndu(usrnum,31,4);
    prfmsg(zrshop[n].greet);
    newsub=(n == 8 ? BAR : DEPOTM);
    prfmsg(newsub,zrshop[n].name);
    zrptr->shop=n;
    outcur(usrnum);
    rstmbk();
}

static VOID
move(CHAR *where, SHORT gait)   /* gait: 0 walk, 1 run, 2 crawl             */
{
    SHORT d,x,y,i,lost;

    setmbk(zrmb);
    if ((d=getdir(where)) == -1) {
        prf("\33[35mHuh?\r\33[37m");
    }
    else {
        d=stonedir(zrptr,d);
        x=zrptr->xc+dirx[d];
        y=zrptr->yc+diry[d];
        if (x < -EDGE || x > EDGE || y < -EDGE || y > EDGE) {
            prfmsg(BOUNDS);
        }
        else if (gait == 1 && !rnd(zrptr->stoned ? 10 : 25)) {
            hdlsndu(usrnum,16,7);       /* running: tripped                 */
            weardown(zrptr);
            if (!rnd(4)) {
                inflict(-1,usrnum,rnd(2)+1,0);
                zrptr->timeout=5;
            }
            else {
                zrptr->timeout=3;
            }
            zrptr->strain+=25;
            prfmsg(YT+rnd(3),zrptr->timeout);
        }
        else if (zrptr->fatigue > gaitmax[gait]*(zrptr->high > 0 ? 2 : 1)) {
            prfmsg(TOOTIRED);
        }
        else {
            zrptr->strain+=gaitwork[gait];
            hdlsndu(usrnum,gait,gaitloud[gait]);
            lost=moveto(x,y,gait < 2);
            zrptr->timeout=gaitsecs[gait];
            if (active(zrptr,IIRGOG)) {
                zrptr->timeout+=zrptr->timeout/2+1;
            }
            zrptr->timeout+=lost;
            prf("\33[36mAt %c%d %c%d (%u sec)\r\33[37m",NSCH(y),WECH(x),zrptr->timeout);
            outcur(usrnum);
            look(usrnum,4,-1);
            lookfloor(usrnum,gaitlook[gait]);
            for (i=0; i < NSHOPS; i++) {
                if (zrshop[i].x == x && zrshop[i].y == y) {
                    depot(i);
                    zrptr->timeout=0;
                }
            }
        }
    }
    outcur(usrnum);
    rstmbk();
}

static SHORT
cantmove(VOID)
{
    if (zrptr->timeout) {
        prf("\33[31mYou're busy.\r\33[37m");
        outcur(usrnum);
        return(1);
    }
    return(0);
}

static VOID
talk(CHAR *msg, SHORT how)      /* 0 say, 1 yell, 2 whisper                 */
{
    rstrin();
    hdlspk(zrptr->xc,zrptr->yc,how,talkloud[how],msg);
    prf("\33[1;35mGO!\r\33[37m");
    outcur(usrnum);
}

static VOID
radio(CHAR *label, CHAR *msg, SHORT notside, SHORT range)
{
    CHAR buf[300];

    rstrin();
    sprintf(buf,"%.30s: %.255s\r",label,msg);     /* 1993 bug fixed: overran  */
    hdlsndu(usrnum,6,3);
    rfalert(buf,zrptr->xc,zrptr->yc,usrnum,notside,range);
    zrclr();
    prf("\33[36mRadioed.\r\33[1;35mGO!\r\33[37m");
    outcur(usrnum);
}

/*------------------------------------------------------------------ lookups --*/

static SHORT
whereinpak(SHORT who, SHORT item)       /* inventory slot holding an item   */
{
    SHORT s;

    if (gtzrin(who) == -1) {
        catastro("ZR2-B");
    }
    for (s=0; s < NSLOTS; s++) {
        if (uzr(who)->inv[s].item == item) {
            return(s);
        }
    }
    return(-1);
}

static SHORT
getnum(CHAR *what)              /* item number from a (partial) name        */
{
    SHORT i,n=0,found=0;

    for (i=0; zritem[i].price != -1; i++) {
        if (sameto(what,zritem[i].name)) {
            found++;
            n=i;
        }
    }
    return(found == 1 ? n : -1);
}

static SHORT
findinv(CHAR *what, SHORT *slot, SHORT *item)   /* by name or .slot         */
{
    SHORT s;

    if (what[0] == '.') {
        s=what[1]-'0';
        if (s >= 0 && s <= 9 && (*item=zruser[usrnum].inv[s].item) != -1) {
            *slot=s;
            return(1);
        }
        return(0);
    }
    *slot=-1;
    for (s=0; s < NSLOTS; s++) {
        if (zrptr->inv[s].item != -1 && sameto(what,zritem[zrptr->inv[s].item].name)) {
            *slot=s;
            *item=zrptr->inv[s].item;
            return(1);
        }
    }
    return(0);
}

static SHORT
findhere(CHAR *who)             /* the one player here matching a name      */
{
    SHORT a,n=0,found=0;

    for (a=0; a < nterms+ndrone; a++) {
        if (gtzrus(a) != -1 && sameto(who,uzr(a)->userid)
         && uzr(a)->xc == zrptr->xc && uzr(a)->yc == zrptr->yc) {
            found++;
            n=a;
        }
    }
    return(found == 1 ? n : -1);
}

static VOID
floorseen(SHORT old, SHORT new)         /* fix what people here remember    */
{
    SHORT a,i;

    for (a=0; a < nterms; a++) {
        if (gtzrus(a) != -1 && uzr(a)->xc == zrptr->xc && uzr(a)->yc == zrptr->yc) {
            for (i=0; i < NSEEN; i++) {
                if (uzr(a)->seen[i] == old) {
                    uzr(a)->seen[i]=new;
                    break;
                }
            }
        }
    }
}

static VOID
pageuser(VOID)
{
    setmbk(zrmb);
    if (!onsys(margv[1])) {
        prfmsg(PGNOHR,margv[1]);
    }
    else if (usroff(othusn)->state == zrstt) {
        prfmsg(PGINZR,uacoff(othusn)->userid);
    }
    else if (usroff(othusn)->flags&INJOIP) {
        prfmsg(PGISBZ,uacoff(othusn)->userid);
    }
    else if (uzr(othusn)->timer56) {
        prfmsg(PGNOPG,uacoff(othusn)->userid);
    }
    else {
        prfmsg(PGMS,usaptr->userid);
        injoth();
        prfmsg(PGOK,uacoff(othusn)->userid);
        uzr(othusn)->timer56=240;
    }
    rstmbk();
}

/*---------------------------------------------------------------- in a shop --*/

static VOID
backtoshop(VOID)
{
    newsub=DEPOTP;
    prfmsg(newsub,zrshop[zrptr->shop].name);
}

static VOID
catalog(VOID)
{
    SHORT i;

    prfmsg(DCAT);
    for (i=0; zritem[i].price != -1; i++) {
        if (zritem[i].shop == zrptr->shop) {
            prf("\33[33m%4u \33[34m%-14.14s \33[36m%s\r\33[37m",
                zritem[i].price,zritem[i].name,getmsg(zritem[i].desc));
        }
    }
}

static VOID
depzr(VOID)
{
    setmbk(zrmb);
    switch (sel) {
    case '?':
        newsub=DEPOTM;
        prfmsg(newsub,zrshop[zrptr->shop].name);
        break;
    case 'c':
        catalog();
        backtoshop();
        break;
    case 'i':
        inv();
        backtoshop();
        break;
    case 'p':
        newsub=DPUR;
        prfmsg(newsub);
        break;
    case 's':
        if (zrptr->shop == 4) {
            prfmsg(DIBM);
            backtoshop();
        }
        else {
            newsub=DSELLIN;
            prfmsg(newsub);
        }
        break;
    case 'x':
        hdlsndu(usrnum,31,4);
        prfmsg(DRETURN);
        newsub=PLYZR;
        shwsta();
        break;
    default:
        backtoshop();
        break;
    }
    rstmbk();
}

static VOID
purch(VOID)
{
    SHORT n,p;

    setmbk(zrmb);
    if (sameas(margv[0],"c")) {
        catalog();
        prfmsg(DPUR2);
    }
    else {
        if (!sameas(margv[0],"x")) {
            if ((n=getnum(margv[0])) == -1 || zritem[n].shop != zrptr->shop) {
                prfmsg(DNOSTOK,margv[0]);
            }
            else if ((p=whereinpak(usrnum,-1)) == -1) {
                prfmsg(DWFULL,margv[0]);
            }
            else if (zrptr->bux < zritem[n].price) {
                prfmsg(DGYP,margv[0],zritem[n].price,zrptr->bux);
            }
            else {
                setslot(zrptr,p,n);
                zrptr->bux-=zritem[n].price;
                prfmsg(DYOUBUY,zritem[n].name,zritem[n].price,zrptr->bux);
            }
        }
        backtoshop();
    }
    rstmbk();
}

static VOID
sell(VOID)
{
    SHORT slot=-1,item=-1;
    LONG v;

    setmbk(zrmb);
    if (sameas(margv[0],"x")) {
        backtoshop();
    }
    else if (!findinv(margv[0],&slot,&item)) {
        prfmsg(slot < 0 ? DNOGOT : DSW1,margv[0]);
        backtoshop();
    }
    else if (zritem[item].shop == 4) {
        prfmsg(DBM);
        backtoshop();
    }
    else if (zritem[item].flags&2) {
        prfmsg(DNODIRT,zritem[item].name);
        backtoshop();
    }
    else {
        zrptr->offslot=slot;
        v=(SHORT)(zritem[item].price*4)/5;
        if (zritem[item].show > 0) {
            v=v*zrptr->inv[slot].cond/100L;
        }
        if (zritem[item].shop != zrptr->shop) {
            v=v*3L/4L;
        }
        if (zritem[item].count > 1) {
            v=v*zrptr->inv[slot].count/zritem[item].count;
        }
        if (v < 1) {
            v=1;
        }
        zrptr->offer=(SHORT)v;
        newsub=DOFFER;
        prfmsg(newsub,zrptr->offer,zritem[item].name);
    }
    rstmbk();
}

static VOID
offer(VOID)
{
    SHORT slot,item;

    setmbk(zrmb);
    slot=zrptr->offslot;
    item=zrptr->inv[slot].item;
    if (!sameas(margv[0],"x")) {
        if (sameto(margv[0],"yes")) {
            unequip(slot);
            zrptr->inv[slot].item=-1;
            zrptr->bux+=zrptr->offer;
            prfmsg(DACCEPT,zrptr->offer,zritem[item].name,zrptr->bux);
        }
        else {
            prfmsg(DDENY);
        }
    }
    backtoshop();
    rstmbk();
}

/*------------------------------------------------------------------ the bar --*/

static VOID
barwho(VOID)
{
    SHORT a,said=0;

    setmbk(zrmb);
    for (a=0; a < nterms; a++) {
        if (usroff(a)->usrcls > SUPIPG && usroff(a)->state == zrstt
         && usroff(a)->substt == BAR) {
            if (!said) {
                prfmsg(INBAR);
                said=1;
            }
            prf("\33[36m %s\33[37m",uacoff(a)->userid);
        }
    }
    if (said) {
        prfmsg(INBAR2);
    }
    rstmbk();
}

static VOID
barinput(VOID)
{
    setmbk(zrmb);
    if (margc == 0) {
        barwho();
    }
    else if (margc == 1 && (sameas(margv[0],"x") || sameas(margv[0],"exit"))) {
        prfmsg(EXITBAR+rnd(4),usaptr->userid);
        tellbar(usrnum);
        hdlsndu(usrnum,31,4);
        prfmsg(BYBAR,zrshop[zrptr->shop].name);
        newsub=PLYZR;
        shwsta();
    }
    else if (margc == 1 && (sameas(margv[0],"?") || sameas(margv[0],"help"))) {
        prfmsg(BARHELP);
    }
    else if (margc == 1 && sameas(margv[0],"who")) {
        whoply();
    }
    else if (sameas(margv[0],"g")) {
        radio("General",margv[1],-1,100);
    }
    else {
        rstrin();
        prf("\33[36m%s: %s\r\33[37m",usaptr->userid,margv[0]);
        tellbar(usrnum);
        prf("\33[36mSpoken.\r\33[37m");
    }
    rstmbk();
}

/*---------------------------------------------------------- command parser --*/

static VOID
contest(SHORT a)                /* tournament-level player                  */
{
    uzr(a)->hp=24;
    uzr(a)->ep=100;
}

static VOID
band(SHORT item, SHORT badmsg, SHORT okmsg)
{
    SHORT p,c;

    if ((p=whereinpak(usrnum,item)) == -1) {
        prfmsg(item == 22 ? NOTR : DNOTR);
        return;
    }
    c=toupper(margv[1][0])-'A';
    if (c < 0 || c > 25) {
        prfmsg(badmsg);
        return;
    }
    prfmsg(okmsg,c+'A');
    zrptr->inv[p].on=c;
}

static VOID
inpzr(VOID)
{
    SHORT a,p,n;
    CHAR op;

    setzr();
    op=tolower(margv[0][0]);
    if (margc == 0) {
        shwsta();
        return;
    }
    if (sameas(margv[0],"?")) {
        shwhlp();
        return;
    }
    if (sameas(margv[0],"who")) {
        whoply();
        return;
    }
    if (sameas(margv[0],"x")) {
        prfmsg(USEQUIT);
        return;
    }
    if (sameas(margv[0],"quit")) {
        zrptr->cooloff=60;
        exitgm(1);
        return;
    }
    if (cantmove()) {
        return;
    }
    if (!sameas(margv[0],"tune") && op == 't' && strlen(margv[0]) > 1) {
        throwit(margv[0]+1,(SHORT)atol(margv[1]),margc > 2 ? margv[2] : "");
        return;
    }
    if (margc > 1 && op == 'u') {
        use(margv[1]);
        return;
    }
    if (margc == 1) {
        if (sameas(margv[0],"l")) {
            prfmsg(LOOK);
            zrptr->look=8;
            zrptr->lookd=-1;
            zrptr->timeout=5;
        }
        else if (sameas(margv[0],"lh")) {
            prfmsg(LOOKH);
            zrptr->look=12;
            zrptr->lookd=-1;
            zrptr->timeout=15;
        }
        else if (sameas(margv[0],"sr")) {
            prfmsg(SRCH);
            zrptr->look=4;
            zrptr->lookd=-2;
            zrptr->timeout=5;
        }
        else if (sameas(margv[0],"sh")) {
            prfmsg(SRCHH);
            zrptr->look=8;
            zrptr->lookd=-2;
            zrptr->timeout=15;
        }
        else if (sameas(margv[0],"reload")) {
            cmdreload();
        }
        else if (sameas(margv[0],"-creset-") && hasmkey(ZRSUPKEY)) {
            newgame();
            for (a=0; a < nterms; a++) {
                if (a != usrnum && gtzrin(a) != -1) {
                    contest(a);
                    uzr(a)->bux=100;
                    prf("\33[36mYou've been upgraded to contestant.\r\33[37m");
                    outcur(a);
                }
            }
            prf("\33[36mAll players upgraded.\r\33[37m");
            outcur(usrnum);
        }
        else if (sameas(margv[0],"-cbegin-") && hasmkey(ZRSUPKEY)) {
            for (a=0; a < nterms; a++) {
                if (a != usrnum && gtzrin(a) != -1) {
                    contest(a);
                    homespot(uzr(a),uzr(a)->side);
                    usroff(a)->substt=PLYZR;
                    prf("\33[35mTournament play begins NOW! (You have been relocated.)\r\33[37m");
                    outcur(a);
                    zrclr();
                }
            }
            prf("\33[36mGame started.\r\33[37m");
            outcur(usrnum);
        }
        else if (sameas(margv[0],"-depot-") && hasmkey(ZRDEPKEY)) {
            zrptr->bux=3000;
            depot(rnd(9));
        }
        else if (op == 'l') {
            binox(margv[0]+1);
        }
        else if (op == 'i') {
            inv();
        }
        else if (op == 'w' && !sameas(margv[0],"w")) {
            move(margv[0]+1,0);
        }
        else if (op == 'r') {
            move(margv[0]+1,1);
        }
        else if (op == 'c') {
            move(margv[0]+1,2);
        }
        else if (op == 'f') {
            fire(margv[0]+1,zrptr->firepower);
        }
        else {
            move(margv[0],0);
        }
        return;
    }
    if (sameas(margv[0],"t")) {
        talk(margv[1],0);
    }
    else if (sameas(margv[0],"y")) {
        talk(margv[1],1);
    }
    else if (sameas(margv[0],"w")) {
        talk(margv[1],2);
    }
    else if (sameas(margv[0],"g")) {
        radio("General",margv[1],-1,100);
    }
    else if (sameas(margv[0],"l")) {
        radio("Loyal",margv[1],1-zrptr->side,100);
    }
    else if (sameas(margv[0],"r")) {
        if ((p=whereinpak(usrnum,IWALKIE)) == -1) {
            prfmsg(NOHR);
        }
        else {
            radio("Hand",margv[1],zrptr->inv[p].on,45);
        }
    }
    else if (margc == 2 && sameas(margv[0],"fp")) {
        n=(SHORT)atol(margv[1]);
        if (n < 1 || n > 8) {
            prfmsg(FPOOR);
        }
        else {
            prfmsg(FPSET,n);
            zrptr->firepower=n;
        }
    }
    else if (margc == 2 && sameas(margv[0],"tune")) {
        if ((p=whereinpak(usrnum,IWALKIE)) == -1) {
            prfmsg(NOHR);
        }
        else if ((n=(SHORT)atol(margv[1])) < 1 || n > 40) {
            prfmsg(CHOOR);
        }
        else {
            prfmsg(CHSET,n);
            zrptr->inv[p].on=n+100;
        }
    }
    else if (margc == 2 && sameas(margv[0],"band")) {
        band(22,BNOOR,BNSET);
    }
    else if (margc == 2 && sameas(margv[0],"dband")) {
        band(46,BDNOOR,BDNSET);
    }
    else if (margc == 2 && op == 'f') {
        fire(margv[0]+1,(SHORT)atol(margv[1]));
    }
    else if (margc == 2 && sameas(margv[0],"page")) {
        pageuser();
    }
    else if (margc == 2 && op == 'a') {
        attack();
    }
    else if (margc == 2 && sameas(margv[0],"get")) {
        cmdget();
    }
    else if (margc == 2 && sameas(margv[0],"drop")) {
        cmddrop();
    }
    else if ((margc == 3 || margc == 4) && sameas(margv[0],"give")) {
        cmdgive();
    }
    else {
        prf("\33[31mHuh?\r\33[37m");
    }
}

/*------------------------------------------------------------- module entry --*/

static VOID
ply(SHORT side)
{
    SHORT i,x,y;

    setmbk(zrmb);
    do {                        /* the Black Market moves every time        */
        x=rnd(21)-10;
        y=rnd(21)-10;
        zrshop[4].x=x;
        zrshop[4].y=y;
        for (i=0; i < 8; i++) {
            if (i == 4) {
                i++;
            }
            if (zrshop[i].x == x || zrshop[i].y == y) {
                break;
            }
        }
    } while (i < 8);
    newsub=PLYZR;
    prfmsg(newsub);
    newply(side);
    usrptr->crdrat=zrcst*60;    /* the rate is kept in credits per minute   */
    hdlsndu(usrnum,14,5);
    shwsta();
    rstmbk();
}

static VOID
hdlmm(VOID)                     /* main menu                                */
{
    setmbk(zrmb);
    switch (sel) {
    case 'h':
        newsub=ZRH1;
        prfmsg(newsub);
        break;
    case 'p':
        if (!hasmkey(ZRKEY)) {
            prfmsg(NOKEY);
        }
        else if (zruser[usrnum].cooloff) {
            prfmsg(COOLIT,zruser[usrnum].cooloff);
            break;
        }
        else {
            prfmsg(ZRSIDEH);
            whoply();
            newsub=ZRSIDE;
            prfmsg(newsub);
            break;
        }
        newsub=ZRP;
        prfmsg(newsub);
        break;
    case 's':
        prfmsg(ZRSIDEH);
        whoply();
        newsub=ZRP;
        prfmsg(newsub);
        break;
    case 'w':
        warmem();
        newsub=ZRP;
        prfmsg(newsub);
        break;
    case 'x':
        prfmsg(BYENOW);
        btupmt(usrnum,0);
        newsub=0;
        break;
    default:
        newsub=ZRM;
        prfmsg(newsub);
        break;
    }
    rstmbk();
}

static VOID
hdlsid(VOID)                    /* choosing a side                          */
{
    setmbk(zrmb);
    switch (sel) {
    case '\0':
        ply(-1);
        break;
    case 'a':
        ply(0);
        break;
    case 'b':
        ply(1);
        break;
    case 'x':
        newsub=ZRP;
        prfmsg(newsub);
        break;
    default:
        prfmsg(ZRSIVA);
        break;
    }
    rstmbk();
}

static VOID
setzr(VOID)
{
    setmbk(zrmb);
    zrptr=&zruser[usrnum];
}

static SHORT
crszr(VOID)
{
    if (usrnum < 0 || usrnum >= nterms) {
        return(0);
    }
    setzr();
    sel=tolower(margv[0][0]);
    newsub=usrptr->substt;
    switch (usrptr->substt) {
    case 0:
        if (!timing) {
            zrtime();
        }
        memset(zrptr,0,sizeof(ZRUSER));
        newsub=ZRM;
        prfmsg(newsub);
        break;
    case ZRM:
    case ZRP:
        hdlmm();
        break;
    case ZRSIDE:
        hdlsid();
        break;
    case ZRH1: case ZRH2: case ZRH3: case ZRH4: case ZRH5: case ZRH6: case ZRH7:
        if (sel == 'x') {
            newsub=ZRP;
        }
        else {
            newsub++;           /* the help pages are consecutive */
        }
        prfmsg(newsub);
        break;
    case ZRH8:                  /* last help page: credits                  */
        newsub=ZRP;
        prfmsg(newsub);
        break;
    case PLYZR:
        if (zrptr->dead) {
            if (sameas(margv[0],"ok")) {
                exitgm(0);
            }
            else {
                prfmsg(YOURDED);
            }
        }
        else {
            inpzr();
        }
        break;
    case DEPOTM:
    case DEPOTP:
        depzr();
        break;
    case DPUR:
        purch();
        break;
    case DOFFER:
        offer();
        break;
    case DSELLIN:
        sell();
        break;
    case BAR:
        barinput();
        break;
    default:
        newsub=0;
        break;
    }
    usrptr->substt=newsub;
    *prfptr=0;
    outprf(usrnum);
    return(newsub != 0);
}

static VOID
hupzr(VOID)
{
    if (gtzrus(usrnum) != -1) {
        setzr();
        exitgm(1);
    }
}

static VOID
shtzr(VOID)
{
    INT fh;

    clsmsg(zrmb);
    dfaClose(zrbb);
    unlink("magzrtt.dat");
    fh=open("magzrtt.dat",O_CREAT|O_WRONLY|O_BINARY,S_IWRITE|S_IREAD);
    if (fh != -1) {
        write(fh,ttever,TOPSIZ);
        close(fh);
    }
}

VOID EXPORT
init__magzr(VOID)
{
    INT fh;
    SHORT i;

    srand((UINT)time(NULL));
    stzcpy(modzr.descrp,gmdnam("MAGZR.MDF"),MNMSIZ);
    zrstt=register_module(&modzr);
    shocst("Zone Raiders II","(C) Copyright 2026 Elwynor Technologies - www.elwynor.com");
    timing=1;
    zrbb=dfaOpen("magzru.dat",sizeof(ZRUSER),NULL);
    zrmb=opnmsg("magzr.mcv");
    setmbk(zrmb);
    zrcst=numopt(ZRCST,0,500);
    ndrone=numopt(ZRMDRN,1,MAXDRONE);
    zrdead=numopt(ZRDEAD,1,32000);
    zrenh=ynopt(ZRENHDRN);
    nfloor=(nterms+ndrone)*40;
    npyro=(nterms+ndrone)*5;
    floorob=(ZRFLOOR *)alczer(nfloor*sizeof(ZRFLOOR));
    for (i=0; i < nfloor; i++) {
        floorob[i].active=0;
    }
    landmine=(ZRPYRO *)alczer(npyro*sizeof(ZRPYRO));
    grenade=(ZRPYRO *)alczer(npyro*sizeof(ZRPYRO));
    sidesetup();
    zruser=(ZRUSER *)alczer((nterms+ndrone)*sizeof(ZRUSER));
    ttever=(ZRTOP *)alczer(TOPSIZ);
    ttnow=(ZRTOP *)alczer(TOPSIZ);
    fh=open("magzrtt.dat",O_RDONLY|O_BINARY);
    if (fh == 0) {
        catastro("MAGZR: Can't read file 'magzrtt.dat'!");
    }
    if (fh != -1) {
        read(fh,ttever,TOPSIZ);
        close(fh);
    }
    drinit();
    rtkick(10,zrtime);
    rtkick(30,dronetime);
    rstmbk();
}

/*---------------------------------------------------------------- inventory --*/

static VOID
inv(VOID)
{
    static CHAR line[30];
    SHORT s,i,on,cond,count;

    setmem(line,sizeof(line),0);
    prf("\33[36m:-   %u Bux\r\33[37m",zrptr->bux);
    for (s=0; s < NSLOTS; s++) {
        if ((i=zrptr->inv[s].item) == -1) {
            continue;
        }
        prf("\33[36m%c-\33[37m",s+'0');
        on=zrptr->inv[s].on;
        cond=zrptr->inv[s].cond;
        count=zrptr->inv[s].count;
        switch (i) {
        case IRFD: case IIRGOG: case ISTARLT: case IDECOY: case ISILENCR:
            strcpy(line,on ? "ON" : "  ");
            break;
        default:
            strcpy(line,(zrptr->gun == s || zrptr->knife == s) ? "**" : "  ");
            break;
        }
        prf("\33[36m%s %s\33[37m",line,zritem[i].name);
        if (zritem[i].show == 1) {
            prf("\33[36m/%u%%\33[37m",cond);
        }
        else if (zritem[i].show == 2) {
            prf("\33[36m/%s\33[37m",zrcond[cond/11]);
        }
        if (zritem[i].count > 1) {
            prf("\33[36m (%u uses)\r\33[37m",count);
            continue;
        }
        switch (i) {
        case 39: case 40:
            prf(count ? "\33[33m (nocked)\33[37m" : "\33[33m (loose)\33[37m");
            break;
        case 41:
            prf(count ? "\33[33m (loaded)\33[37m" : "\33[33m (empty)\33[37m");
            break;
        case 47: case 48: case 49: case 50:
            prf("\33[36m (%u rds)\33[37m",count);
            break;
        }
        prf("\r");
    }
    outcur(usrnum);
}

static VOID
setpyro(ZRPYRO *p, SHORT time, SHORT dmg)
{
    p->time=time;
    p->x=zrptr->xc;
    p->y=zrptr->yc;
    p->damage=dmg;
}

static VOID
insertg(SHORT dmg)              /* set a grenade                            */
{
    SHORT i;

    setmbk(zrmb);
    for (i=0; i < npyro; i++) {
        if (!grenade[i].damage) {
            setpyro(&grenade[i],10,dmg);
            break;
        }
    }
    if (i == npyro) {
        prfmsg(GRERR);
        outcur(usrnum);
    }
    rstmbk();
}

static VOID
insertm(SHORT dmg)              /* set a landmine                           */
{
    SHORT i;

    setmbk(zrmb);
    for (i=0; i < NSHOPS; i++) {
        if (zrptr->xc == zrshop[i].x && zrptr->yc == zrshop[i].y) {
            break;
        }
    }
    if (i < NSHOPS) {
        prfmsg(LMDEPOT);
        outcur(usrnum);
    }
    else {
        for (i=0; i < npyro; i++) {
            if (!landmine[i].damage) {
                setpyro(&landmine[i],600,dmg);
                break;
            }
        }
        if (i == npyro) {
            prfmsg(LMERR);
            outcur(usrnum);
        }
    }
    rstmbk();
}

static SHORT
minecheck(SHORT cond, SHORT isgren, SHORT dmg)  /* 0 if it went off early   */
{
    static ZRPYRO bad;

    setmbk(zrmb);
    if (rnd(125)-50 > cond) {
        prfmsg(isgren ? GRBLU : LMBLU);
        outcur(usrnum);
        bad.x=zrptr->xc;
        bad.y=zrptr->yc;
        bad.damage=dmg;
        blast(&bad);
        rstmbk();
        return(0);
    }
    rstmbk();
    return(1);
}

static VOID
cmdget(VOID)
{
    SHORT n,p,j,i;

    setmbk(zrmb);
    if ((n=getnum(margv[1])) == -1) {
        prfmsg(GETDNI,margv[1]);
    }
    else if ((p=whereinpak(usrnum,-1)) == -1) {
        prfmsg(GETNR);
    }
    else {
        i=-1;
        if (zritem[n].flags&2) {        /* rocks and dirt: always to hand   */
            setslot(zrptr,p,n);
        }
        else {
            for (j=0; j < NSEEN; j++) {
                if ((i=zrptr->seen[j]) != -1 && floorob[i].s.item == n) {
                    break;
                }
            }
            if (j == NSEEN) {
                prfmsg(GETHNH,usaptr->userid,zritem[n].name);
                tellhere(usrnum);
                prfmsg(GETNH,zritem[n].name);
                zrptr->timeout=5;
                rstmbk();
                return;
            }
            if (zritem[n].flags&8) {
                prfmsg(CANTGET);
                rstmbk();
                return;
            }
            zrptr->inv[p]=floorob[i].s;
            floorob[i].active=0;
            floorseen(i,-1);
        }
        prfmsg(GETHEGOT,usaptr->userid,zritem[n].name);
        tellhere(usrnum);
        prfmsg(GETUGOT,zritem[n].name);
        zrptr->timeout=2;
    }
    rstmbk();
}

static VOID
cmddrop(VOID)
{
    SHORT slot=-1,item=-1,i;

    setmbk(zrmb);
    if (!findinv(margv[1],&slot,&item)) {
        prfmsg(slot == -1 ? PUTDH : PUTW1,margv[1]);
    }
    else {
        if (!(zritem[item].flags&2)) {
            i=floorplace(rnd(3)+1,zrptr->xc,zrptr->yc);
            memmove(&floorob[i].s,&zrptr->inv[slot],sizeof(ZRSLOT));
            floorseen(-1,i);
        }
        zrptr->inv[slot].item=-1;
        unequip(slot);
        prfmsg(DRPHEDRP,usaptr->userid,zritem[item].name);
        tellhere(usrnum);
        prfmsg(DRPUDRP,zritem[item].name);
        zrptr->timeout=1;
    }
    rstmbk();
}

static VOID
cmdgive(VOID)
{
    SHORT slot=-1,item=-1,k,t,p;

    setmbk(zrmb);
    if (!findinv(margv[1],&slot,&item)) {
        prfmsg(slot < 0 ? GVNOGOT : GVW1,margv[1]);
        rstmbk();
        return;
    }
    k=3;                                /* "give x to who" or "give x who"  */
    if (margc < 4 || (t=findhere(margv[3])) == -1) {
        k=2;
        t=findhere(margv[2]);
    }
    if (t < 0 || t >= nterms) {
        prfmsg(GVWHO,margv[k]);
    }
    else if ((p=whereinpak(t,-1)) == -1) {
        prfmsg(GVNS1,usaptr->userid,zritem[item].name);
        outcur(t);
        prfmsg(GVNS2,uacoff(t)->userid);
    }
    else {
        uzr(t)->inv[p]=zruser[usrnum].inv[slot];
        zrptr->inv[slot].item=-1;
        unequip(slot);
        prfmsg(GVOK1,usaptr->userid,zritem[item].name);
        outcur(t);
        prfmsg(GVOK2,uacoff(t)->userid,zritem[item].name);
        outcur(usrnum);
    }
    rstmbk();
}

static VOID
cmdreload(VOID)
{
    SHORT g,item,ammo,src=-1,clip=-1,have,rounds,need;

    setmbk(zrmb);
    if ((g=zrptr->gun) == -1) {
        prfmsg(NORELO);
        rstmbk();
        return;
    }
    item=zrptr->inv[g].item;
    ammo=zritem[item].ammo;
    for (;;) {
        if (item >= 0 && item <= 6) {
            prfmsg(NONEDREL,zritem[item].name);
            break;
        }
        switch (item) {
        case 39: case 40:
            clip=IARROWS;
            break;
        case 41:
            clip=IBOLTS;
            break;
        case 47:
            clip=ICLIP380;
            break;
        case 48:
            clip=ICLIP9;
            break;
        case 49:
            clip=ICLIP475;
            break;
        case 50:
            clip=ISNAIL;
            break;
        }
        src=(clip == -1 ? -1 : whereinpak(usrnum,clip));
        if (src == -1 && clip == ISNAIL) {
            clip=ICLIP223;
            src=whereinpak(usrnum,clip);
        }
        have=zrptr->inv[g].count;
        if (src == -1) {
            prfmsg(NOAMMO,zritem[item].name);
            break;
        }
        if (amcap[ammo] <= have) {
            prfmsg(RELFUL,zritem[item].name);
            break;
        }
        rounds=zrptr->inv[src].count;
        need=amcap[ammo]-have;
        if (!rounds) {                  /* drop an empty clip and look again */
            zrptr->inv[src].item=-1;
            continue;
        }
        if (need >= rounds) {
            need=rounds;
            prfmsg(RELUP,zritem[clip].name);
            zrptr->inv[src].item=-1;
        }
        else {
            zrptr->inv[src].count-=need;
        }
        zrptr->inv[g].count+=need;
        zrptr->timeout=amload[ammo];
        prfmsg(RELOAD,need,zritem[item].name,zrptr->timeout);
        break;
    }
    rstmbk();
}

/*---------------------------------------------------------------- use items --*/

static VOID
toggle(SHORT slot, SHORT onmsg, SHORT offmsg)
{
    prfmsg(zrptr->inv[slot].on ? offmsg : onmsg);
    zrptr->inv[slot].on^=1;
}

static VOID
hurtself(SHORT dmg)
{
    inflict(-1,usrnum,dmg,0);
}

static SHORT
usedrug(SHORT slot)             /* mixing drugs: the dose hurts             */
{
    prfmsg(UDRUGC);
    outcur(usrnum);
    zrptr->inv[slot].item=-1;
    hurtself(rnd(36)+12);
    return(0);
}

static VOID
scanner(SHORT cond)             /* picture of a radio band nearby           */
{
    CHAR cnt[30];
    SHORT c,r,x,y,a,j,k,found;

    if (margc == 2) {
        prfmsg(USCAHOW);
        return;
    }
    c=toupper(margv[2][0])-'A';
    if (c < 0 || c > 25) {
        prfmsg(USCAOOR);
        return;
    }
    r=cond/25+5;
    prf("\33[36m---- SCAN\r\33[37m");
    for (y=zrptr->yc-r; y <= zrptr->yc+r; y++) {
        memset(cnt,0,sizeof(cnt));
        prf(":");
        if (zrptr->yc == y) {
            cnt[r]=10;
        }
        for (a=0; a < nterms; a++) {
            found=0;
            if (gtzrus(a) != -1 && uzr(a)->yc == y) {
                if (uzr(a)->dartband == c && uzr(a)->darttime != 0) {
                    found=1;
                }
                for (j=0; j < NSLOTS; j++) {
                    if (uzr(a)->inv[j].item == 22 && uzr(a)->inv[j].on == c) {
                        found=1;
                    }
                }
            }
            if (found) {
                x=uzr(a)->xc-(zrptr->xc-r);
                if (x >= 0 && x < 2*r+1) {
                    cnt[x]++;
                }
            }
        }
        for (k=0; k < 2*r+1; k++) {
            if (usaptr->scnwid > 40) {
                if (!cnt[k]) {
                    prf("..");
                }
                else {
                    prf("\33[36m%c%c\33[37m",c+'A',cnt[k]+'0');
                }
            }
            else if (!cnt[k]) {
                prf(".");
            }
            else {
                prf("%c",cnt[k]+'0');
            }
        }
        prf("\r");
    }
}

static SHORT
metalsearch(SHORT cond)         /* returns number of things found           */
{
    SHORT i,j,item,found=0,said=0;

    prfmsg(METSRCH);
    for (i=floornext(zrptr,0); i != -1; i=floornext(zrptr,i+1)) {
        for (j=0; j < NSEEN; j++) {
            if (zrptr->seen[j] == i) {
                break;
            }
        }
        if (j != NSEEN || !rnd(3)) {
            continue;
        }
        item=floorob[i].s.item;
        if (((zritem[item].flags&1) && rnd(65) < cond)
         || ((zritem[item].flags&16) && rnd(45) < cond)) {
            for (j=0; j < NSEEN; j++) {
                if (zrptr->seen[j] == -1) {
                    if (!said) {
                        said=METFND;
                        prfmsg(said);
                    }
                    prf("\33[36m %s\33[37m",zritem[item].name);
                    found++;
                    zrptr->seen[j]=i;
                    break;
                }
            }
        }
    }
    if (said) {
        prf("\r");
    }
    return(found);
}

static VOID
use(CHAR *what)
{
    SHORT slot=-1,item=-1,cond,secs=0,s,n,i;

    setmbk(zrmb);
    if (!findinv(what,&slot,&item)) {
        prfmsg(slot < 0 ? USENH : USEW1,what);
        rstmbk();
        return;
    }
    cond=zrptr->inv[slot].cond;
    if (zritem[item].count > 0 && zrptr->inv[slot].count == 0) {
        zrptr->inv[slot].item=-1;
        prfmsg(NOUSE,zritem[item].name);
        rstmbk();
        return;
    }
    switch (item) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6:
    case 39: case 40: case 41: case 47: case 48: case 49: case 50:
        if (zrptr->gun == slot) {
            prfmsg(AUW);
            break;
        }
        zrptr->gun=slot;
        prfmsg(NOWUW,zritem[item].name);
        for (s=0; s < NSLOTS; s++) {    /* the silencer only fits pistols   */
            if (zrptr->inv[s].item == ISILENCR && zrptr->inv[s].on
             && item != 47 && item != 48) {
                zrptr->inv[s].on=0;
                break;
            }
        }
        secs=3;
        break;
    case 34: case 35: case 36: case 37: case 38:
        if (zrptr->knife == slot) {
            prfmsg(AUK);
            break;
        }
        zrptr->knife=slot;
        prfmsg(NOWUK,zritem[item].name);
        secs=3;
        break;
    case IMEDKIT:
        zrptr->hp=min(24,zrptr->hp+zrptr->hp/2+1);
        prfmsg(ZRIMED,zrptr->hp);
        secs=10;
        break;
    case IEPAK:
        zrptr->ep+=(SHORT)(cond*200)/100;
        prfmsg(ZRIEPA,zrptr->ep);
        secs=2;
        break;
    case IPOWCELL:
        prfmsg(ZRIPOW);
        break;
    case IBINOC:
        prfmsg(ZRBINOX);
        break;
    case 11: case 12: case 13:
        n=(item == 11 ? 2 : item == 12 ? 7 : 15);
        hdlsndu(usrnum,20,2);
        prfmsg(ZRGREN);
        if (minecheck(cond,1,n)) {
            insertg(n);
        }
        break;
    case 14: case 15: case 16:
        n=(item == 14 ? 2 : item == 15 ? 7 : 15);
        hdlsndu(usrnum,20,2);
        prfmsg(ZRMINE);
        if (minecheck(cond,0,n)) {
            insertm(n);
        }
        secs=4;
        break;
    case 17:                            /* Tri-Ox                           */
        prfmsg(UTRI);
        zrptr->fast+=60;                /* 1993 bug fixed: gave 6 seconds   */
        secs=2;
        break;
    case 18:                            /* Medipak                          */
        zrptr->strain=max(0,zrptr->strain-150);
        zrptr->hp=min(24,zrptr->hp+15);
        prfmsg(UPAK,zrptr->hp);
        secs=15;
        break;
    case 19:                            /* Bandaids                         */
        if (zrptr->hp >= 12) {
            prfmsg(UBANNO);
            rstmbk();
            return;
        }
        zrptr->hp++;
        zrptr->hp=min(24,zrptr->hp);
        prfmsg(UBAN,zrptr->hp);
        secs=3;
        break;
    case IRFD:
        toggle(slot,URFDON,URFDOFF);
        secs=3;
        break;
    case IWALKIE:
        prfmsg(UWAL);
        break;
    case 22:
        prfmsg(UTRA);
        break;
    case 23:
        scanner(cond);
        if (margc != 2 && toupper(margv[2][0]) >= 'A' && toupper(margv[2][0]) <= 'Z') {
            secs=4;
        }
        break;
    case IIRGOG:
        toggle(slot,UIRGON,UIRGOFF);
        secs=3;
        break;
    case ISTARLT:
        toggle(slot,USTAON,USTAOFF);
        secs=2;
        break;
    case 26:                            /* Roids                            */
        prfmsg(UROI);
        outcur(usrnum);
        zrptr->fast+=120;
        zrptr->roids+=150;
        zrptr->inv[slot].item=-1;
        hurtself(3);
        secs=3;
        break;
    case 27:                            /* Nucaine                          */
        if (!rnd(6)) {
            prfmsg(UNUCOD);
            outcur(usrnum);
            zrptr->inv[slot].item=-1;
            hurtself(500);
        }
        else {
            prfmsg(UNUC);
            n=rnd(40)+30;
            zrptr->fast+=n;
            zrptr->high+=n/2;
            if (zrptr->stim) {
                usedrug(slot);
            }
        }
        secs=7;
        break;
    case 28:                            /* Bloodhype                        */
        secs=30-zrptr->hp+10;
        if (!rnd(3)) {
            prfmsg(UBLOOD);
            outcur(usrnum);
            zrptr->inv[slot].item=-1;
            hurtself(500);
        }
        else {
            zrptr->hp=30;
            zrptr->strain=zrptr->stoned=zrptr->fast=0;
            zrptr->high=zrptr->roids=zrptr->deaf=0;
            prfmsg(UBLO);
        }
        break;
    case 29:                            /* Stims                            */
        if (zrptr->stim > 120) {
            prfmsg(USTI2);
            zrptr->stoned=1;
            zrptr->inv[slot].item=-1;
            outcur(usrnum);
            hurtself(rnd(6)+3);
        }
        else {
            prfmsg(USTI);
        }
        zrptr->stim+=90;
        if (zrptr->high) {
            usedrug(slot);
        }
        break;
    case 30:                            /* Metal-Detector                   */
        if (zrptr->ep < 2) {
            prfmsg(NOEMET);
            break;
        }
        zrptr->ep-=2;
        hdlsndu(usrnum,19,2);
        secs=3+metalsearch(cond);
        break;
    case IDECOY:
    case IALARM:
        hdlsndu(usrnum,20,2);
        if (!cond) {
            prfmsg(item == IDECOY ? UDECDEAD : UALADEAD);
            zrptr->inv[slot].on=0;
            secs=2;
        }
        else {
            if (item == IDECOY) {
                toggle(slot,UDECON,UDECOFF);
            }
            else {
                toggle(slot,UALAON,UALAOFF);
            }
            secs=3;
        }
        break;
    case 44:                            /* Trip-wire                        */
        hdlsndu(usrnum,33,2);
        floordrop(IWIRE,100,5,0,zrptr->xc,zrptr->yc,20);
        prfmsg(TRIPTRAP);
        secs=10;
        break;
    case 46:                            /* X-dart                           */
        prfmsg(HTUDART);
        break;
    case ISILENCR:
        for (i=0; i < NSLOTS; i++) {
            if ((zrptr->inv[i].item == 47 || zrptr->inv[i].item == 48)
             && zrptr->gun == i) {
                toggle(slot,SILON,SILOFF);
                secs=5;
                break;
            }
        }
        if (i == NSLOTS) {
            prfmsg(NTSILWP);
        }
        break;
    default:
        prfmsg(DUNOHOW);
        rstmbk();
        return;         /* 1993 bug fixed: a clip or the arrows lost a round */
    }
    if (!zrptr->dead) {
        n=zritem[item].count;
        if (n > 0) {
            if (zrptr->inv[slot].count != 0) {
                zrptr->inv[slot].count--;
            }
            if (zrptr->inv[slot].count <= 0) {
                if (n > 1) {
                    prf("\33[36m%s: used up.\r\33[37m",zritem[item].name);
                }
                zrptr->inv[slot].item=-1;
            }
        }
        if (secs) {
            zrptr->timeout=secs;
            prf("\33[36m(%u sec)\r\33[37m",secs);
        }
        outcur(usrnum);
    }
    rstmbk();
}

/*----------------------------------------------------------------- fighting --*/

static VOID
throwit(CHAR *dir, SHORT range, CHAR *what)
{
    SHORT d,x,y,i,a,band,slot=-1,item=-1,gone=1;

    setmbk(zrmb);
    if (range < 1 || range > 6) {
        prfmsg(GRBADD);
        rstmbk();
        return;
    }
    if ((d=getdir(dir)) == -1) {
        prfmsg(GRDIR);
        rstmbk();
        return;
    }
    d=stonedir(zrptr,d);
    x=zrptr->xc+range*dirx[d];
    y=zrptr->yc+range*diry[d];
    zrptr->timeout=3;
    if (!strlen(what)) {                /* snatch up a live grenade         */
        for (i=0; i < npyro; i++) {
            if (grenade[i].damage > 0 && zrptr->xc == grenade[i].x
             && zrptr->yc == grenade[i].y) {
                grenade[i].x=x;
                grenade[i].y=y;
                hdlsnd(-1,grenade[i].x,y,15,2);
                prf("\33[33m%s \33[31mthrew something %s!\r\33[37m",usaptr->userid,zrcomp[d]);
                tellhere(usrnum);
                prf("\33[36mThrew a grenade %u to the %s! (3 sec)\r\33[37m",range,zrcomp[d]);
                break;
            }
        }
        if (i == npyro) {
            prfmsg(GRNO);
        }
        rstmbk();
        return;
    }
    if (!findinv(what,&slot,&item)) {
        prfmsg(slot < 0 ? USENH : USEW1,what);
        zrptr->timeout=0;
        rstmbk();
        return;
    }
    switch (item) {
    case 11: case 12: case 13:
        prfmsg(HWTOUGR);
        gone=0;
        break;
    case 32:                            /* Rocks                            */
        hdlsnd(-1,x,y,16,rnd(4)+2);
        break;
    case 46:                            /* X-dart: plants a tracer          */
        gone=0;
        if (range != 1) {
            prfmsg(DART2FAR);
            break;
        }
        for (a=0; a < nterms+ndrone; a++) {
            if (gtzrus(a) != -1 && uzr(a)->xc == x && uzr(a)->yc == y) {
                band=zrptr->inv[slot].on;
                uzr(a)->dartband=band;
                uzr(a)->darttime=zrptr->inv[slot].cond*3;
                zrptr->inv[slot].item=-1;
                prfmsg(YFBUG);
                outcur(a);
                clrprf();
                inflict(usrnum,a,1,0);
                prfmsg(YHUSR,uzr(a)->userid,band+'A');
                break;
            }
        }
        break;
    default:
        hdlsnd(-1,x,y,17,rnd(4)+2);
        break;
    }
    if (gone) {
        unequip(slot);
        zrptr->inv[slot].item=-1;
        if (!(zritem[item].flags&2)) {
            floordrop(item,zrptr->inv[slot].cond,zrptr->inv[slot].count,
                      zrptr->inv[slot].on,x,y,rnd(5)+1);
        }
        prf("\33[33m%s \33[31mthrew something %s!\r\33[37m",usaptr->userid,zrcomp[d]);
        tellhere(usrnum);
        prf("\33[36mThrew %s %u to the %s! (3 sec)\r\33[37m",zritem[item].name,range,zrcomp[d]);
    }
    rstmbk();
}

static VOID
binox(CHAR *dir)
{
    SHORT p,d;

    setmbk(zrmb);
    if ((p=whereinpak(usrnum,IBINOC)) == -1) {
        prfmsg(BXNO);
    }
    else if ((d=getdir(dir)) == -1) {
        prfmsg(BXDIR);
    }
    else {
        d=stonedir(zrptr,d);
        prf("\33[36mLooking %s...(5 sec)\r\33[37m",zrcomp[d]);
        zrptr->timeout=5;
        zrptr->look=zrptr->inv[p].cond/13+7;
        zrptr->lookd=d;
    }
    rstmbk();
}

static VOID
attack(VOID)                    /* hand to hand; target is the rest of line */
{
    CHAR name[40],weapon[30];
    SHORT i,t,k,n,secs,dmg;

    setmbk(zrmb);
    setmem(name,sizeof(name),0);
    for (i=1; i < margc; i++) {
        if (i > 1) {
            strncat(name," ",sizeof(name)-strlen(name)-1);
        }
        /* 1993 bug fixed: a long name overran                              */
        strncat(name,margv[i],sizeof(name)-strlen(name)-1);
    }
    if ((t=findhere(name)) == -1) {
        prfmsg(ATWHO);
    }
    else if (t == usrnum) {
        prfmsg(ATNYOU);
    }
    else {
        if ((k=zrptr->knife) == -1) {
            n=0;
            strcpy(weapon,"Fist");
        }
        else {
            n=zrptr->inv[k].item-33;
            strcpy(weapon,knifename(zrptr));
        }
        zrptr->strain+=hhwork[n];
        zrptr->shots++;
        if (rnd(100)-zrptr->fatigue/35 > hhhit[n]) {
            prfmsg(ATTYOU,usaptr->userid,weapon);
            outprf(t);
            prfmsg(YOUMIS);
            secs=hhsecs[n]/2;
        }
        else if (n > 0 && rnd(100)-(100-zrptr->inv[k].cond)/4 < hhbrk[n]) {
            prfmsg(ATTBRK,usaptr->userid,weapon);
            outprf(t);
            prfmsg(YOUBRK,weapon);
            zrptr->inv[k].item=-1;
            zrptr->knife=-1;
            secs=hhsecs[n]/2;
        }
        else {
            dmg=rnd(hhdmg[n])+1;
            prfmsg(ATTHIT,usaptr->userid,weapon);
            outcur(t);
            zrclr();
            inflict(usrnum,t,dmg,0);
            prfmsg(YOUHIT);
            secs=hhsecs[n]+rnd(3)-1;
        }
        if (secs) {
            zrptr->timeout=secs;
            prf("\33[36m(%d sec)\r\33[37m",secs);
        }
        else {
            prf("\33[1;35mGO!\r\33[37m");
        }
    }
    rstmbk();
}

static VOID
fireenergy(SHORT g, CHAR *dir, SHORT power)
{
    SHORT need,bonus=0,d,a;

    if (gunpow[g] < power || power < 1) {
        prfmsg(FENERGY,gunpow[g]);
        outcur(usrnum);
        return;
    }
    need=power*gunep[g];
    if (active(zrptr,ISTARLT)) {
        need+=2;
        prf("\33[36m..Starlite\r\33[37m");
        bonus=2;
    }
    if (zrptr->ep < need) {
        hdlsndu(usrnum,20,2);
        prfmsg(NEEDNRG,need);
        outcur(usrnum);
        return;
    }
    if ((d=getdir(dir)) == -1) {
        prfmsg(FDIR);
        outcur(usrnum);
        return;
    }
    d=stonedir(zrptr,d);
    zrptr->shots++;
    if (!rnd(gunjam[g])) {
        hdlsndu(usrnum,20,2);
        zrptr->timeout=1;
        prfmsg(FJAM);
        outcur(usrnum);
        return;
    }
    zrptr->ep-=need;
    prf("\33[35mFire-%u!\r\33[37m",need);
    if (rnd(125)-50 > zrptr->inv[zrptr->gun].cond) {
        prfmsg(FFIZ);
        if (!rnd(4)) {
            prfmsg(FBOOM,zritem[g].name);
            outcur(usrnum);
            inflict(-1,usrnum,rnd(3),2);
            zrptr->inv[zrptr->gun].item=-1;
            zrptr->gun=-1;
        }
        zrptr->timeout=1;
        outcur(usrnum);
        return;
    }
    outcur(usrnum);
    hdlsndu(usrnum,g+7,gunloud[g]+power-1);
    for (a=0; a < nterms+ndrone; a++) {
        if (gtzrus(a) != -1 && a != usrnum
         && dirfrom(zrptr->xc,zrptr->yc,uzr(a)->xc,uzr(a)->yc) == d
         && dist > 0 && gunrng[g]+bonus > dist) {
            inflict(usrnum,a,power,0);
        }
    }
    zrptr->timeout=1;
    zrclr();
}

static VOID
fire(CHAR *dir, SHORT power)
{
    static CHAR gname[30];
    SHORT g,slot,cond,count,am,hit=0,d,secs,target,best,snd,loud,a,p,s;

    setmbk(zrmb);
    setmem(gname,sizeof(gname),0);
    if ((g=gunitem(zrptr)) == -1) {
        prfmsg(FNOW);
        outcur(usrnum);
        rstmbk();
        return;
    }
    if (g <= 6) {
        fireenergy(g,dir,power);
        rstmbk();
        return;
    }
    slot=zrptr->gun;
    cond=zrptr->inv[slot].cond;
    count=zrptr->inv[slot].count;
    strcpy(gname,zritem[g].name);
    am=zritem[g].ammo;
    if ((d=getdir(dir)) == -1) {
        prfmsg(FDIR);
        outcur(usrnum);
        rstmbk();
        return;
    }
    d=stonedir(zrptr,d);
    if (count == 0) {
        prfmsg(URELOAD,gname);
        outcur(usrnum);
        rstmbk();
        return;
    }
    snd=(am < 3 ? 33 : 34);
    loud=0;             /* 1993: not set at all after a misfire             */
    target=-1;
    if (!rnd(ammis[am])) {
        prfmsg(MISFIRE,gname);
        secs=2;
    }
    else {
        prf("\33[35mFire!\r\33[37m");
        loud=amloud[am];
        zrptr->shots++;
        secs=1;
        best=9999;
        for (a=0; a < nterms+ndrone; a++) {
            if (a != usrnum && gtzrus(a) != -1
             && dirfrom(zrptr->xc,zrptr->yc,uzr(a)->xc,uzr(a)->yc) == d
             && dist > 0 && dist < best) {
                best=dist;
                target=a;
            }
        }
        if (active(zrptr,ISTARLT) && zrptr->ep >= 2) {
            best=(SHORT)(best*2)/3;
            zrptr->ep-=2;
            prf("\33[36m..Starlite\r\33[37m");
        }
        if (active(zrptr,IIRGOG)) {
            best=(SHORT)(best*2)/3;
        }
        if (target != -1 && amrng[am] > best) {
            s=best-amfall[am]+zrptr->fatigue/75+cond/40;
            if (s > 0) {
                if (rnd(5) > s) {
                    hit=rnd(amdmg[am]);
                }
            }
            else if (rnd(9)) {
                hit=rnd(amdmg[am])+1;
            }
        }
    }
    if (amsil[am] > 0 && (p=whereinpak(usrnum,ISILENCR)) != -1 && zrptr->inv[p].on > 0) {
        /* 1993 bug fixed: the wear table was indexed by inventory slot */
        if (zrptr->inv[p].cond < amsil[am]) {
            prfmsg(NOSIL);
            zrptr->inv[p].item=-1;
        }
        else {
            zrptr->inv[p].cond-=amsil[am];
            loud=max(0,loud-5);
        }
    }
    if (!--count) {
        prf("\33[31mTime to reload...\r\33[37m");
    }
    zrptr->inv[slot].count=count;
    outcur(usrnum);
    if (hit) {
        prf("\33[31mHit by a %s!\r\33[37m",zrammo[am]);
        outcur(target);
        inflict(usrnum,target,hit,0);
        zrclr();
    }
    if (loud) {
        hdlsndu(usrnum,snd,loud);
    }
    zrptr->timeout=secs;
    if (secs > 0) {
        prf("\33[36m(%u sec)\r\33[37m",secs);
    }
    outcur(usrnum);
    zrclr();
    rstmbk();
}

/*------------------------------------------------------------------ drones --*/
/*
 * Computer players live in zruser[] after the real channels.  In ZRUSER,
 * "bux" is 0 while a drone is running home and non-zero when it will fight,
 * "firepower" is its fire power and "dead" counts down to its return.
 */

static SHORT rallyx,rallyy;     /* where hurt drones go to recover          */

#define NDRGUNS  14             /* weapons an enhanced drone may be issued  */
#define MAXSPARE 3              /* ammunition it will carry besides the gun */

static SHORT drguns[NDRGUNS]={0,1,2,3,4,5,6,39,40,41,47,48,49,50};

static SHORT
drfits(SHORT g, SHORT item)     /* is "item" ammunition for weapon "g"?     */
{
    switch (g) {
    case 39: case 40:
        return(item == IARROWS);
    case 41:
        return(item == IBOLTS);
    case 47:
        return(item == ICLIP380);
    case 48:
        return(item == ICLIP9);
    case 49:
        return(item == ICLIP475);
    case 50:
        return(item == ISNAIL || item == ICLIP223);
    }
    return(0);
}

static SHORT
drclip(SHORT g)                 /* the ammunition a drone is issued         */
{
    switch (g) {
    case 39: case 40:
        return(IARROWS);
    case 41:
        return(IBOLTS);
    case 47:
        return(ICLIP380);
    case 48:
        return(ICLIP9);
    case 49:
        return(ICLIP475);
    }
    return(ICLIP223);
}

static SHORT
drspare(ZRUSER *drn, SHORT g)   /* slot of ammunition with rounds left      */
{
    SHORT s;

    for (s=0; s < NSLOTS; s++) {
        if (drfits(g,drn->inv[s].item) && drn->inv[s].count > 0) {
            return(s);
        }
    }
    return(-1);
}

static SHORT
drspares(ZRUSER *drn, SHORT g)  /* how many of those it carries             */
{
    SHORT s,n=0;

    for (s=0; s < NSLOTS; s++) {
        if (drfits(g,drn->inv[s].item) && drn->inv[s].count > 0) {
            n++;
        }
    }
    return(n);
}

static VOID
drarm(ZRUSER *drn)              /* any weapon, loaded, with one spare       */
{
    SHORT g=drguns[rnd(NDRGUNS)];

    setslot(drn,0,g);
    if (g <= 6) {
        return;
    }
    drn->inv[0].count=amcap[zritem[g].ammo];
    setslot(drn,2,drclip(g));
    if ((g == 47 || g == 48) && !rnd(3)) {
        setslot(drn,3,ISILENCR);        /* some pistols come silenced       */
        drn->inv[3].on=1;
    }
}

static VOID
drrestock(ZRUSER *drn)          /* back at base: full gun and a full spare  */
{
    SHORT g,s;

    if ((g=gunitem(drn)) <= 6) {
        return;
    }
    drn->inv[drn->gun].count=amcap[zritem[g].ammo];
    for (s=0; s < NSLOTS; s++) {        /* throw out the empties            */
        if (drfits(g,drn->inv[s].item) && drn->inv[s].count <= 0) {
            drn->inv[s].item=-1;
        }
    }
    if ((s=drspare(drn,g)) != -1) {
        if (drn->inv[s].count < zritem[drn->inv[s].item].count) {
            drn->inv[s].count=zritem[drn->inv[s].item].count;
        }
        return;
    }
    for (s=0; s < NSLOTS; s++) {
        if (drn->inv[s].item == -1) {
            setslot(drn,s,drclip(g));
            return;
        }
    }
}

static SHORT
drdry(ZRUSER *drn)              /* a bow or firearm with nothing to shoot   */
{
    SHORT g=gunitem(drn);

    return(g > 6 && drn->inv[drn->gun].count <= 0 && drspare(drn,g) == -1);
}

static SHORT
drreload(SHORT who)             /* 1 if the drone spent this turn reloading */
{
    ZRUSER *drn=uzr(who);
    SHORT g=gunitem(drn),am,src,need;

    if (g <= 6 || drn->inv[drn->gun].count > 0
     || (src=drspare(drn,g)) == -1) {
        return(0);
    }
    am=zritem[g].ammo;
    need=min(amcap[am],drn->inv[src].count);
    drn->inv[drn->gun].count=need;
    drn->inv[src].count-=need;
    if (drn->inv[src].count <= 0) {
        drn->inv[src].item=-1;
    }
    drn->timeout=amload[am];
    hdlsndu(who,20,2);
    return(1);
}

static SHORT
drgather(SHORT who)             /* pick up ammunition lying here: seconds   */
{
    ZRUSER *drn=uzr(who);
    SHORT g=gunitem(drn),i,p,item,secs=0;

    if (g <= 6) {
        return(0);
    }
    for (i=floornext(drn,0); i != -1; i=floornext(drn,i+1)) {
        item=floorob[i].s.item;
        if (!drfits(g,item) || floorob[i].s.count <= 0
         || drspares(drn,g) >= MAXSPARE || (p=whereinpak(who,-1)) == -1) {
            continue;
        }
        drn->inv[p]=floorob[i].s;
        floorob[i].active=0;
        floorseen(i,-1);
        setmbk(zrmb);
        zrclr();
        prfmsg(GETHEGOT,drn->userid,zritem[item].name);
        tellat(drn->xc,drn->yc,who);
        zrclr();
        rstmbk();
        secs=2;
    }
    return(secs);
}

static VOID
drname(ZRUSER *drn, SHORT who)
{
    strncpy(drn->userid,rawmsg(zrdrone[who-nterms].name),UIDSIZ);
    blank(drn);
}

static VOID
drinit(VOID)
{
    ZRUSER *drn;
    SHORT a;

    rallyx=rnd(50)-25;
    rallyy=rnd(50)-25;
    for (a=nterms; a < nterms+ndrone; a++) {
        drn=uzr(a);
        memset(drn,0,sizeof(ZRUSER));
        setmbk(zrmb);
        drname(drn,a);
        homespot(drn,2);
        drn->ep=100;
        drn->hp=24;
        drn->gun=0;
        drn->firepower=4;
        setslot(drn,0,zrdrone[a-nterms].gun);
        drn->knife=1;
        setslot(drn,1,zrdrone[a-nterms].knife);
        if (zrenh) {
            drarm(drn);
        }
        drn->bux=100;
        drn->side=2;
        team[2].nply++;
        rstmbk();
    }
}

static VOID
drspawn(SHORT who, SHORT killer)        /* replace a dead drone             */
{
    ZRUSER *drn=uzr(who);

    memset(drn,0,sizeof(ZRUSER));
    setmbk(zrmb);
    drname(drn,who);
    drn->xc=rnd(50)-25;
    drn->yc=rnd(50)-25;
    drn->ep=20;
    drn->hp=24;
    drn->gun=0;
    drn->firepower=rnd(4)+1;
    setslot(drn,0,rnd(7));
    drn->knife=1;
    setslot(drn,1,rnd(5)+IBOWIE);
    if (zrenh) {
        drarm(drn);
    }
    drn->bux=1;
    drn->side=2;
    drn->dead=zrdead;
    team[2].nply--;
    prfmsg(ENEDIE,drn->userid);
    if (team[2].nply == 0) {
        prfmsg(HQNCTD);
    }
    outnot(-1,killer);
    clrprf();
    rstmbk();
}

static SHORT
drarrive(SHORT x, SHORT y, SHORT who)   /* returns seconds lost there       */
{
    ZRUSER *drn=uzr(who);
    SHORT i,secs=0;

    for (i=0; i < NSEEN; i++) {
        drn->seen[i]=-1;
    }
    drn->lookrnd=rnd(5)-2;
    drn->xc=x;
    drn->yc=y;
    prf("\33[36m%s arrives!\r\33[37m",drn->userid);
    tellat(drn->xc,drn->yc,-1);
    zrclr();
    for (i=0; i < npyro; i++) {
        if (landmine[i].damage && landmine[i].x == x && landmine[i].y == y) {
            blast(&landmine[i]);
        }
    }
    if (drn->dead) {
        return(0);
    }
    /* 1993 bug fixed: this searched the floor where the last caller stood */
    for (i=floornext(drn,0); i != -1; i=floornext(drn,i+1)) {
        if (floorob[i].s.item == IALARM && floorob[i].s.on) {
            hdlsnd(-1,x,y,35,floorob[i].s.cond/10+5);
            if (floorob[i].s.count >= 1) {
                floorob[i].s.count--;
            }
            else {
                floorob[i].active=0;
            }
        }
        else if (floorob[i].s.item == IWIRE) {
            hdlsnd(-1,x,y,33,2);
            hdlsndu(who,16,rnd(4)+4);
            inflict(-1,who,rnd(3)+1,0);
            floorob[i].active=0;
            if (drn->dead) {
                return(0);
            }
            secs+=10;
        }
    }
    if (zrenh) {
        secs+=drgather(who);
    }
    return(secs);
}

static VOID
drstep(CHAR *where, SHORT who, SHORT gait)
{
    ZRUSER *drn=uzr(who);
    SHORT d,x,y,lost;

    if ((d=getdir(where)) == -1) {
        return;
    }
    d=stonedir(drn,d);          /* 1993 bug fixed: used the last caller     */
    x=drn->xc+dirx[d];
    y=drn->yc+diry[d];
    if (x < -EDGE || x > EDGE || y < -EDGE || y > EDGE) {
        return;
    }
    hdlsndu(who,0,gaitloud[gait]);
    lost=drarrive(x,y,who);
    if (drn->dead) {
        return;
    }
    drn->timeout=gaitsecs[gait];
    drn->timeout+=drn->timeout/2+1;
    /* 1993 bug fixed: the time lost to a trip-wire was overwritten here    */
    drn->timeout+=lost;
}

static VOID
drwander(SHORT who)             /* head for the rally point and heal        */
{
    ZRUSER *drn=uzr(who);
    SHORT d;

    if (drn->xc == rallyx && drn->yc == rallyy) {
        drn->bux=1;
        drn->hp=24;
        drn->timeout=15;
        if (zrenh) {
            drrestock(drn);
        }
        return;
    }
    d=dirfrom(drn->xc,drn->yc,rallyx,rallyy);
    drstep(zrcomp[d],who,rnd(3));
}

static VOID
drenergy(SHORT g, CHAR *dir, SHORT power, SHORT who)
{
    ZRUSER *drn=uzr(who);
    SHORT need,bonus=0,d,a;

    if (gunpow[g] < power || power < 1) {
        power=gunpow[g];
    }
    need=power*gunep[g];
    if (active(drn,ISTARLT)) {
        need+=2;
        bonus=2;
    }
    if (drn->ep < need) {
        hdlsndu(who,20,2);
        return;
    }
    if ((d=getdir(dir)) == -1) {
        return;
    }
    drn->shots++;
    if (!rnd(gunjam[g])) {
        hdlsndu(who,20,2);
        drn->timeout=1;
        return;
    }
    drn->ep-=need;
    if (rnd(125)-50 > drn->inv[drn->gun].cond) {
        if (!rnd(4)) {
            /* 1993 bug fixed: if the blast killed the drone, its
               replacement lost its new weapon                          */
            drn->inv[drn->gun].item=-1;
            drn->gun=-1;
            inflict(-1,who,rnd(3),2);
        }
        if (!drn->dead) {
            drn->timeout=1;
        }
        return;
    }
    hdlsndu(who,g+7,gunloud[g]+power-1);
    for (a=0; a < nterms+ndrone; a++) {
        if (gtzrus(a) != -1 && a != who
         && dirfrom(drn->xc,drn->yc,uzr(a)->xc,uzr(a)->yc) == d
         && dist > 0 && gunrng[g]+bonus > dist) {
            inflict(who,a,power,0);
        }
    }
    drn->timeout=1;
    zrclr();
}

/* Bows and firearms.  The 1993 release only ever gave drones energy guns, so
   this is reached only with enhanced drones switched on.                     */
static VOID
drshoot(SHORT g, CHAR *dir, SHORT who)
{
    ZRUSER *drn=uzr(who);
    SHORT slot,cond,count,am,hit=0,d,secs,target,best,snd,loud,a,p,s;

    slot=drn->gun;
    cond=drn->inv[slot].cond;
    count=drn->inv[slot].count;
    am=zritem[g].ammo;
    if ((d=getdir(dir)) == -1 || count == 0) {
        return;
    }
    snd=(am < 3 ? 33 : 34);
    loud=0;             /* 1993: not set at all after a misfire             */
    target=-1;
    if (!rnd(ammis[am])) {
        hdlsndu(who,10,2);
        secs=2;
    }
    else {
        loud=amloud[am];
        drn->shots++;
        secs=1;
        best=9999;
        for (a=0; a < nterms+ndrone; a++) {
            if (a != who && gtzrus(a) != -1
             && dirfrom(drn->xc,drn->yc,uzr(a)->xc,uzr(a)->yc) == d
             && dist > 0 && dist < best) {
                best=dist;
                target=a;
            }
        }
        if (active(drn,ISTARLT) && drn->ep >= 2) {
            best=(SHORT)(best*2)/3;
            drn->ep-=2;
        }
        if (active(drn,IIRGOG)) {
            best=(SHORT)(best*2)/3;
        }
        if (target != -1 && amrng[am] > best) {
            s=best-amfall[am]+drn->fatigue/75+cond/40;
            if (s > 0) {
                if (rnd(5) > s) {
                    hit=rnd(amdmg[am]);
                }
            }
            else if (rnd(9)) {
                hit=rnd(amdmg[am])+1;
            }
        }
    }
    if (amsil[am] > 0 && (p=whereinpak(who,ISILENCR)) != -1 && drn->inv[p].on > 0) {
        /* 1993 bug fixed: the wear table was indexed by inventory slot */
        if (drn->inv[p].cond < amsil[am]) {
            drn->inv[p].item=-1;
        }
        else {
            drn->inv[p].cond-=amsil[am];
            loud=max(0,loud-5);
        }
    }
    /* 1993 bug fixed: the count was only saved once it reached zero        */
    drn->inv[slot].count=count-1;
    if (hit) {
        prf("\33[31mHit by a %s!\r\33[37m",zrammo[am]);
        outcur(target);
        zrclr();
        inflict(who,target,hit,0);
        zrclr();
    }
    if (loud) {
        hdlsndu(who,snd,loud);
    }
    if (secs > 0) {
        drn->timeout+=secs;
    }
    zrclr();
}

static VOID
drfire(CHAR *dir, SHORT power, SHORT who)
{
    SHORT g;

    if ((g=gunitem(uzr(who))) == -1) {
        return;
    }
    if (g <= 6) {
        drenergy(g,dir,power,who);
    }
    else {
        drshoot(g,dir,who);
    }
}

static VOID
drattack(SHORT t, SHORT who)
{
    ZRUSER *drn=uzr(who);
    CHAR weapon[30];
    SHORT k,n,secs,dmg;

    setmbk(zrmb);
    if (t != who) {
        if ((k=drn->knife) == -1) {
            n=0;
            strcpy(weapon,"Fist");
        }
        else {
            n=drn->inv[k].item-33;
            strcpy(weapon,knifename(drn));
        }
        drn->strain+=hhwork[n];
        drn->shots++;
        if (rnd(100)-drn->fatigue/35 > hhhit[n]) {
            prfmsg(ATTYOU,drn->userid,weapon);
            outprf(t);
            secs=hhsecs[n]/2;
        }
        else if (n > 0 && rnd(100)-(100-drn->inv[k].cond)/4 < hhbrk[n]) {
            prfmsg(ATTBRK,drn->userid,weapon);
            outprf(t);
            drn->inv[k].item=-1;
            drn->knife=-1;
            secs=hhsecs[n]/2;
        }
        else {
            dmg=rnd(hhdmg[n])+1;
            prfmsg(ATTHIT,drn->userid,weapon);
            outcur(t);
            inflict(who,t,dmg,0);
            secs=hhsecs[n]+rnd(3)-1;
        }
        if (secs > 0) {
            drn->timeout+=secs;
        }
    }
    rstmbk();
}

static SHORT
drthink(SHORT who)              /* 1 if there was somebody to deal with     */
{
    static SHORT bags[]={30,20,15,10,3},keen[]={90,75,65,45,25};
    ZRUSER *drn=uzr(who),*tgt;
    SHORT a,d,i,k;

    for (a=0; a < nterms; a++) {
        if (gtzrus(a) == -1) {
            continue;
        }
        tgt=uzr(a);
        d=dirfrom(drn->xc,drn->yc,tgt->xc,tgt->yc);
        if (drn->look <= dist) {
            continue;
        }
        if (rnd(6)+6 > drn->hp) {       /* badly hurt: shoot and run        */
            drn->bux=0;
            drfire(zrcomp[d],drn->firepower,who);
            d=dirfrom(tgt->xc,tgt->yc,drn->xc,drn->yc);
            drstep(zrcomp[d],who,rnd(3));
            return(1);
        }
        k=5;                            /* the better the player, the keener */
        for (i=0; i < 5; i++) {
            if (tgt->bagged > bags[i]) {
                k=keen[i];
                break;
            }
        }
        if (dist != 0) {
            if (dist < 4 && rnd(100) <= k) {
                drfire(zrcomp[d],drn->firepower,who);
            }
            if (rnd(100) <= k) {
                drstep(zrcomp[d],who,1);
            }
        }
        else if (rnd(3)+6 > drn->hp) {
            drn->bux=0;
            drattack(a,who);
            drstep(zrcomp[rnd(8)],who,rnd(3));
        }
        else if (rnd(100) <= k) {
            drattack(a,who);
        }
        return(1);
    }
    return(0);
}

static VOID
drinflict(SHORT from, SHORT who, SHORT damg, SHORT scatter)
{
    ZRUSER *drn,*kil=NULL;
    SHORT hp;

    if (damg <= 0) {
        return;
    }
    if (from >= 0) {
        if (gtzrus(from) == -1) {
            from=-1;
        }
        else {
            kil=uzr(from);
        }
    }
    if (gtzrus(who) == -1) {
        return;
    }
    drn=uzr(who);
    if (from >= 0) {
        kil->hits++;
    }
    setmbk(zrmb);
    hp=drn->hp+(drn->high ? 10 : 0);
    weardown(drn);
    if (damg > hp) {
        dfaSetBlk(zrbb);
        if (dfaAcqEQ(NULL,drn->userid,0)) {
            dfaDelete();
        }
        drn->dead=rnd(500)+500;
        hdlsndu(who,5,11);
        spill(drn,scatter);
        prfmsg(scatter ? HEBOOM : HEDIE,drn->userid);
        tellat(drn->xc,drn->yc,who);
        if (from >= 0) {
            prfmsg(YOUKIL,drn->userid);
            outcur(from);
            kil->bagged++;
            if (from < nterms) {
                kil->bux+=25;
            }
        }
        zrclr();
        drspawn(who,from);
    }
    else {
        if (!drn->bux) {
            drn->bux=1;
        }
        hdlsndu(who,4,rnd(4)+5);
        drn->hp-=damg;
        drn->timeout=(from >= 0 ? min(kil->timeout,3) : 3);
        drn->look=0;
        drn->strain+=damg*7;
        if (from >= 0 && from < nterms) {
            kil->bux+=2;
        }
    }
    rstmbk();
}

static VOID
drchatter(SHORT who)
{
    static CHAR line[140];

    setmbk(zrmb);
    setmem(line,sizeof(line),0);
    strcpy(line,"General: ");
    strncat(line,rawmsg(DM01+rnd(18)),sizeof(line)-11);
    strcat(line,"\r");
    hdlsndu(who,6,3);
    rfalert(line,uzr(who)->xc,uzr(who)->yc,who,-1,100);
    rstmbk();
}

static SHORT
drfoe(ZRUSER *drn)              /* a player standing here, or -1            */
{
    SHORT a;

    for (a=0; a < nterms; a++) {
        if (gtzrus(a) != -1 && uzr(a)->xc == drn->xc
         && uzr(a)->yc == drn->yc) {
            return(a);
        }
    }
    return(-1);
}

static VOID
dronetick(SHORT who)
{
    ZRUSER *drn=uzr(who);
    SHORT foe;

    if (drn->dead) {
        if (!--drn->dead) {             /* back on the grid                 */
            hdlsndu(who,14,5);
            setmbk(zrmb);
            team[drn->side].nply++;
            prfmsg(ENEJOI,drn->userid);
            outnot(-1,-1);
            rstmbk();
        }
        return;
    }
    if (drn->ep < 50) {
        drn->ep++;
    }
    if (drn->timeout) {
        drn->timeout--;
        if (drn->fast > 0 && drn->timeout%3 == 1) {
            drn->strain++;
            drn->timeout--;
        }
        if (!drn->timeout && drn->look && drn->lookd == -2) {
            lookfloor(who,drn->look);
            hdlsndu(who,18,2);
        }
        return;
    }
    if (!drn->bux) {
        drwander(who);
        return;
    }
    drn->look=rnd(6)+2;
    if (drn->deaf) {
        drn->deaf--;
    }
    if (drn->strain) {
        drn->strain--;
    }
    drn->fatigue=drn->strain-drn->stim*5;
    if (zrenh) {
        if (drreload(who)) {
            return;
        }
        if (drdry(drn)) {               /* knife, and head back to restock  */
            if ((foe=drfoe(drn)) != -1) {
                drattack(foe,who);
            }
            else {
                drwander(who);
            }
            return;
        }
    }
    if (drthink(who)) {
        return;
    }
    drstep(zrcomp[rnd(8)],who,rnd(3));
    if (rnd(1000) > 990) {
        drchatter(who);
    }
    /* 1993 bug fixed: each idle drone also ran down the grenade and mine
       fuses, which belong to the game timer alone                          */
}

static VOID
dronetime(VOID)
{
    SHORT i;

    /* 1993 bug fixed: this always ran 8 drones, even with fewer configured */
    for (i=0; i < ndrone; i++) {
        dronetick(nterms+i);
    }
    rtkick(1,dronetime);
}
