#include <genesis.h>
#include "graphics_assets.h"
#undef clamp

#define BASE TILE_USER_INDEX
#define LEVEL_WIDTH 2880
#define SCREEN_W 320
#define SCREEN_H 224
#define ENEMY_COUNT 10
#define BLOCK_COUNT 27
#define PIPE_COUNT 10
#define APPLE_COUNT 19
#define FPS 60

#define T_GRASS 0
#define T_DIRT 1
#define T_BRICK 2
#define T_CRACK 3
#define T_REMAINS 4
#define T_PIPE 5
#define T_PIPE_TOP 6
#define T_STONE 7
#define T_DARK 8
#define T_WALL 9
#define T_GLASS 10
#define T_DOOR 11
#define T_SIGN 12
#define T_BONUS 13
#define T_DIRT2 14
#define T_GRASS2 15

#define T_CLOUD 32
#define T_BUSH 352
#define T_TREE 432
#define T_HERO 752
#define T_UPGRADE 776
#define T_ENEMY 824
#define T_BOSS 864
#define T_ROCKET 992
#define T_SMOKE 993
#define T_BLAST 994
#define T_HEART 995
#define T_EMPTY 996
#define T_APPLE 997
#define T_GIFT1 998
#define T_GIFT2 1002
#define T_BOTTLE 1006
#define T_ENERGY 1007
#define T_FLAME 1008
#define T_BAR 1009
#define T_BAR_EMPTY 1010

typedef struct
{
    s16 x,y;
    u8 room,type,damage;
} Block;

typedef struct
{
    s16 x,y;
    u8 type;
} Pipe;

typedef struct
{
    s16 x,y;
    u8 room,taken;
} Apple;

typedef struct
{
    s16 x,y,origin;
    s8 direction;
    u8 type,alive;
} Enemy;

typedef struct
{
    s16 x,y,vx,vy;
    s16 tx[6],ty[6];
    u8 active,age,pattern;
    s8 direction;
} Rocket;

typedef struct
{
    s16 x,y,vx,vy;
    u8 active,type,age;
} Projectile;

static Block blocks[BLOCK_COUNT]={
    {152,136,0,0,0},
    {168,136,0,0,0},
    {184,136,0,1,0},
    {272,104,0,0,0},
    {288,104,0,0,0},

    {424,136,0,0,0},
    {440,136,0,0,0},
    {456,136,0,0,0},

    {816,144,0,0,0},
    {832,144,0,0,0},

    {1128,144,0,0,0},
    {1144,144,0,0,0},

    {1424,104,0,0,0},
    {1440,104,0,0,0},

    {1744,144,0,0,0},
    {1760,144,0,0,0},
    {1808,120,0,0,0},

    {64,168,1,0,0},
    {80,168,1,0,0},

    {112,136,1,0,0},
    {128,136,1,0,0},

    {160,104,1,0,0},
    {176,104,1,0,0},

    {208,72,1,0,0},
    {224,72,1,0,0},

    {256,112,1,0,0},
    {272,112,1,2,0}
};

static Pipe pipes[PIPE_COUNT]={
    {512,160,0},
    {800,168,0},
    {864,144,0},
    {1176,168,0},
    {1480,144,1},
    {1808,160,0},
    {1880,144,0},
    {1968,160,2},
    {2288,168,0},
    {2464,160,0}
};

static Apple apples[APPLE_COUNT]={
    {712,128,0,0},
    {744,120,0,0},
    {776,136,0,0},

    {40,192,1,0},
    {56,192,1,0},
    {64,152,1,0},
    {80,152,1,0},
    {96,152,1,0},
    {112,120,1,0},
    {128,120,1,0},
    {144,104,1,0},
    {160,88,1,0},
    {176,88,1,0},
    {192,88,1,0},
    {208,56,1,0},
    {224,56,1,0},
    {240,96,1,0},
    {264,192,1,0},
    {280,192,1,0}
};

static Enemy enemies[ENEMY_COUNT];
static Rocket rockets[2];
static Projectile projectiles[8];

static s16 px,py,vx,vy,cam,lastcol;
static s16 safeX,safeY;
static s16 giftX,giftY,giftVY;
static s16 explosionX,explosionY;
static s16 previousY;

static u16 frame,previousJoy;
static u16 jetTime,invincible;
static u16 totalShots,totalKills;
static u32 totalFrames;

static u8 room,hp,maxHP;
static u8 facing,grounded,crouching;
static u8 rocketUnlocked,doubleRocket;
static u8 upgraded,jetUsed;
static u8 mainApples,secretApples;
static u8 gift,explosion;
static u8 bossHP,bossActive,bossDefeated;
static u8 bossFlash,ending,gameOver;
static u8 shotPattern;

static const u16 palette0[16]={
    0x000,0xEA8,0xEEE,0xEC8,
    0xC84,0x040,0x080,0x0C4,
    0x0E8,0x024,0x046,0x08E,
    0x0CE,0x420,0xA86,0xEEE
};

static const u16 palette1[16]={
    0x000,0x222,0x666,0xAAA,
    0xEEE,0x0A0,0x0E4,0x08E,
    0x0EE,0x822,0xE42,0xE86,
    0x00E,0x006,0xA4A,0xEEE
};

static const u16 palette2[16]={
    0x000,0x222,0x248,0x46C,
    0x8AE,0x0A0,0x0E4,0x08E,
    0x0EE,0x824,0xE64,0xEA8,
    0x00E,0x004,0x848,0xEEE
};

static s16 absolute(s16 v)
{
    return v<0?-v:v;
}

static s16 clamp(s16 v,s16 a,s16 b)
{
    if(v<a)return a;
    if(v>b)return b;
    return v;
}

static u8 oval(s16 x,s16 y,
               s16 cx,s16 cy,s16 rx,s16 ry)
{
    s32 dx=x-cx;
    s32 dy=y-cy;

    return dx*dx*ry*ry+
           dy*dy*rx*rx<=
           (s32)rx*rx*ry*ry;
}

static u8 rectangle(s16 x,s16 y,
                    s16 a,s16 b,s16 w,s16 h)
{
    return x>=a&&x<a+w&&y>=b&&y<b+h;
}

static u8 overlap(s16 x,s16 y,s16 w,s16 h,
                  s16 a,s16 b,s16 aw,s16 ah)
{
    return x<a+aw&&x+w>a&&
           y<b+ah&&y+h>b;
}

static s16 playerWidth(void)
{
    return upgraded?24:16;
}

static s16 playerHeight(void)
{
    if(crouching)return upgraded?22:16;
    return upgraded?32:24;
}

/* =========================
   GRAPHICS
   ========================= */

static u8 terrainPixel(u16 t,s16 x,s16 y)
{
    switch(t)
    {
        case T_GRASS:
            if(y<2)return 8;
            if(y<5)return 7;
            return (x%3==0)?5:6;

        case T_GRASS2:
            return y<3?7:
                   y<5?5:10;

        case T_DIRT:
        case T_DIRT2:
            if((x*3+y*5+t)%13==0)return 12;
            if((x+y*2+t)%9==0)return 10;
            return 11;

        case T_BRICK:
        case T_BONUS:
            if(x==0||y==7||x==7)return 9;
            if(y==0||x==1)return 12;
            return t==T_BONUS&&
                   x>=2&&x<=5&&
                   y>=2&&y<=5?8:11;

        case T_CRACK:
            if(x==0||y==7)return 9;
            if(x==7-y||x==y+2)return 9;
            return y==0?12:11;

        case T_REMAINS:
            if(y<4)return 0;
            return y==4||y==7?9:11;

        case T_PIPE:
            if(x==0||x==7)return 5;
            if(x<3)return 8;
            if(x>5)return 5;
            return 7;

        case T_PIPE_TOP:
            if(y==0||x==0||x==7)return 5;
            if(y<3)return x<2||x>5?8:5;
            return y==3?8:7;

        case T_STONE:
            if(x==0||y==7)return 13;
            if(y==0)return 3;
            return (x+y)%5==0?13:14;

        case T_DARK:return 13;

        case T_WALL:
            return y==0?12:10;

        case T_GLASS:
            if(x==0||y==0||x==7||y==7)
                return 13;
            return x+y<7?3:4;

        case T_DOOR:
            if(x==0||x==7)return 13;
            if(x==5&&y==4)return 15;
            return x+y<7?3:4;

        case T_SIGN:return 4;
    }

    return 0;
}

static u8 cloudPixel(u16 v,s16 x,s16 y)
{
    u8 inside;
    s16 h=4+v%4;

    inside=oval(x,y,8,10,7,h)||
           oval(x,y,16,7+v%3,8,6)||
           oval(x,y,24,10,7,4+v%3);

    if(v%5==0)
        inside=oval(x,y,16,10,15,3);

    if(v%7==0)
        inside=oval(x,y,12,9,9,6)||
               oval(x,y,23,10,7,4);

    if(!inside)return 0;

    if(y>11)return 4;
    if(y>8)return 3;

    return 2;
}

static u8 bushPixel(u16 v,s16 x,s16 y)
{
    u8 inside;
    s16 a=3+v%5;

    inside=oval(x,y,8,12,7,4+a/2)||
           oval(x,y,16,10,8,5+a/2)||
           oval(x,y,24,12,7,5);

    if(v%3==0)
        inside=oval(x,y,16,9,13,7);

    if(!inside)return 0;

    if(y>13)return 5;
    if((x+y+v)%7<2)return 5;

    if(v==8&&
       ((x==9&&y==8)||(x==19&&y==7)))
        return 15;

    return y<8?8:7;
}

static u8 treePixel(u16 v,s16 x,s16 y)
{
    s16 height=32+(v%3)*16;
    s16 top=64-height;
    s16 center=16;

    if(y<top)return 0;

    if(v==3)center=19;

    if(rectangle(x,y,14,top+16,5,
                 48-top))
        return x==14?9:10;

    if(v==4||v==5)
    {
        s16 d=y-top;

        if(d<32&&absolute(x-16)<3+d/3)
            return d%8<3?8:6;

        return 0;
    }

    if(oval(x,y,center,top+14,12,14)||
       oval(x,y,9,top+19,8,9)||
       oval(x,y,24,top+20,7,9))
    {
        if(y>top+23)return 5;
        return (x+y+v)%8<3?8:7;
    }

    return 0;
}

static u8 heroPixel(u16 variant,
                    s16 x,s16 y,u8 upgradedArt)
{
    u8 c=0;
    s16 xx=x;
    s16 yy=y;
    s16 walk=variant%2;

    if(upgradedArt)
    {
        if(rectangle(x,y,1,10,5,15))
            return x<3?7:8;

        xx=x*16/24;
        yy=y*24/32;
    }

    if(variant==3)
        yy=yy<7?yy:yy-3;

    if(oval(xx,yy,8,5,6,5))
        c=upgradedArt?10:3;

    if(rectangle(xx,yy,8,4,6,4))
        c=6;

    if(rectangle(xx,yy,5,10,8,7))
        c=upgradedArt?10:3;

    if(rectangle(xx,yy,2,10,4,7))
        c=upgradedArt?7:2;

    if(rectangle(xx,yy,12,11,4,3))
        c=upgradedArt?10:4;

    if(rectangle(xx,yy,4+walk,17,4,6))
        c=upgradedArt?9:3;

    if(rectangle(xx,yy,9-walk,17,4,6))
        c=upgradedArt?10:2;

    if(c&&((xx+yy)%11==0))return 1;
    return c;
}

static u8 enemyPixel(u16 v,s16 x,s16 y)
{
    u8 color;

    if(v==0)color=7;
    else if(v==1)color=5;
    else if(v==2)color=14;
    else if(v==3)color=12;
    else if(v==4)color=10;
    else if(v==5)color=8;
    else if(v==6)color=7;
    else if(v==7)color=5;
    else if(v==8)color=3;
    else color=12;

    if(v==5&&y==1&&x>1&&x<14)
        return 4;

    if(v==5&&x==8&&y<6)return 3;

    if(v==2&&y<7&&
       ((x>=4&&x<=6)||(x>=9&&x<=11)))
        return 14;

    if(v==1&&y<6&&x%4==0)
        return 4;

    if(v==9&&y<8&&
       oval(x,y,10,4,5,4))return 4;

    if(v==4&&y>6&&(x<4||x>12))
        return 10;

    if(oval(x,y,8,9,7,6))
    {
        if(y>=7&&y<=9&&x>=3&&x<=7)
            return 1;

        if(y==8&&x==4)return 15;
        return y<7?color:color;
    }

    if(y>=13&&(x%6)<4)return 2;

    return 0;
}

static u8 bossPixel(s16 x,s16 y)
{
    u8 c=0;

    /* Cap and head */

    if(oval(x,y,37,19,13,15))c=4;
    if(rectangle(x,y,24,4,25,9))c=10;
    if(rectangle(x,y,20,10,22,4))c=9;

    if(rectangle(x,y,24,19,7,3))c=1;
    if(rectangle(x,y,27,24,12,4))c=2;
    if(rectangle(x,y,22,21,4,5))c=3;

    /* Overalls */

    if(rectangle(x,y,27,35,22,43))
        c=10;

    if(rectangle(x,y,22,31,6,29))
        c=4;

    if(rectangle(x,y,44,33,8,35))
        c=4;

    if(rectangle(x,y,30,33,4,28))
        c=9;

    if(rectangle(x,y,43,34,4,28))
        c=9;

    if(rectangle(x,y,33,49,10,9))
        c=11;

    /* Raised throwing arm */

    if(rectangle(x,y,9,18,8,34))
        c=4;

    if(rectangle(x,y,14,44,15,8))
        c=4;

    /* Bottle */

    if(rectangle(x,y,5,7,8,16))
        c=2;

    if(rectangle(x,y,7,2,4,8))
        c=3;

    /* Legs */

    if(rectangle(x,y,27,76,10,35))
        c=10;

    if(rectangle(x,y,42,76,10,35))
        c=9;

    if(rectangle(x,y,20,108,17,10))
        c=2;

    if(rectangle(x,y,42,108,16,10))
        c=2;

    if(c&&(x+y)%19==0)return 1;
    return c;
}

static u8 objectPixel(u16 t,s16 x,s16 y)
{
    switch(t)
    {
        case T_ROCKET:
            if(y>=2&&y<=5)
                return x<2?7:x<5?6:4;
            break;

        case T_SMOKE:
            if(oval(x,y,3,3,3,3))return 3;
            break;

        case T_BLAST:
            if(oval(x,y,3,3,4,4))
                return (x+y)%3?7:8;
            break;

        case T_HEART:
        case T_EMPTY:
            if((y==1&&(x==1||x==2||
                       x==5||x==6))||
               (y>=2&&y<=4&&x>=1&&x<=6)||
               (y==5&&x>=2&&x<=5)||
               (y==6&&x>=3&&x<=4))
                return t==T_HEART?12:2;
            break;

        case T_APPLE:
            if(y==0&&x>=4&&x<=5)return 5;
            if(oval(x,y,3,4,3,3))
                return x==2&&y==2?4:12;
            break;

        case T_BOTTLE:
            if(x>=3&&x<=4&&y<3)return 3;
            if(x>=2&&x<=5&&y>=3)
                return x==2?7:2;
            break;

        case T_ENERGY:
            if(oval(x,y,3,3,3,2))
                return x<3?8:7;
            break;

        case T_FLAME:
            if(absolute(x-3)<(8-y)/2)
                return x==3?8:7;
            break;

        case T_BAR:
        case T_BAR_EMPTY:
            if(x==0||y==0||x==7||y==7)
                return 1;
            return t==T_BAR?12:3;
    }

    return 0;
}

static void loadPicture(u16 kind,u16 variant,
                         u16 start,u16 w,u16 h,
                         u8 spriteOrder,
                         s16 ox,s16 oy)
{
    u16 tx,ty,x,y,index;
    u32 data[8];

    for(ty=0;ty<h/8;ty++)
    for(tx=0;tx<w/8;tx++)
    {
        for(y=0;y<8;y++)
        {
            data[y]=0;

            for(x=0;x<8;x++)
            {
                s16 xx=tx*8+x+ox;
                s16 yy=ty*8+y+oy;
                u8 c=0;

                if(kind==0)
                    c=terrainPixel(variant,xx,yy);
                else if(kind==1)
                    c=cloudPixel(variant,xx,yy);
                else if(kind==2)
                    c=bushPixel(variant,xx,yy);
                else if(kind==3)
                    c=treePixel(variant,xx,yy);
                else if(kind==4)
                    c=heroPixel(variant,xx,yy,0);
                else if(kind==5)
                    c=heroPixel(variant,xx,yy,1);
                else if(kind==6)
                    c=enemyPixel(variant,xx,yy);
                else if(kind==7)
                    c=bossPixel(xx,yy);
                else if(kind==8)
                    c=objectPixel(variant,xx,yy);
                else if(kind==9)
                {
                    if(oval(xx,yy,8,8,7,7))
                        c=3;

                    if(rectangle(xx,yy,5,5,6,6))
                        c=6;

                    if(variant==2&&
                       (xx<4||xx>11)&&
                       yy>=3&&yy<13)
                        c=7;
                }

                data[y]|=(u32)c<<((7-x)*4);
            }
        }

        index=spriteOrder?
              tx*(h/8)+ty:
              ty*(w/8)+tx;

        VDP_loadTileData(
            data,BASE+start+index,1,CPU);
    }
}

static void loadGraphics(void)
{
    u16 i,j;

    for(i=0;i<16;i++)
        loadPicture(0,i,i,8,8,0,0,0);

    for(i=0;i<40;i++)
        loadPicture(1,i,T_CLOUD+i*8,
                     32,16,0,0,0);

    for(i=0;i<10;i++)
        loadPicture(2,i,T_BUSH+i*8,
                     32,16,0,0,0);

    for(i=0;i<10;i++)
        loadPicture(3,i,T_TREE+i*32,
                     32,64,0,0,0);

    for(i=0;i<4;i++)
    {
        loadPicture(4,i,T_HERO+i*6,
                     16,24,1,0,0);

        loadPicture(5,i,T_UPGRADE+i*12,
                     24,32,1,0,0);
    }

    for(i=0;i<10;i++)
        loadPicture(6,i,T_ENEMY+i*4,
                     16,16,1,0,0);

    for(j=0;j<4;j++)
    for(i=0;i<2;i++)
        loadPicture(7,0,
            T_BOSS+(j*2+i)*16,
            32,32,1,i*32,j*32);

    for(i=T_ROCKET;i<=T_BAR_EMPTY;i++)
    {
        if(i>=T_GIFT1&&i<T_BOTTLE)
            continue;

        loadPicture(8,i,i,8,8,0,0,0);
    }

    loadPicture(9,1,T_GIFT1,16,16,1,0,0);
    loadPicture(9,2,T_GIFT2,16,16,1,0,0);
}

/* =========================
   LEVEL GEOMETRY
   ========================= */

static s16 groundAt(s16 x)
{
    s16 screen,local;

    if(room)return 208;

    if(x<0||x>=LEVEL_WIDTH)return 192;

    screen=x/320;
    local=x%320;

    if(screen==1&&local>=232)
        return 176;

    if(screen==2)
    {
        if(local<56)return 176;
        if(local<88)return 184;
    }

    if(screen==3&&local>=160&&local<192)
        return 300;

    if(screen==4)
    {
        if(local>=96&&local<120)return 176;
        if(local>=120&&local<144)return 160;
        if(local>=144&&local<184)return 152;
        if(local>=184&&local<224)return 176;
    }

    if(screen==5&&local>=144&&local<176)
        return 216;

    if(screen==6&&local>=80&&local<240)
        return 300;

    return 192;
}

static s16 blockAt(s16 x,s16 y)
{
    s16 i;

    for(i=0;i<BLOCK_COUNT;i++)
    {
        Block *b=&blocks[i];

        if(b->room!=room||b->damage>=4)
            continue;

        if(x>=b->x&&x<b->x+16&&
           y>=b->y+b->damage*4&&
           y<b->y+16)
            return i;
    }

    return -1;
}

static s16 pipeAt(s16 x,s16 y)
{
    s16 i;

    if(room)
    {
        if(x>=288&&x<312&&y>=176&&y<208)
            return 100;

        return -1;
    }

    for(i=0;i<PIPE_COUNT;i++)
    {
        if(x>=pipes[i].x&&
           x<pipes[i].x+24&&
           y>=pipes[i].y&&
           y<groundAt(x))
            return i;
    }

    return -1;
}

static u8 solid(s16 x,s16 y)
{
    if(x<0||x>=(room?320:LEVEL_WIDTH))
        return 1;

    if(y<0)return 1;
    if(room&&y<16)return 1;

    if(y>=groundAt(x)&&groundAt(x)<290)
        return 1;

    if(blockAt(x,y)>=0)return 1;
    if(pipeAt(x,y)>=0)return 1;

    return 0;
}

static u8 collision(s16 x,s16 y,s16 w,s16 h)
{
    return solid(x+1,y+1)||
           solid(x+w-2,y+1)||
           solid(x+1,y+h-1)||
           solid(x+w-2,y+h-1)||
           solid(x+1,y+h/2)||
           solid(x+w-2,y+h/2);
}

static u16 tileAttr(s16 t)
{
    if(t<0)return 0;

    return TILE_ATTR_FULL(
        PAL0,FALSE,FALSE,FALSE,BASE+t);
}

static s16 backgroundTile(s16 col,s16 row)
{
    s16 screen,local,k,x,y,v;
    s16 result=-1;

    if(room)
    {
        if(row<2||row>=26||
           col==0||col==39)
            return T_STONE;

        if((col*7+row*11)%31==0)
            return T_STONE;

        return T_DARK;
    }

    screen=col/40;
    local=col%40;

    /* Forty cloud variations */

    for(k=0;k<5;k++)
    {
        if(k==4&&screen>=4)continue;

        x=2+k*8+(screen+k)%2;
        y=3+(screen+k*3)%5;
        v=(screen*4+k)%40;

        if(local>=x&&local<x+4&&
           row>=y&&row<y+2)
        {
            result=T_CLOUD+v*8+
                   (row-y)*4+local-x;
        }
    }

    /* Trees */

    for(k=0;k<2;k++)
    {
        x=7+k*21+(screen%3);
        y=groundAt(screen*320+x*8)/8-8;
        v=(screen*2+k)%10;

        if(local>=x&&local<x+4&&
           row>=y&&row<y+8)
        {
            result=T_TREE+v*32+
                   (row-y)*4+local-x;
        }
    }

    /* Bushes */

    for(k=0;k<3;k++)
    {
        x=3+k*14+(screen%2);
        y=groundAt(screen*320+x*8)/8-2;
        v=(screen*3+k)%10;

        if(local>=x&&local<x+4&&
           row>=y&&row<y+2)
        {
            result=T_BUSH+v*8+
                   (row-y)*4+local-x;
        }
    }

    return result;
}

static s16 foregroundTile(s16 col,s16 row)
{
    s16 x=col*8;
    s16 y=row*8;
    s16 t,b,p;
    s16 g=groundAt(x+4);

    t=-1;

    if(g<290&&y>=g)
    {
        if(y==g)t=T_GRASS;
        else if(y==g+8)t=T_GRASS2;
        else t=(col+row)%2?T_DIRT:T_DIRT2;

        if(room)t=T_STONE;
    }

    if(room&&row<2)t=T_STONE;

    b=blockAt(x+4,y+7);

    if(b>=0)
    {
        if(blocks[b].type)
            t=T_BONUS;
        else if(blocks[b].damage==0)
            t=T_BRICK;
        else if(blocks[b].damage==3)
            t=T_REMAINS;
        else
            t=T_CRACK;
    }

    p=pipeAt(x+4,y+4);

    if(p>=0)
    {
        s16 top=p==100?176:pipes[p].y;

        t=approvedPipeTile(x-(p==100?288:pipes[p].x),y==top);
    }

    /* Secret-room entrance */

    if(room&&x>=24&&x<48&&y<40)
        t=approvedPipeTile(x-24,y==32);

    /* Final supermarket */

    if(!room&&x>=2640&&x<2864&&
       y>=72&&y<192)
    {
        if(y<104)t=T_SIGN;
        else t=T_WALL;

        if(y>=120&&y<160&&
           ((x>=2656&&x<2720)||
            (x>=2784&&x<2848)))
            t=T_GLASS;

        if(x>=2736&&x<2768&&
           y>=128)
            t=T_DOOR;
    }

    return t;
}

static void drawColumn(s16 col)
{
    s16 row;
    u16 index;

    if(col<0)return;

    index=col%64;

    for(row=0;row<28;row++)
    {
        VDP_setTileMapXY(
            BG_B,tileAttr(backgroundTile(col,row)),
            index,row);

        VDP_setTileMapXY(
            BG_A,tileAttr(foregroundTile(col,row)),
            index,row);
    }
}

static void refreshBlock(s16 index)
{
    s16 c=blocks[index].x/8;

    if(c>=cam/8-1&&c<cam/8+42)
    {
        drawColumn(c);
        drawColumn(c+1);
    }
}

static void updateCamera(void)
{
    s16 c,i;

    if(room)cam=0;
    else cam=clamp(px-112,0,LEVEL_WIDTH-320);

    if(bossActive&&!bossDefeated)
        cam=2240;

    c=cam/8;

    if(lastcol<0)
    {
        for(i=c;i<c+42;i++)
            drawColumn(i);
    }
    else if(c>lastcol)
    {
        for(i=lastcol+42;i<c+42;i++)
            drawColumn(i);
    }
    else if(c<lastcol)
    {
        for(i=c;i<lastcol;i++)
            drawColumn(i);
    }

    lastcol=c;

    VDP_setHorizontalScroll(BG_A,-cam);
    VDP_setHorizontalScroll(BG_B,-cam);

    if(!room&&cam>=2560)
    {
        VDP_drawText(
            "SHKRAI",
            (2688/8)%64,10);

        VDP_drawText(
            "SUPERMARKET",
            (2672/8)%64,11);
    }
}

static void clearScene(void)
{
    lastcol=-1;

    VDP_clearPlane(BG_A,TRUE);
    VDP_clearPlane(BG_B,TRUE);

    updateCamera();
}

/* =========================
   BLOCKS AND ARTEFACTS
   ========================= */

static void hitBlock(s16 index,u8 rocketHit)
{
    Block *b;

    if(index<0||index>=BLOCK_COUNT)return;

    b=&blocks[index];

    if(b->damage>=4)return;

    if(b->type)
    {
        b->damage=4;

        gift=b->type;
        giftX=b->x;
        giftY=b->y-16;
        giftVY=-5;
    }
    else if(rocketHit&&b->damage<3)
    {
        b->damage++;
    }

    explosion=10;
    explosionX=b->x+4;
    explosionY=b->y+4;

    refreshBlock(index);
}

static void updateGift(void)
{
    s16 i,step;

    if(!gift)return;

    giftVY=clamp(giftVY+1,-5,5);
    step=giftVY<0?-1:1;

    for(i=0;i<absolute(giftVY);i++)
    {
        if(solid(giftX+4,
                 giftY+(step>0?15:0)+step))
        {
            giftVY=0;
            break;
        }

        giftY+=step;
    }

    if(overlap(px,py,
       playerWidth(),playerHeight(),
       giftX,giftY,16,16))
    {
        if(gift==1)
            rocketUnlocked=1;

        if(gift==2)
        {
            upgraded=1;
            py-=8;
            jetUsed=0;
        }

        gift=0;
        invincible=30;
    }
}

static void updateApples(void)
{
    u16 i;

    for(i=0;i<APPLE_COUNT;i++)
    {
        Apple *a=&apples[i];

        if(a->taken||a->room!=room)continue;

        if(overlap(px,py,
           playerWidth(),playerHeight(),
           a->x,a->y,8,8))
        {
            a->taken=1;

            if(room)
            {
                secretApples++;

                if(secretApples==16)
                {
                    maxHP=4;
                    hp=4;
                }
            }
            else
            {
                mainApples++;

                if(mainApples==3)
                    doubleRocket=1;
            }
        }
    }
}

/* =========================
   PLAYER DAMAGE AND MOVEMENT
   ========================= */

static void hurtPlayer(void)
{
    if(invincible||ending)return;

    if(hp)hp--;

    invincible=90;

    if(!hp)
    {
        gameOver=1;
        ending=1;
    }
}

static void enterSecret(void)
{
    u16 i;

    room=1;
    px=24;
    py=40;
    vx=vy=0;
    crouching=0;
    grounded=0;
    jetUsed=0;
    jetTime=0;

    safeX=32;
    safeY=168;

    for(i=0;i<2;i++)
        rockets[i].active=0;

    for(i=0;i<8;i++)
        projectiles[i].active=0;

    clearScene();
}

static void leaveSecret(void)
{
    u16 i;

    room=0;
    crouching=0;
    px=1972;
    py=160-playerHeight();
    vx=vy=0;
    grounded=1;
    jetUsed=0;
    jetTime=0;

    safeX=1936;
    safeY=192-playerHeight();

    for(i=0;i<2;i++)
        rockets[i].active=0;

    clearScene();
}

static void updatePlayer(u16 joy)
{
    s16 i,step,w,h,oldH,speed,block;
    u8 wantCrouch;

    previousY=py;

    oldH=playerHeight();

    wantCrouch=(joy&BUTTON_DOWN)&&
               grounded&&!jetTime;

    if(wantCrouch&&!crouching)
    {
        crouching=1;
        py+=oldH-playerHeight();
    }
    else if(!wantCrouch&&crouching)
    {
        s16 fullH=upgraded?32:24;
        s16 ny=py+oldH-fullH;

        if(!collision(px,ny,playerWidth(),fullH))
        {
            crouching=0;
            py=ny;
        }
    }

    w=playerWidth();
    h=playerHeight();

    speed=(joy&BUTTON_B)?4:2;

    if(crouching)speed=1;
    if(jetTime)speed=4;

    vx=0;

    if(joy&BUTTON_LEFT)
    {
        vx=-speed;
        facing=0;
    }

    if(joy&BUTTON_RIGHT)
    {
        vx=speed;
        facing=1;
    }

    if((joy&BUTTON_A)&&
       !(previousJoy&BUTTON_A))
    {
        if(grounded&&!crouching)
        {
            vy=-11;
            grounded=0;
            jetUsed=0;
        }
        else if(upgraded&&!jetUsed&&!crouching)
        {
            jetTime=3*FPS;
            jetUsed=1;
            vy=-2;
        }
    }

    if(jetTime)
    {
        jetTime--;

        vy=0;

        if(joy&BUTTON_UP)vy=-2;
        if(joy&BUTTON_DOWN)vy=2;
    }
    else
    {
        vy=clamp(vy+1,-12,10);
    }

    step=vx<0?-1:1;

    for(i=0;i<absolute(vx);i++)
    {
        if(collision(px+step,py,w,h))break;
        px+=step;
    }

    grounded=0;
    step=vy<0?-1:1;

    for(i=0;i<absolute(vy);i++)
    {
        if(collision(px,py+step,w,h))
        {
            if(step<0)
            {
                block=blockAt(px+w/2,py-1);

                if(block>=0)
                    hitBlock(block,0);
            }
            else
            {
                grounded=1;
                jetUsed=0;
                jetTime=0;
            }

            vy=0;
            break;
        }

        py+=step;
    }

    if(solid(px+w/2,py+h))
        grounded=1;

    if(grounded)
    {
        jetUsed=0;

        if(groundAt(px+w/2)<290&&
           solid(px+1,py+h)&&
           solid(px+w-2,py+h))
        {
            safeX=px;
            safeY=py;
        }
    }

    if(py>250)
    {
        invincible=0;
        hurtPlayer();

        px=safeX;
        py=safeY;
        vy=0;
        jetTime=0;
    }

    if((joy&BUTTON_DOWN)&&
       !(previousJoy&BUTTON_DOWN)&&grounded)
    {
        s16 pipe=pipeAt(px+w/2,py+h+1);

        if(!room&&pipe==4)
        {
            enterSecret();
            return;
        }

        if(room&&pipe==100)
        {
            leaveSecret();
            return;
        }
    }

    if(!room&&px>=2248&&
       px<2560&&!bossDefeated)
        bossActive=1;

    if(bossActive&&!bossDefeated)
        px=clamp(px,2240,2560-w);
}

/* =========================
   ROCKETS
   ========================= */

static void fireRockets(void)
{
    u16 i,j,n;

    if(!rocketUnlocked)return;
    if(rockets[0].active||rockets[1].active)
        return;

    n=doubleRocket?2:1;

    for(i=0;i<n;i++)
    {
        Rocket *r=&rockets[i];

        r->active=1;
        r->direction=facing?1:-1;
        r->x=px+(facing?playerWidth():-8);
        r->y=py+6+i*5;
        r->age=0;

        r->pattern=shotPattern;
        shotPattern=(shotPattern+1)%20;

        r->vx=r->direction*4;
        r->vy=i?-2:0;

        for(j=0;j<6;j++)
        {
            r->tx[j]=r->x;
            r->ty[j]=r->y;
        }

        totalShots++;
    }
}

static void rocketExplosion(Rocket *r)
{
    explosion=12;
    explosionX=r->x;
    explosionY=r->y;
    r->active=0;
}

static void updateRockets(void)
{
    u16 i,j,k;
    s16 dx,dy,d,best;
    s16 targetX,targetY,block;
    u8 target;

    static const s8 wave[16]={
        0,2,4,6,7,6,4,2,
        0,-2,-4,-6,-7,-6,-4,-2
    };

    for(i=0;i<2;i++)
    {
        Rocket *r=&rockets[i];

        if(!r->active)continue;

        r->age++;

        for(j=5;j>0;j--)
        {
            r->tx[j]=r->tx[j-1];
            r->ty[j]=r->ty[j-1];
        }

        r->tx[0]=r->x;
        r->ty[0]=r->y;

        target=0;
        best=32767;
        targetX=r->x;
        targetY=r->y;

        /* Intercept projectiles */

        for(j=0;j<8;j++)
        {
            Projectile *p=&projectiles[j];

            if(!p->active)continue;

            d=absolute(p->x-r->x)+
              absolute(p->y-r->y);

            if(d<best&&d<100)
            {
                best=d;
                target=1;
                targetX=p->x;
                targetY=p->y;
            }
        }

        /* Select enemies */

        if(!room&&!target)
        {
            for(j=0;j<ENEMY_COUNT;j++)
            {
                Enemy *e=&enemies[j];

                if(!e->alive||
                   e->x<cam||
                   e->x>cam+320)
                    continue;

                d=absolute(e->x-r->x)+
                  absolute(e->y-r->y);

                if(i&&j%2==0)d+=25;

                if(d<best)
                {
                    best=d;
                    target=1;
                    targetX=e->x+4;
                    targetY=e->y+5;
                }
            }

            if(bossActive&&!bossDefeated)
            {
                target=1;
                targetX=2504;
                targetY=108+i*24;
            }
        }

        /* Twenty different launch trajectories */

        if(r->age<10+r->pattern/2)
        {
            r->vx=r->direction*
                  (2+r->pattern%4)+
                  wave[(r->age+
                        r->pattern*3)%16]/2;

            r->vy=wave[
                (r->age*(1+r->pattern%3)+
                 r->pattern)%16]/2-2;
        }
        else if(target)
        {
            dx=targetX-r->x;
            dy=targetY-r->y;

            r->vx=clamp(dx,-5,5);
            r->vy=clamp(dy,-5,5);
        }
        else
        {
            r->vx=r->direction*5;
            r->vy=0;
        }

        r->x+=r->vx;
        r->y+=r->vy;

        if(r->age>115||
           r->x<cam-24||
           r->x>cam+344||
           r->y<0||
           r->y>224)
        {
            r->active=0;
            continue;
        }

        for(j=0;j<8;j++)
        {
            Projectile *p=&projectiles[j];

            if(p->active&&
               overlap(r->x,r->y,8,8,
                       p->x,p->y,8,8))
            {
                p->active=0;
                rocketExplosion(r);
                break;
            }
        }

        if(!r->active)continue;

        block=blockAt(r->x+4,r->y+4);

        if(block>=0)
        {
            hitBlock(block,1);
            rocketExplosion(r);
            continue;
        }

        if(!room)
        {
            for(k=0;k<ENEMY_COUNT;k++)
            {
                Enemy *e=&enemies[k];

                if(e->alive&&
                   overlap(r->x,r->y,8,8,
                           e->x,e->y,16,16))
                {
                    e->alive=0;
                    totalKills++;
                    rocketExplosion(r);
                    break;
                }
            }

            if(r->active&&bossActive&&
               !bossDefeated&&
               overlap(r->x,r->y,8,8,
                       2480,70,56,122))
            {
                if(bossHP)bossHP--;

                bossFlash=10;
                rocketExplosion(r);

                if(!bossHP)
                {
                    bossDefeated=1;
                    bossActive=0;
                    totalKills++;
                }
            }
        }

        if(r->active&&r->age>4&&
           solid(r->x+4,r->y+4))
            rocketExplosion(r);
    }
}

/* =========================
   ENEMIES AND BOSS
   ========================= */

static void spawnProjectile(
    s16 x,s16 y,s16 vx,s16 vy,u8 type)
{
    u16 i;

    for(i=0;i<8;i++)
    {
        if(!projectiles[i].active)
        {
            projectiles[i].active=1;
            projectiles[i].age=0;
            projectiles[i].x=x;
            projectiles[i].y=y;
            projectiles[i].vx=vx;
            projectiles[i].vy=vy;
            projectiles[i].type=type;
            return;
        }
    }
}

static void updateEnemies(void)
{
    u16 i;
    s16 speed;

    if(room)return;

    for(i=0;i<ENEMY_COUNT;i++)
    {
        Enemy *e=&enemies[i];

        if(!e->alive||
           e->x<cam-24||
           e->x>cam+344)
            continue;

        speed=(e->type==7||e->type==8)?2:1;

        if(e->type==6)
        {
            /* Mole emerges periodically */

            e->y=groundAt(e->x)-
                 (frame%96<48?16:4);
        }
        else
        {
            e->x+=e->direction*speed;

            if(absolute(e->x-e->origin)>32||
               groundAt(e->x)>240||
               pipeAt(e->x+8,e->y+10)>=0)
            {
                e->direction=-e->direction;
                e->x+=e->direction*speed;
            }

            e->y=groundAt(e->x)-16;

            if(e->type==5)
                e->y-=64+(frame%32)/2;

            if(e->type==9)
                e->y-=40+(frame%48)/2;

            if(e->type==2)
                e->y-=
                    absolute(16-frame%32)*2;
        }

        if(e->type==8&&frame%110==0)
        {
            spawnProjectile(
                e->x,e->y+5,
                px<e->x?-3:3,0,1);
        }

        if(overlap(px,py,
           playerWidth(),playerHeight(),
           e->x,e->y,16,16))
        {
            if(vy>0&&
               previousY+playerHeight()
                  <=e->y+6&&e->type!=1)
            {
                e->alive=0;
                totalKills++;
                vy=-6;
            }
            else hurtPlayer();
        }
    }
}

static void updateBoss(void)
{
    s16 interval;

    if(!bossActive||bossDefeated||room)
        return;

    interval=bossHP>10?95:
             bossHP>5?65:42;

    if(frame%interval==0)
    {
        spawnProjectile(
            2488,84,-3,-6,0);

        if(bossHP<=5)
        {
            spawnProjectile(
                2496,92,-4,-2,0);
        }
    }

    if(overlap(px,py,
       playerWidth(),playerHeight(),
       2480,70,56,122))
        hurtPlayer();
}

static void updateProjectiles(void)
{
    u16 i;

    for(i=0;i<8;i++)
    {
        Projectile *p=&projectiles[i];

        if(!p->active)continue;

        p->age++;

        if(!p->type&&p->age%3==0)
            p->vy++;

        p->x+=p->vx;
        p->y+=p->vy;

        if(p->x<cam-24||
           p->x>cam+344||
           p->y>224||
           p->age>140||
           solid(p->x+4,p->y+7))
        {
            p->active=0;
            continue;
        }

        if(overlap(px,py,
           playerWidth(),playerHeight(),
           p->x,p->y,8,8))
        {
            hurtPlayer();
            p->active=0;
        }
    }
}

/* =========================
   SPRITE RENDERING
   ========================= */

static u16 spriteCount;

static void sprite(s16 x,s16 y,
                   u16 size,u16 tile,
                   u16 pal,u8 flip,u8 vflip)
{
    if(spriteCount>=76)return;

    if(x<-32||x>336||y<-32||y>240)
        return;

    VDP_setSpriteFull(
        spriteCount,x,y,size,
        TILE_ATTR_FULL(
            pal,TRUE,vflip,flip,BASE+tile),
        spriteCount+1);

    spriteCount++;
}

static void drawSprites(void)
{
    u16 i,j,k,animation;
    u16 tile;
    s16 x,y;

    spriteCount=0;

    /* Health */

    for(i=0;i<maxHP;i++)
    {
        sprite(8+i*12,8,
               SPRITE_SIZE(1,1),
               i<hp?T_HEART:T_EMPTY,
               PAL1,0,0);
    }

    /* Boss life meter */

    if(bossActive&&!bossDefeated)
    {
        for(i=0;i<15;i++)
        {
            sprite(192+i*8,8,
                SPRITE_SIZE(1,1),
                i<bossHP?T_BAR:T_BAR_EMPTY,
                PAL1,0,0);
        }
    }

    /* Player */

    if(!invincible||(frame&4))
    {
        animation=0;

        if(vx)animation=(frame/6)%2;
        if(!grounded)animation=2;
        if(crouching)animation=3;

        tile=upgraded?
             T_UPGRADE+animation*12:
             T_HERO+animation*6;

        sprite(px-cam,py,
               upgraded?
               SPRITE_SIZE(3,4):
               SPRITE_SIZE(2,3),
               tile,PAL1,!facing,0);

        if(jetTime)
        {
            x=px-cam+(facing?0:16);

            sprite(x,py+24,
                SPRITE_SIZE(1,1),
                T_FLAME,PAL1,frame&2,0);

            sprite(x+4,py+28,
                SPRITE_SIZE(1,1),
                T_FLAME,PAL1,frame&4,0);
        }
    }

    /* Apples */

    for(i=0;i<APPLE_COUNT;i++)
    {
        Apple *a=&apples[i];

        if(!a->taken&&a->room==room)
            sprite(a->x-cam,a->y,
                   SPRITE_SIZE(1,1),
                   T_APPLE,PAL1,0,0);
    }

    /* Ar tefact */

    if(gift)
    {
        sprite(giftX-cam,
               giftY+(frame%16<8?0:1),
               SPRITE_SIZE(2,2),
               gift==1?T_GIFT1:T_GIFT2,
               PAL1,frame&8,0);
    }

    /* Enemies */

    if(!room)
    {
        for(i=0;i<ENEMY_COUNT;i++)
        {
            Enemy *e=&enemies[i];

            if(e->alive)
                sprite(e->x-cam,e->y,
                       SPRITE_SIZE(2,2),
                       T_ENEMY+e->type*4,
                       PAL1,e->direction>0,0);
        }
    }

    /* Giant boss, assembled from 8 sprites */

    if(bossActive&&!bossDefeated&&
       (!bossFlash||(frame&2)))
    {
        for(j=0;j<4;j++)
        for(i=0;i<2;i++)
        {
            x=2480-cam+i*32;
            y=64+j*32;

            sprite(x,y,
                SPRITE_SIZE(4,4),
                T_BOSS+(j*2+i)*16,
                PAL2,0,0);
        }
    }

    /* Enemy projectiles */

    for(i=0;i<8;i++)
    {
        Projectile *p=&projectiles[i];

        if(p->active)
            sprite(p->x-cam,p->y,
                SPRITE_SIZE(1,1),
                p->type?T_ENERGY:T_BOTTLE,
                PAL1,frame&4,frame&8);
    }

    /* Rocket smoke and flight */

    for(i=0;i<2;i++)
    {
        Rocket *r=&rockets[i];

        if(!r->active)continue;

        for(k=1;k<6;k+=2)
            sprite(r->tx[k]-cam,r->ty[k],
                   SPRITE_SIZE(1,1),
                   T_SMOKE,PAL1,0,0);

        sprite(r->x-cam,r->y,
               SPRITE_SIZE(1,1),
               T_ROCKET,PAL1,r->vx<0,0);
    }

    if(explosion)
        sprite(explosionX-cam,explosionY,
               SPRITE_SIZE(1,1),
               T_BLAST,PAL1,frame&2,frame&4);

    VDP_setSpriteFull(
        spriteCount,-32,-32,
        SPRITE_SIZE(1,1),0,0);

    VDP_updateSprites(spriteCount+1,DMA);
}

/* =========================
   FINAL STATISTICS
   ========================= */

static void printNumber(
    u32 number,u16 x,u16 y)
{
    char text[12];

    intToStr(number,text,1);
    VDP_drawText(text,x,y);
}

static void showResults(void)
{
    u16 x,y;
    u32 seconds=totalFrames/FPS;
    char minutes[8];
    char secs[8];

    VDP_setHorizontalScroll(BG_A,0);
    VDP_setHorizontalScroll(BG_B,0);

    VDP_clearPlane(BG_A,TRUE);
    VDP_clearPlane(BG_B,TRUE);

    for(y=0;y<28;y++)
    for(x=0;x<40;x++)
    {
        VDP_setTileMapXY(
            BG_B,tileAttr(T_DARK),x,y);
    }

    for(x=2;x<38;x++)
    {
        VDP_setTileMapXY(
            BG_A,tileAttr(T_STONE),x,2);

        VDP_setTileMapXY(
            BG_A,tileAttr(T_STONE),x,24);
    }

    for(y=3;y<24;y++)
    {
        VDP_setTileMapXY(
            BG_A,tileAttr(T_STONE),2,y);

        VDP_setTileMapXY(
            BG_A,tileAttr(T_STONE),37,y);
    }

    VDP_setSpriteFull(
        0,-32,-32,SPRITE_SIZE(1,1),0,0);

    VDP_updateSprites(1,DMA);

    if(gameOver)
    {
        VDP_drawText("GAME OVER",15,10);
        VDP_drawText("PRESS START TO RETRY",10,19);
        return;
    }

    VDP_drawText("LEVEL COMPLETE!",12,5);
    VDP_drawText("CONGRATULATIONS!",12,7);

    VDP_drawText("TIME",6,11);
    VDP_drawText("SHOTS FIRED",6,14);
    VDP_drawText("ENEMIES DEFEATED",6,17);

    intToStr(seconds/60,minutes,2);
    intToStr(seconds%60,secs,2);

    VDP_drawText(minutes,29,11);
    VDP_drawText(":",31,11);
    VDP_drawText(secs,32,11);

    printNumber(totalShots,29,14);
    printNumber(totalKills,29,17);

    VDP_drawText("LEVEL 1 COMPLETED",11,21);
    VDP_drawText("PRESS START",14,23);
}

/* =========================
   RESET
   ========================= */

static void resetGame(void)
{
    u16 i;

    static const s16 enemyX[10]={
        400,488,
        736,900,
        1040,1008,
        1360,1552,
        1680,1840
    };

    static const u8 enemyType[10]={
        0,1,2,5,4,9,6,8,3,7
    };

    room=0;
    upgraded=0;
    crouching=0;
    px=16;
    py=168;
    vx=vy=0;
    hp=maxHP=3;
    facing=1;
    grounded=1;
    jetTime=0;
    jetUsed=0;
    invincible=0;

    rocketUnlocked=0;
    doubleRocket=0;
    mainApples=0;
    secretApples=0;
    gift=0;
    explosion=0;

    totalShots=0;
    totalKills=0;
    totalFrames=0;

    bossHP=15;
    bossActive=0;
    bossDefeated=0;
    bossFlash=0;

    ending=0;
    gameOver=0;
    shotPattern=0;
    previousJoy=0;
    frame=0;

    safeX=16;
    safeY=168;

    for(i=0;i<BLOCK_COUNT;i++)
        blocks[i].damage=0;

    for(i=0;i<APPLE_COUNT;i++)
        apples[i].taken=0;

    for(i=0;i<ENEMY_COUNT;i++)
    {
        enemies[i].x=enemyX[i];
        enemies[i].origin=enemyX[i];
        enemies[i].y=groundAt(enemyX[i])-16;
        enemies[i].direction=-1;
        enemies[i].type=enemyType[i];
        enemies[i].alive=1;
    }

    for(i=0;i<2;i++)
        rockets[i].active=0;

    for(i=0;i<8;i++)
        projectiles[i].active=0;

    clearScene();
}

/* =========================
   MAIN PROGRAM
   ========================= */

int main(bool hardReset)
{
    u16 joy;
    u8 resultsShown=0;

    (void)hardReset;

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64,32,TRUE);

    JOY_init();

    PAL_setPalette(PAL0,palette0,CPU);
    PAL_setPalette(PAL1,palette1,CPU);
    PAL_setPalette(PAL2,palette2,CPU);

    VDP_setBackgroundColor(1);

    loadGraphics();
    loadApprovedGraphics();
    resetGame();

    while(TRUE)
    {
        joy=JOY_readJoypad(JOY_1);

        if(!ending)
        {
            frame++;
            totalFrames++;

            if(invincible)invincible--;
            if(explosion)explosion--;
            if(bossFlash)bossFlash--;

            updatePlayer(joy);

            if((joy&BUTTON_C)&&
               !(previousJoy&BUTTON_C))
                fireRockets();

            updateGift();
            updateApples();
            updateEnemies();
            updateBoss();
            updateRockets();
            updateProjectiles();

            updateCamera();
            drawSprites();

            if(!room&&bossDefeated&&
               px>=2740&&px<2775)
            {
                ending=1;
                gameOver=0;
            }
        }
        else
        {
            if(!resultsShown)
            {
                showResults();
                resultsShown=1;
            }

            if((joy&BUTTON_START)&&
               !(previousJoy&BUTTON_START))
            {
                resetGame();
                resultsShown=0;
            }
        }

        previousJoy=joy;

        SYS_doVBlankProcess();
    }

    return 0;
}
