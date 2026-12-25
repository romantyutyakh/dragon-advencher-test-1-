#include <genesis.h>

#define FLOOR 192
#define N 5
static const s16 px[N]={72,144,208,272,112};
static const s16 py[N]={152,120,152,96,72};
static const s16 pw[N]={48,40,48,32,32};
static const u32 dragon[8]={0x00022000,0x00222200,0x02223220,0x22222222,0x02222220,0x00222200,0x00200200,0x02202200};
static const u32 block[8]={0x44444444,0x45555554,0x45555554,0x44444444,0x44555544,0x44555544,0x44555544,0x44444444};
static void drawDragon(s16 x,s16 y,u16 flip){
 VDP_setSpriteFull(0,x,y,SPRITE_SIZE(1,1),TILE_ATTR_FULL(PAL0,TRUE,FALSE,flip,TILE_USER_INDEX),0);
 VDP_updateSprites(1,DMA);
}
int main(void){
 s32 x=24*16,y=(FLOOR-8)*16,vx=0,vy=0;
 u16 prev=0,face=0; bool grounded=TRUE;
 VDP_setScreenWidth320(); VDP_setBackgroundColor(1);
 PAL_setColor(1,RGB24_TO_VDPCOLOR(0x76b9ef)); PAL_setColor(2,RGB24_TO_VDPCOLOR(0x36ad49)); PAL_setColor(3,RGB24_TO_VDPCOLOR(0xffffff)); PAL_setColor(4,RGB24_TO_VDPCOLOR(0x87512c)); PAL_setColor(5,RGB24_TO_VDPCOLOR(0xd49a52));
 VDP_loadTileData(dragon,TILE_USER_INDEX,1,DMA); VDP_loadTileData(block,TILE_USER_INDEX+1,1,DMA);
 for(u16 i=0;i<40;i++)for(u16 j=24;j<28;j++) VDP_setTileMapXY(BG_A,TILE_ATTR_FULL(PAL0,FALSE,FALSE,FALSE,TILE_USER_INDEX+1),i,j);
 for(u16 i=0;i<N;i++)for(u16 j=0;j<pw[i]/8;j++) VDP_setTileMapXY(BG_A,TILE_ATTR_FULL(PAL0,FALSE,FALSE,FALSE,TILE_USER_INDEX+1),px[i]/8+j,py[i]/8);
 VDP_drawText("DRAGON ADVENTURE",2,1);
 while(TRUE){
 u16 k=JOY_readJoypad(JOY_1); s32 oldY=y;
 if(k&BUTTON_LEFT){vx-=3;face=1;}else if(k&BUTTON_RIGHT){vx+=3;face=0;}else vx=vx*3/4;
 s32 max=(k&BUTTON_B)?48:32; if(vx>max)vx=max;if(vx< -max)vx=-max;
 if((k&(BUTTON_A|BUTTON_C))&&!(prev&(BUTTON_A|BUTTON_C))&&grounded){vy=-85;grounded=FALSE;}
 x+=vx;if(x<0)x=0;if(x>312*16)x=312*16;
 vy+=5;if(vy>96)vy=96;y+=vy;grounded=FALSE;
 if(vy>=0){for(u16 i=0;i<N;i++){if(x+128>px[i]*16&&x<(px[i]+pw[i])*16&&oldY+128<=py[i]*16&&y+128>=py[i]*16){y=py[i]*16-128;vy=0;grounded=TRUE;break;}}}
 if(y>= (FLOOR-8)*16){y=(FLOOR-8)*16;vy=0;grounded=TRUE;}
 drawDragon(x/16,y/16,face);prev=k;SYS_doVBlankProcess();
 }
 return 0;
}
