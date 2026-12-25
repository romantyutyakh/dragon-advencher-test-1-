#include <genesis.h>

#define W 320
#define LEVEL 3200
#define GROUND 192
#define PW 24
#define PH 32
#define N 10
#define BASE TILE_USER_INDEX

enum {
    BRICK=0, SKY, CLOUD, BUSH, WOOD,
    LEAF, PIPE, RIM, HEART, EMPTYHEART,
    HERO, ENEMY=26, ROCKET=30, DOOR=31,
    SMOKE=32, BLAST=33, SCAR=34,
    CLOUD_EDGE=35, BUSH_EDGE=36
};

static u32 tiles[37*8];
static s16 px,py,vx,vy,cam;
static s16 ex[N],ed[N];
static u8 alive[N];
static s16 rx,ry,rd;
static s16 rvx,rvy,age,pattern;
static s16 boom,bx,by;
static s16 trailX[6],trailY[6];
static s16 scarX[16],scarY[16];
static u8 scarCount,scarNext;
static u8 rocket,hp,inv,facing,grounded;
static u16 prev,frame,ending;
static u8 won;
static s16 lastcol;

static const u16 palette[16]={
    0x000,0xEA4,0xEEE,0xEC8,
    0x024,0x068,0x0AE,0x004,
    0x040,0x080,0x0C4,0x888,
    0xCCC,0x222,0x00E,0xEEE
};

static void pixel(u16 t,u16 x,u16 y,u8 c)
{
    u32 shift=(7-x)*4;
    tiles[t*8+y]&=~((u32)15<<shift);
    tiles[t*8+y]|=(u32)c<<shift;
}

static void heroPixel(u16 x,u16 y,u8 c)
{
    pixel(HERO+(x/8)*4+y/8,
          x%8,y%8,c);
}

static void graphics(void)
{
    u16 x,y;

    for(y=0;y<8;y++)
    for(x=0;x<8;x++)
    {
        pixel(BRICK,x,y,
            (x==7||y==7)?4:
            (x==0||y==0)?6:5);

        pixel(SKY,x,y,1);
        pixel(CLOUD,x,y,y>5?3:2);

        pixel(CLOUD_EDGE,x,y,
            (x-7)*(x-7)+(y-7)*(y-7)<50
            ?2:1);

        pixel(BUSH_EDGE,x,y,
            (x-7)*(x-7)+(y-7)*(y-7)<50
            ?(y<4?10:9):1);

        pixel(BUSH,x,y,y<2?10:9);
        pixel(WOOD,x,y,x<2?6:5);

        pixel(LEAF,x,y,
            (x+y)%5==0?10:9);

        pixel(PIPE,x,y,
            x<2?8:x<4?10:9);

        pixel(RIM,x,y,
            y<2?8:y==2?10:9);

        pixel(DOOR,x,y,
            x==0||x==7?12:13);

        if((x-3)*(x-3)+(y-3)*(y-3)<10)
            pixel(SMOKE,x,y,11);

        if((x-3)*(x-3)+(y-3)*(y-3)<15)
            pixel(BLAST,x,y,
                (x+y)%3?6:14);

        if((x-3)*(x-3)+(y-3)*(y-3)<10
            && (x+y)%3)
            pixel(SCAR,x,y,13);

        if((y==1 &&
           (x==1||x==2||x==5||x==6))
        ||(y>=2&&y<=4&&x>=1&&x<=6)
        ||(y==5&&x>=2&&x<=5)
        ||(y==6&&x>=3&&x<=4))
        {
            pixel(HEART,x,y,14);
            pixel(EMPTYHEART,x,y,11);
        }

        if(y>=2&&y<=5)
            pixel(ROCKET,x,y,x<2?6:15);
    }

    /* Armored hero */

    for(y=0;y<32;y++)
    for(x=0;x<24;x++)
    {
        u8 c=0;

        if(y<11&&x>=6&&x<=17)
            c=(x==6||x==17)?13:12;

        if(y>=4&&y<=6&&x>=8&&x<=15)
            c=13;

        if(y>=6&&y<=7&&x>=10&&x<=14)
            c=10;

        if(y>=5&&y<=15&&
           (x==4||x==5||x==18||x==19))
            c=13;

        if(y>=11&&y<=22&&x>=6&&x<=17)
            c=(x+y)%4==0?11:12;

        if(y>=13&&y<=22&&
           ((x>=2&&x<=5)||(x>=18&&x<=21)))
            c=5;

        if(y>=23&&y<=31&&
           ((x>=5&&x<=10)||(x>=13&&x<=18)))
            c=y>=29?13:11;

        if(y>=8&&y<=11&&x>=17&&x<=23)
            c=11;

        if(c) heroPixel(x,y,c);
    }

    /* Enemies */

    for(y=0;y<16;y++)
    for(x=0;x<16;x++)
    {
        u8 c=0;

        if(y>=2&&y<=12&&x>=2&&x<=13)
            c=(x+y)%4==0?10:8;

        if(y>=5&&y<=6&&
           ((x>=4&&x<=6)||(x>=9&&x<=11)))
            c=14;

        if(y>=12&&(x%5)<3)
            c=9;

        if(c)
            pixel(ENEMY+(x/8)*2+y/8,
                x%8,y%8,c);
    }

    VDP_loadTileData(tiles,BASE,37,DMA);
}

static u16 attr(u16 tile)
{
    return TILE_ATTR_FULL(
        PAL0,FALSE,FALSE,FALSE,BASE+tile);
}

static s16 pipeTop(s16 section)
{
    return 152-(section%3)*8;
}

static u8 solid(s16 x,s16 y)
{
    s16 section,local,top;

    if(x<0||x>=LEVEL) return 1;
    if(y>=GROUND) return 1;
    if(y<0) return 0;

    section=x/320;
    local=x%320;

    if(section<9&&local>=224&&local<256)
    {
        top=pipeTop(section);
        if(y>=top) return 1;
    }

    if(local>=80&&local<144&&
       y>=144&&y<160)
        return 1;

    if(local>=144&&local<192&&
       y>=104&&y<120)
        return 1;

    return 0;
}

static u8 collision(s16 x,s16 y)
{
    return solid(x+2,y+1)||
           solid(x+PW-3,y+1)||
           solid(x+2,y+PH-1)||
           solid(x+PW-3,y+PH-1)||
           solid(x+2,y+PH/2)||
           solid(x+PW-3,y+PH/2);
}

static void column(s16 col)
{
    s16 row,local,section;
    u16 tile,bg;
    s16 x=col*8;

    if(col<0) return;

    section=x/320;
    local=x%320;

    for(row=0;row<28;row++)
    {
        bg=SKY;

        /* Clouds */

        if((local>=24&&local<64&&
            row>=4&&row<=5)||
           (local>=176&&local<224&&
            row>=6&&row<=7))
            bg=(local==24||local==176)
                ?CLOUD_EDGE:CLOUD;

        /* Trees */

        if(local>=32&&local<48&&
           row>=15&&row<24)
            bg=WOOD;

        if(local>=16&&local<64&&
           row>=11&&row<=16)
            bg=LEAF;

        /* Bushes */

        if(local>=152&&local<208&&
           row>=21&&row<24)
            bg=local==152?BUSH_EDGE:BUSH;

        VDP_setTileMapXY(
            BG_B,attr(bg),col%64,row);

        tile=0;

        if(solid(x+4,row*8+4))
        {
            tile=attr(BRICK);

            if(section<9&&
               local>=224&&local<256&&
               row*8>=pipeTop(section)&&
               row*8<GROUND)
            {
                tile=attr(
                    row*8==pipeTop(section)
                    ?RIM:PIPE);
            }
        }

        if(x>=3120&&x<3160&&
           row>=17&&row<24)
            tile=attr(DOOR);

        VDP_setTileMapXY(
            BG_A,tile,col%64,row);
    }
}

static void cameraUpdate(void)
{
    s16 c,i;

    cam=px-120;

    if(cam<0) cam=0;
    if(cam>LEVEL-W) cam=LEVEL-W;

    c=cam/8;

    if(lastcol<0)
    {
        for(i=c;i<c+42;i++)
            column(i);
    }
    else if(c>lastcol)
    {
        for(i=lastcol+42;i<c+42;i++)
            column(i);
    }
    else if(c<lastcol)
    {
        for(i=c;i<lastcol;i++)
            column(i);
    }

    lastcol=c;

    VDP_setHorizontalScroll(BG_A,-cam);
    VDP_setHorizontalScroll(BG_B,-cam);
}

static void resetGame(void)
{
    u16 i;

    px=16;
    py=GROUND-PH;
    vx=0;
    vy=0;
    hp=3;
    inv=0;
    rocket=0;
    boom=0;
    scarCount=0;
    scarNext=0;
    pattern=19;
    facing=1;
    grounded=1;
    ending=0;
    won=0;
    prev=0;
    lastcol=-1;

    for(i=0;i<N;i++)
    {
        ex[i]=i*320+200;
        ed[i]=-1;
        alive[i]=1;
    }

    VDP_clearPlane(BG_A,TRUE);
    VDP_clearPlane(BG_B,TRUE);
}

static void movePlayer(u16 joy)
{
    s16 speed,step,i;

    speed=(joy&BUTTON_B)?4:2;

    if(joy&BUTTON_LEFT)
    {
        vx=-speed;
        facing=0;
    }
    else if(joy&BUTTON_RIGHT)
    {
        vx=speed;
        facing=1;
    }
    else vx=0;

    /* Jump */

    if((joy&BUTTON_A)&&
       !(prev&BUTTON_A)&&grounded)
    {
        vy=-11;
        grounded=0;
    }

    if(vx)
    {
        step=vx>0?1:-1;

        for(i=0;i<speed;i++)
        {
            if(collision(px+step,py))
                break;

            px+=step;
        }
    }

    vy++;
    if(vy>10) vy=10;

    step=vy<0?-1:1;
    grounded=0;

    for(i=0;i<(vy<0?-vy:vy);i++)
    {
        if(collision(px,py+step))
        {
            if(step>0) grounded=1;

            vy=0;
            break;
        }

        py+=step;
    }

    /* Launch rocket */

    if((joy&BUTTON_C)&&
       !(prev&BUTTON_C)&&!rocket)
    {
        rocket=1;
        rd=facing?1:-1;
        rx=px+(facing?PW:0);
        ry=py+10;

        pattern=(pattern+1)%20;
        age=0;
        rvx=rd*4;
        rvy=0;

        for(i=0;i<6;i++)
        {
            trailX[i]=rx;
            trailY[i]=ry;
        }
    }
}

static void impact(void)
{
    rocket=0;
    boom=18;
    bx=rx;
    by=ry;

    scarX[scarNext]=rx;
    scarY[scarNext]=ry;

    scarNext=(scarNext+1)%16;

    if(scarCount<16)
        scarCount++;
}

static s16 limit(s16 v,s16 m)
{
    return v>m?m:v< -m?-m:v;
}

static void enemies(void)
{
    u16 i;

    if(inv) inv--;
    if(boom) boom--;

    /* Homing rocket */

    if(rocket)
    {
        s16 j,target=-1,best=32767;
        s16 dx,dy,d;

        static const s16 wave[16]={
            0,2,4,6,7,6,4,2,
            0,-2,-4,-6,-7,-6,-4,-2
        };

        for(j=5;j>0;j--)
        {
            trailX[j]=trailX[j-1];
            trailY[j]=trailY[j-1];
        }

        trailX[0]=rx;
        trailY[0]=ry;

        age++;

        for(j=0;j<N;j++)
        {
            if(alive[j]&&
               ex[j]>=cam-16&&
               ex[j]<cam+336)
            {
                dx=ex[j]+8-rx;
                dy=GROUND-8-ry;

                d=(dx<0?-dx:dx)+
                  (dy<0?-dy:dy);

                if(d<best)
                {
                    best=d;
                    target=j;
                }
            }
        }

        /* 20 flight variations */

        if(age<12+pattern)
        {
            rvx=rd*(2+pattern%4)+
                wave[(age*(1+pattern%3)
                +pattern)%16]/2;

            rvy=wave[(age*(1+pattern%4)
                +pattern*3)%16]/2-2;
        }
        else if(target>=0)
        {
            dx=ex[target]+8-rx;
            dy=GROUND-8-ry;

            rvx=limit(dx,5);
            rvy=limit(dy,5);
        }
        else
        {
            rvx=rd*5;
            rvy=0;
        }

        rx+=rvx;
        ry+=rvy;

        if(ry<8) ry=8;

        if(age>150||
           rx<cam-24||
           rx>cam+344)
            rocket=0;

        else if(age>4&&solid(rx+4,ry+4))
            impact();
    }

    for(i=0;i<N;i++)
    {
        if(!alive[i]) continue;

        ex[i]+=ed[i];

        if(ex[i]<i*320+160||
           ex[i]>i*320+208)
            ed[i]=-ed[i];

        if(rocket&&
           rx+8>ex[i]&&rx<ex[i]+16&&
           ry+8>GROUND-16&&ry<GROUND)
        {
            alive[i]=0;
            impact();
            continue;
        }

        if(px+PW>ex[i]&&
           px<ex[i]+16&&
           py+PH>GROUND-16&&
           py<GROUND)
        {
            if(!inv)
            {
                hp--;
                inv=60;

                if(!hp)
                {
                    ending=180;
                    won=0;
                }
            }
        }
    }

    if(px>=3120&&!ending)
    {
        ending=300;
        won=1;
    }
}

static void draw(void)
{
    u16 n=0,i;
    s16 sx=px-cam;

    /* Player */

    if(!ending&&(!inv||(frame&4)))
    {
        VDP_setSpriteFull(
            n,sx,py,SPRITE_SIZE(3,4),
            TILE_ATTR_FULL(
                PAL0,TRUE,FALSE,
                !facing,BASE+HERO),
            n+1);

        n++;
    }

    /* Enemies */

    for(i=0;i<N;i++)
    {
        if(alive[i]&&
           ex[i]>=cam-16&&
           ex[i]<cam+320)
        {
            VDP_setSpriteFull(
                n,ex[i]-cam,GROUND-16,
                SPRITE_SIZE(2,2),
                TILE_ATTR_FULL(
                    PAL0,TRUE,FALSE,
                    FALSE,BASE+ENEMY),
                n+1);

            n++;
        }
    }

    /* Damage marks */

    for(i=0;i<scarCount;i++)
    {
        if(scarX[i]>=cam&&
           scarX[i]<cam+320)
        {
            VDP_setSpriteFull(
                n,scarX[i]-cam,scarY[i],
                SPRITE_SIZE(1,1),
                TILE_ATTR_FULL(
                    PAL0,TRUE,FALSE,
                    FALSE,BASE+SCAR),
                n+1);

            n++;
        }
    }

    /* Explosion */

    if(boom)
    {
        VDP_setSpriteFull(
            n,bx-cam,by,SPRITE_SIZE(1,1),
            TILE_ATTR_FULL(
                PAL0,TRUE,boom&2,
                boom&4,BASE+BLAST),
            n+1);

        n++;
    }

    /* Rocket smoke trail */

    if(rocket)
    {
        for(i=0;i<6;i+=2)
        {
            VDP_setSpriteFull(
                n,trailX[i]-cam,trailY[i],
                SPRITE_SIZE(1,1),
                TILE_ATTR_FULL(
                    PAL0,FALSE,FALSE,
                    FALSE,BASE+SMOKE),
                n+1);

            n++;
        }
    }

    /* Draw rocket */

    if(rocket)
    {
        VDP_setSpriteFull(
            n,rx-cam,ry,
            SPRITE_SIZE(1,1),
            TILE_ATTR_FULL(
                PAL0,TRUE,FALSE,
                rvx<0,BASE+ROCKET),
            n+1);

        n++;
    }

    /* Health hearts */

    for(i=0;i<3;i++)
    {
        VDP_setSpriteFull(
            n,8+i*12,8,
            SPRITE_SIZE(1,1),
            TILE_ATTR_FULL(
                PAL0,TRUE,FALSE,FALSE,
                BASE+(i<hp?HEART:EMPTYHEART)),
            n+1);

        n++;
    }

    VDP_setSpriteFull(
        n,-32,-32,SPRITE_SIZE(1,1),0,0);

    VDP_updateSprites(n+1,DMA);
}

int main(bool hardReset)
{
    u16 joy;

    VDP_setScreenWidth320();
    VDP_setPlaneSize(64,32,TRUE);
    JOY_init();

    PAL_setPalette(PAL0,palette,CPU);
    VDP_setBackgroundColor(1);

    graphics();
    resetGame();

    while(TRUE)
    {
        joy=JOY_readJoypad(JOY_1);
        frame++;

        if(!ending)
        {
            movePlayer(joy);
            enemies();
            cameraUpdate();
        }
        else
        {
            ending--;

            if(won)
            {
                VDP_drawText(
                    "MISSION COMPLETE!",11,11);

                VDP_drawText(
                    "CONGRATULATIONS!",12,13);
            }
            else
            {
                VDP_drawText(
                    "GAME OVER",15,12);
            }

            if(!ending)
                resetGame();
        }

        draw();
        prev=joy;

        SYS_doVBlankProcess();
    }

    return 0;
}
