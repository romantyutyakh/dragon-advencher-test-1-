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
