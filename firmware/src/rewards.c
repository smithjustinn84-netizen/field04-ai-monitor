#include "rewards.h"

const int milestones[REWARD_COUNT] = {1, 5, 20, 50, 100};
const char *const prizes[REWARD_COUNT] = {"Sprout", "Pennant", "Bronze", "Silver", "Gold"};
int reward_level(int turns) {
    int n = 0;
    while (n < REWARD_COUNT && turns >= milestones[n]) n++;
    return n;
}

// A little terracotta pot, a stitched pennant and a cup with a marble foot.
// The stripe, cloth and enamel gem match the desk owner's color.
static const char plant[ICON_SIZE][ICON_SIZE + 1] = {
    "                    ",
    "           ######   ",
    "          #yygggg#  ",
    "         #yggggg#   ",
    "  #####  #gggdd#    ",
    " #yyggg# #gd###     ",
    "  #ggggg#d##        ",
    "   ##ddg#d#  ####   ",
    "     ###gd###yggg#  ",
    "        #g#ggggd#   ",
    "        #g#dd###    ",
    "   ##############   ",
    "   #wwllllllllam#   ",
    "   #llaaaaaaaamm#   ",
    "   ##############   ",
    "    #lmmmaammmm#    ",
    "    #laaawaaamm#    ",
    "     #laaaaamm#     ",
    "     #lammmmmm#     ",
    "      ########      "
};
static const char pennant[ICON_SIZE][ICON_SIZE + 1] = {
    "####################",
    "#wllllllaaaaaaaaaaa#",
    "####################",
    "  #mmmmmmmmmmmmmm#  ",
    "  #llaaaaaaaaaaam#  ",
    "  #laaaaawwaaaaam#  ",
    "  #laaaaawwaaaaam#  ",
    "  #laaaawwwwaaaam#  ",
    "  #lawwwwwwwwwwam#  ",
    "  #laaawwwwwwaaam#  ",
    "  #laaaawwwwaaaam#  ",
    "  #laaawwaawwaaam#  ",
    "  #laawaaaaaawaam#  ",
    "  #laaaaaaaaaaaam#  ",
    "  #llaaaaaaaaaamm#  ",
    "   ##laaaaaaamm##   ",
    "     ##laaamm##     ",
    "       ##am##       ",
    "         ##         ",
    "                    "
};
static const char trophy[ICON_SIZE][ICON_SIZE + 1] = {
    "    ############    ",
    "    #wLLLLLLLLL#    ",
    " ####LTTTTTTTTS#### ",
    "#LLL#LwTTTTTTTS#LLL#",
    "#T##LwwTTTTTTTSS##T#",
    "#T##LwTTTaaTTTSS##T#",
    "#S# #LTTallaTTS# #S#",
    "#TS##LTTammaTTS##ST#",
    " #TS#LTTTaaTTSS#ST# ",
    "  ##S#LTTTTTSS#S##  ",
    "    ##SLTTTSSS##    ",
    "      ##LTSs##      ",
    "        #LS#        ",
    "        #TS#        ",
    "       #LTSS#       ",
    "     ###LLLL###     ",
    "    #LLLLTTTTTS#    ",
    "   ##############   ",
    "   #ssssswwsssss#   ",
    "   ##############   "
};
uint32_t reward_pixel(int agent, int prize, int x, int y) {
    static const unsigned enamel[][3] = {
        {0xff9963, 0xffd398, 0xb34c3e}, {0x44dec7, 0x96ffe3, 0x237b89}, {0xa38cff, 0xe7beff, 0x68419c}
    };
    static const unsigned metal[][3] = {
        {0xe68a53, 0xffca98, 0x91412e}, {0xacc8e1, 0xedffff, 0x697ab4}, {0xffbd30, 0xfff093, 0xce662e}
    };
    char pixel = (prize == REWARD_PLANT ? plant : prize == REWARD_PENNANT ? pennant : trophy)[y][x];
    switch (pixel) {
    case '#': return 0x19132c;
    case 'w': return 0xfff6d1;
    case 'y': return 0xd3ee75;
    case 'g': return 0x60c96b;
    case 'd': return 0x21705a;
    case 's': return 0x594362;
    case 'a': return enamel[agent][0];
    case 'l': return enamel[agent][1];
    case 'm': return enamel[agent][2];
    case 'T': return metal[prize - REWARD_BRONZE][0];
    case 'L': return metal[prize - REWARD_BRONZE][1];
    case 'S': return metal[prize - REWARD_BRONZE][2];
    default: return 0;
    }
}
