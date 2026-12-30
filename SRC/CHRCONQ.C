/* World Conquest 1.0a for The Major BBS 6 (Cheersoft, 1994).

   A game of conquest for up to six players.  Each player starts with an equal
   share of the 42 countries; reinforcements arrive at regular intervals, more
   of them for whole continents.  Who holds all the countries wins. */

#include "gcomm.h"
#include "majorbbs.h"
#include "bbsutils.h"
#include "chrconq.h"

#define COUNTRIES   42             /* countries on the map                 */
#define NEIGHBORS   6              /* most neighbors of a country          */
#define SEATS       6              /* most players in a game               */
#define SCORESIZ    500            /* size of a high-score record          */

/* substates of a user (the others are message numbers) */
#define MENU        1              /* at the main menu                     */

/* game.status[] */
#define READY       1              /* wants the game to begin              */
#define PLAYING     2              /* still in the game                    */
#define LEFT        4              /* left the game while it was running   */
#define ON_MAP      8              /* is looking at a map                  */

/* game.flags */
#define RUNNING     1              /* the game has begun                   */

/* game.map[]: the map a player is looking at */
#define WORLD_MAP     0
#define AFRICA_MAP    1
#define ASIA_MAP      2
#define AUSTRALIA_MAP 3
#define EUROPE_MAP    4
#define NORTH_MAP     5
#define SOUTH_MAP     6

/* registered */
#define DEMO        0              /* not registered, no game played yet   */
#define REGISTERED  1
#define DEMO_USED   2              /* not registered, today's game is used */

struct game {
     char count;                   /* number of players                    */
     char players[SEATS];          /* their channels                       */
     char status[SEATS];           /* what they are doing                  */
     char flags;
     char map[SEATS];              /* which map they are looking at        */
};

struct player {                    /* one for each channel                 */
     char game;                    /* index of the game                    */
     char seat;                    /* index in the game's players[]        */
     char reserve;                 /* armies not yet placed                */
     char from;                    /* the attack: from this country        */
     char to;                      /*             to this one              */
};

struct land {                      /* a country in one game                */
     char armies;
     char owner;                   /* seat of the owner                    */
};

struct score {                     /* record of CHRCONQ.DAT                */
     char key[40];                 /* points and User-ID, for sorting      */
     char userid[UIDSIZ];
     int points;
     char spare[SCORESIZ-40-UIDSIZ-2];
};

void EXPORT init__chrconq(void);
void reinforce(void);
int play(void);
void list_games(void);
void leave_game(int number);
void join_game(int number);
void show_game(void);
void show_countries(void);
void begin_game(void);
void roll_attack(char *dice, char count);
void roll_defense(char *dice, char count);
void compare_dice(char attack, char defense);
void close_files(void);
int is_won(char number);
int is_last_land(char seat, char number);
void update_maps(char number, char country);
void hang_up(void);
void make_code(void);
void show_scores(void);
void add_score(int points);

char *country_names[COUNTRIES+1] = {
     "No Country",
     "New Guinea",
     "E. Australia",
     "W. Australia",
     "Borneo",
     "Siam",
     "India",
     "Iran",
     "Afghanistan",
     "Ural",
     "China",
     "Siberia",
     "Taimyr",
     "Irkutsk",
     "Mongolia",
     "Japan",
     "Kamchatka",
     "Alaska",
     "Alberta",
     "W. US",
     "C. America",
     "E. US",
     "Ontario",
     "Yukon",
     "Quebec",
     "Greenland",
     "England",
     "Scandinavia",
     "France",
     "Germany",
     "Ukraine",
     "Italy",
     "Spain",
     "Libya",
     "E. Africa",
     "Madagascar",
     "S. Africa",
     "Congo",
     "W. Africa",
     "Brazil",
     "Argentina",
     "Peru",
     "Venezuela"
};

char borders[COUNTRIES+1][NEIGHBORS] = {
     {0, 0, 0, 0, 0, 0},   /* 0: No Country */
     {2, 3, 4, 0, 0, 0},   /* 1: New Guinea */
     {1, 3, 0, 0, 0, 0},   /* 2: E. Australia */
     {1, 2, 4, 0, 0, 0},   /* 3: W. Australia */
     {1, 3, 5, 0, 0, 0},   /* 4: Borneo */
     {4, 6, 10, 0, 0, 0},   /* 5: Siam */
     {5, 7, 8, 10, 0, 0},   /* 6: India */
     {6, 8, 30, 31, 33, 34},   /* 7: Iran */
     {6, 7, 9, 10, 30, 0},   /* 8: Afghanistan */
     {8, 10, 11, 30, 0, 0},   /* 9: Ural */
     {5, 6, 8, 9, 11, 14},   /* 10: China */
     {9, 10, 12, 13, 14, 0},   /* 11: Siberia */
     {11, 13, 16, 0, 0, 0},   /* 12: Taimyr */
     {11, 12, 14, 16, 0, 0},   /* 13: Irkutsk */
     {10, 11, 13, 15, 16, 0},   /* 14: Mongolia */
     {14, 16, 0, 0, 0, 0},   /* 15: Japan */
     {12, 13, 14, 15, 17, 0},   /* 16: Kamchatka */
     {16, 18, 23, 0, 0, 0},   /* 17: Alaska */
     {17, 19, 22, 23, 0, 0},   /* 18: Alberta */
     {18, 20, 21, 22, 0, 0},   /* 19: W. US */
     {19, 21, 42, 0, 0, 0},   /* 20: C. America */
     {19, 20, 22, 24, 0, 0},   /* 21: E. US */
     {18, 19, 21, 23, 24, 0},   /* 22: Ontario */
     {17, 18, 22, 25, 0, 0},   /* 23: Yukon */
     {21, 22, 25, 0, 0, 0},   /* 24: Quebec */
     {23, 24, 26, 0, 0, 0},   /* 25: Greenland */
     {25, 27, 28, 0, 0, 0},   /* 26: England */
     {26, 28, 29, 30, 0, 0},   /* 27: Scandinavia */
     {26, 27, 29, 32, 0, 0},   /* 28: France */
     {27, 28, 30, 31, 32, 0},   /* 29: Germany */
     {7, 8, 9, 27, 29, 31},   /* 30: Ukraine */
     {7, 29, 30, 32, 33, 38},   /* 31: Italy */
     {28, 29, 31, 38, 0, 0},   /* 32: Spain */
     {7, 31, 34, 38, 0, 0},   /* 33: Libya */
     {7, 33, 35, 36, 37, 38},   /* 34: E. Africa */
     {34, 36, 0, 0, 0, 0},   /* 35: Madagascar */
     {34, 35, 37, 0, 0, 0},   /* 36: S. Africa */
     {34, 36, 38, 0, 0, 0},   /* 37: Congo */
     {31, 32, 33, 34, 37, 39},   /* 38: W. Africa */
     {38, 40, 41, 42, 0, 0},   /* 39: Brazil */
     {39, 41, 0, 0, 0, 0},   /* 40: Argentina */
     {39, 40, 42, 0, 0, 0},   /* 41: Peru */
     {20, 39, 41, 0, 0, 0}    /* 42: Venezuela */
};

char continent_of[COUNTRIES+1] = {
     0, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2, 2,
     2, 2, 2, 5, 5, 5, 5, 5, 5, 5, 5, 5, 4, 4,
     4, 4, 4, 4, 4, 1, 1, 1, 1, 1, 1, 6, 6, 6,
     6
};

char *continent_names[7] = {
     "Continents",
     "Africa",
     "Asia",
     "Australia",
     "Europe",
     "N. America",
     "S. America"
};

#include "lictable.h"

struct module conquest_module = {
     "",                           /*    description for main menu         */
     NULL,                         /*    user logon supplemental routine   */
     play,                         /*    input routine if selected         */
     dfsthn,                       /*    status-input routine if selected  */
     NULL,                         /*    "injoth" routine for this module  */
     NULL,                         /*    user logoff supplemental routine  */
     hang_up,                      /*    hangup (lost carrier) routine     */
     NULL,                         /*    midnight cleanup routine          */
     NULL,                         /*    delete-account routine            */
     close_files                   /*    finish-up (sys shutdown) routine  */
};

char deck[COUNTRIES];              /* the countries, shuffled              */
char valid_code[9];
char registered;
int starting_armies;
int max_reserve;
int interval;                      /* seconds between reinforcements       */
int number_of_games;
struct game *games;
struct game *gp;                   /* the current user's game              */
struct score score;
struct land *lands;                /* COUNTRIES for each game              */
struct land *land;                 /* the country the armies come from     */
struct land *target;               /* the country attacked or moved to     */
struct player *players;
struct player *pp;                 /* the current user                     */
FILE *messages;
BTVFILE *scores;

#define my_game          games[pp->game]
#define my_status        games[pp->game].status[pp->seat]
#define my_map           games[pp->game].map[pp->seat]
#define land_of(n)       lands[pp->game*COUNTRIES+(n)-1]
#define show_land(message,n)  prfmsg(message,spr("%d",land_of(n).armies), \
                                     spr("%d",land_of(n).owner+1))

void EXPORT init__chrconq(void)
{
     char code[10];

     stzcpy(conquest_module.descrp,gmdnam("CHRCONQ.MDF"),MNMSIZ);
     register_module(&conquest_module);
     registered=DEMO;
     messages=opnmsg("chrconq.mcv");
     scores=opnbtv("chrconq.dat",SCORESIZ);
     starting_armies=numopt(UNITST,100,250);
     max_reserve=numopt(MAXRSV,0,32);
     interval=numopt(REINFR,60,300);
     number_of_games=numopt(NMBGMS,1,50);
     strcpy(code,stgopt(ACTCOD));
     games=(struct game *)alczer(number_of_games*sizeof(struct game));
     lands=(struct land *)alczer(number_of_games*COUNTRIES*sizeof(struct land));
     players=(struct player *)alczer(nterms*sizeof(struct player));
     make_code();
     if (sameas(valid_code,code)) {
          shocst("World Conquest v1.0a - Registered","Support BBS:908-972-2387");
          registered=REGISTERED;
     }
     else {
          shocst("World Conquest v1.0a - Demo","Call 908-536-6985 or 201-624-1394 to Register");
     }
     rtkick(interval,reinforce);
}

void reinforce(void)               /* new armies for everybody             */
{
     char i, seat, channel;
     char held[6];                 /* countries held, by continent         */
     char total, armies, n;

     setmbk(messages);
     for (i=0; i<number_of_games; i++) {
          gp=&games[i];
          if (gp->flags&RUNNING) {
               for (seat=0; seat<gp->count; seat++) {
                    held[0]=0;
                    held[1]=0;
                    held[2]=0;
                    held[3]=0;
                    held[4]=0;
                    held[5]=0;
                    armies=0;
                    total=0;
                    if (gp->status[seat] == (READY|PLAYING) || gp->status[seat] == (READY|PLAYING|ON_MAP)) {
                         channel=gp->players[seat];
                         pp=&players[channel];
                         for (n=0; n<COUNTRIES; n++) {
                              land=&land_of(n);   /* Original: one country off */
                              if (land->owner == seat) {
                                   held[continent_of[n+1]-1]++;
                                   total++;
                              }
                         }
                         armies=armies+total/3;
                         if (held[0] == 6) {
                              armies=armies+3;
                         }
                         if (held[1] == 12) {
                              armies=armies+7;
                         }
                         if (held[2] == 4) {
                              armies=armies+2;
                         }
                         if (held[3] == 7) {
                              armies=armies+5;
                         }
                         if (held[4] == 8) {
                              armies=armies+5;
                         }
                         if (held[5] == 4) {
                              armies=armies+2;
                         }
                         if (pp->reserve > max_reserve) {
                              if (my_status&ON_MAP) {
                                   prfmsg(SHTADD,armies,max_reserve+armies);
                                   prfmsg(MAPEND);
                              }
                              else {
                                   prfmsg(PENLTY,armies+max_reserve,armies+pp->reserve);
                              }
                              pp->reserve=max_reserve+armies;
                         }
                         else {
                              pp->reserve+=armies;
                              if (my_status&ON_MAP) {
                                   prfmsg(SHTADD,armies,pp->reserve);
                                   prfmsg(MAPEND);
                              }
                              else {
                                   prfmsg(UNIADD,armies,pp->reserve);
                              }
                         }
                         outprf(channel);
                    }
               }
          }
     }
     rstmbk();
     rtkick(interval,reinforce);
}

int play(void)                     /* a line from a user                   */
{
     int from, to, n;
     int i;
     char attack[3], defense[2];

     setmbk(messages);
     pp=&players[usrnum];
     btuxnf(usrnum,0,19);
     switch (usrptr->substt) {
     case 0:
          prfmsg(CONQST);
          usrptr->substt=MENU;
          outprf(usrnum);
          break;
     case MENU:
          if (margc == 1 && sameas(margv[0],"J")) {
               if (registered >= DEMO_USED) {
                    prf("Unregistered Copy - Ask your Sysop to register this game,\r");
                    prf("Otherwise only one game of World Conquest may be played per\r");
                    prf("day.  Please call Cheersoft to register: 908-536-6985 voice");
                    prf("or, if there is no answer there call 201-624-1394!");
                    outprf(usrnum);
                    rstrxf();
                    return(0);
               }
               list_games();
               prfmsg(JOINED);
               usrptr->substt=JOINED;
          }
          else if (margc == 1 && sameas(margv[0],"W")) {
               list_games();
               prfmsg(WATCHG);
               usrptr->substt=WATCHG;
          }
          else if (margc == 1 && sameas(margv[0],"I")) {
               prfmsg(INSTRC);
               usrptr->substt=INSTRC;
          }
          else if (margc == 1 && sameas(margv[0],"H")) {
               show_scores();
               return(1);
          }
          else if (margc == 1 && sameas(margv[0],"X")) {
               prfmsg(EXITGM);
               outprf(usrnum);
               rstrxf();
               return(0);
          }
          else {
               prfmsg(CONQST);
          }
          outprf(usrnum);
          break;
     case INSTRC:
          if (margc == 1 && sameas(margv[0],"1")) {
               prfmsg(GINFO1);
               outprf(usrnum);
               usrptr->substt=MENU;
               return(1);
          }
          else if (margc == 1 && sameas(margv[0],"2")) {
               prfmsg(GINFO2);
               outprf(usrnum);
               usrptr->substt=MENU;
               return(1);
          }
          else if (margc == 1 && sameas(margv[0],"3")) {
               prfmsg(GINFO3);
               outprf(usrnum);
               usrptr->substt=MENU;
               return(1);
          }
          else if (margc == 1 && sameas(margv[0],"4")) {
               prfmsg(GINFO4);
               outprf(usrnum);
               usrptr->substt=MENU;
               return(1);
          }
          else if (margc == 1 && sameas(margv[0],"X")) {
               prfmsg(CONQST);
               usrptr->substt=MENU;
               outprf(usrnum);
               break;
          }
          else {
               prfmsg(INSTRC);
               outprf(usrnum);
               break;
          }
     case JOINED:
          if (margc == 1 && (from=atol(margv[0])) > 0 && from < number_of_games+1) {
               gp=&games[from-1];
               if (!gp->flags&RUNNING || gp->count == 0) {   /* works, as RUNNING is bit 0 */
                    if (gp->count == SEATS) {
                         prfmsg(ALRFUL);
                         outprf(usrnum);
                         break;
                    }
                    join_game(from-1);
                    show_game();
                    prfmsg(GAMEBG);
                    usrptr->substt=GAMEBG;
                    outprf(usrnum);
                    break;
               }
               else {
                    prfmsg(INPROG);
               }
          }
          else if (margc == 1 && sameas(margv[0],"x")) {
               prfmsg(CONQST);
               usrptr->substt=MENU;
               outprf(usrnum);
               break;
          }
          else {
               prfmsg(JOINED);
               outprf(usrnum);
               break;
          }
          outprf(usrnum);
          break;
     case GAMEBG:
          if (margc == 1 && sameto("S",margv[0])) {
               show_game();
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("B",margv[0])) {
               gp=&my_game;
               gp->status[pp->seat]|=READY;
               n=0;
               for (to=0; to<gp->count; to++) {
                    if (gp->status[to]&READY) {
                         n++;
                    }
               }
               if (gp->count > 1 && gp->count == n) {
                    begin_game();
                    return(1);
               }
               else {
                    prfmsg(TOBEGN);
                    outprf(usrnum);
                    break;
               }
          }
          else if (margc == 1 && sameto("W",margv[0])) {
               gp=&my_game;
               gp->status[pp->seat]&=~READY;
               prfmsg(TOBEGN);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameas(margv[0],"x")) {
               leave_game(pp->game);
               prfmsg(CONQST);
               outprf(usrnum);
               usrptr->substt=MENU;
               return(1);
          }
          else {
               show_game();
               outprf(usrnum);
               break;
          }
     case GAMEON:
          if (margc == 1 && sameto("O",margv[0])) {
               my_status&=~ON_MAP;
               show_countries();
               return(1);
          }
          else if (margc == 1 && sameto("MA",margv[0])) {
               my_status|=ON_MAP;
               prfmsg(WORLDM);
               prfmsg(MAPEND);
               my_map=WORLD_MAP;
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("U",margv[0])) {
               prfmsg(RUNITS,pp->reserve,max_reserve);
               if (my_status&ON_MAP) {
                    prfmsg(MAPEND);
               }
               outprf(usrnum);
               break;
          }
          else if (margc >= 1 && sameto("AT",margv[0])) {
               if (margc < 3) {
                    my_status&=~ON_MAP;
                    prfmsg(ATTHLP);
                    outprf(usrnum);
                    break;
               }
               if ((from=atol(margv[1])) > 0 && from < COUNTRIES+1 && (to=atol(margv[2])) > 0 && to < COUNTRIES+1) {
                    pp->from=from;
                    pp->to=to;
                    land=&land_of(from);
                    target=&land_of(to);
                    gp=&my_game;
                    if (land->owner != pp->seat) {
                         prfmsg(NOTOWN,country_names[from]);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    if (target->owner == pp->seat) {
                         prfmsg(ALROWN,country_names[to]);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    n=0;
                    for (i=0; i<NEIGHBORS; i++) {
                         if (borders[from][i] == to) {
                              n++;
                         }
                    }
                    if (n == 0) {
                         prfmsg(NOBORD,country_names[to],country_names[from]);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    if (land->armies < 2) {
                         prfmsg(FEWUNI);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    prfmsg(ATTMSG,country_names[from],country_names[to]);
                    if (land->armies > 3) {
                         if (target->armies > 1) {
                              roll_attack(attack,3);
                              prfmsg(OROLL,attack[0]+'0',attack[1]+'0',attack[2]+'0');
                              roll_defense(defense,2);
                              prfmsg(DROLL,defense[0]+'0',defense[1]+'0');
                              compare_dice(attack[0],defense[0]);
                              compare_dice(attack[1],defense[1]);
                         }
                         else {
                              roll_attack(attack,3);
                              prfmsg(OROLL,attack[0]+'0',attack[1]+'0',attack[2]+'0');
                              roll_defense(defense,1);
                              prfmsg(DROLL,defense[0]+'0',' ');
                              compare_dice(attack[0],defense[0]);
                         }
                    }
                    else if (land->armies > 2) {
                         if (target->armies > 1) {
                              roll_attack(attack,2);
                              prfmsg(OROLL,attack[0]+'0',attack[1]+'0',' ');
                              roll_defense(defense,2);
                              prfmsg(DROLL,defense[0]+'0',defense[1]+'0');
                              compare_dice(attack[0],defense[0]);
                              compare_dice(attack[1],defense[1]);
                         }
                         else {
                              roll_attack(attack,2);
                              prfmsg(OROLL,attack[0]+'0',attack[1]+'0',' ');
                              roll_defense(defense,1);
                              prfmsg(DROLL,defense[0]+'0',' ');
                              compare_dice(attack[0],defense[0]);
                         }
                    }
                    else if (land->armies > 1) {
                         if (target->armies > 1) {
                              roll_attack(attack,1);
                              prfmsg(OROLL,attack[0]+'0',' ',' ');
                              roll_defense(defense,2);
                              prfmsg(DROLL,defense[0]+'0',defense[1]+'0');
                              compare_dice(attack[0],defense[0]);
                         }
                         else {
                              roll_attack(attack,1);
                              prfmsg(OROLL,attack[0]+'0',' ',' ');
                              roll_defense(defense,1);
                              prfmsg(DROLL,defense[0]+'0',' ');
                              compare_dice(attack[0],defense[0]);
                         }
                    }
                    if (target->armies == 0) {
                         if (is_last_land(target->owner,pp->game) == 1) {
                              add_score(1);
                              prfmsg(KILLED,uacoff(gp->players[target->owner])->userid);
                              if (my_status&ON_MAP) {
                                   prfmsg(MAPEND);
                              }
                              outprf(usrnum);
                              n=usrnum;
                              prfmsg(TAKENC,usaptr->userid,country_names[to]);
                              prfmsg(YOUDON,usaptr->userid);
                              curusr(gp->players[target->owner]);
                              add_score(-2);
                              gp->status[target->owner]&=~PLAYING;
                              usrptr->substt=MENU;
                              prfmsg(CONQST);
                              outprf(usrnum);
                              curusr(n);
                         }
                         else {
                              outprf(usrnum);
                              n=usrnum;
                              prfmsg(TAKENC,usaptr->userid,country_names[to]);
                              curusr(gp->players[target->owner]);
                              outprf(usrnum);
                              curusr(n);
                         }
                         update_maps(pp->game,from);
                         update_maps(pp->game,to);
                         if (my_status&ON_MAP) {
                              prfmsg(CONQSH,country_names[to],land->armies-1);
                         }
                         else {
                              prfmsg(CONQUER,country_names[from],country_names[to],country_names[from],land->armies-1);
                         }
                         outprf(usrnum);
                         target->owner=land->owner;
                         if (is_won(pp->game)) {
                              add_score(gp->count+1);
                              prfmsg(WINNER);
                              gp->status[pp->seat]&=~ON_MAP;
                              outprf(usrnum);
                              gp->count=0;
                              gp->flags=0;
                              usrptr->substt=MENU;
                              prfmsg(CONQST);
                              outprf(usrnum);
                              break;
                         }
                         usrptr->substt=CONQUER;
                         return(1);
                    }
                    if (my_status&ON_MAP) {
                         prfmsg(MAPEND);
                    }
                    update_maps(pp->game,from);
                    update_maps(pp->game,to);
                    outprf(usrnum);
                    break;
               }
          }
          else if (margc >= 1 && sameto("MO",margv[0])) {
               if (margc < 4) {
                    my_status&=~ON_MAP;
                    prfmsg(MOVHLP);
                    outprf(usrnum);
                    break;
               }
               if ((from=atol(margv[1])) > 0 && from < COUNTRIES+1 && (to=atol(margv[2])) > 0 && to < COUNTRIES+1) {
                    land=&land_of(from);
                    target=&land_of(to);
                    if (land->armies > (n=atol(margv[3])) && land->owner == pp->seat && target->owner == pp->seat) {
                         land->armies=land->armies-n;
                         target->armies=target->armies+n;
                         prfmsg(UNIMOV,n,country_names[from],country_names[to]);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         update_maps(pp->game,from);
                         update_maps(pp->game,to);
                         return(1);
                    }
                    else {
                         prfmsg(MOVHLP);
                         my_status&=~ON_MAP;
                         outprf(usrnum);
                         break;
                    }
               }
               else {
                    prfmsg(MOVHLP);
                    my_status&=~ON_MAP;
                    outprf(usrnum);
                    break;
               }
          }
          else if (margc == 1 && sameto("AF",margv[0])) {
               my_status|=ON_MAP;
               my_map=AFRICA_MAP;
               prfmsg(AFRICA);
               show_land(AFRSPA, 32);
               show_land(AFRITA, 31);
               show_land(AFRIRA, 7);
               show_land(AFRWAF, 38);
               show_land(AFRLIB, 33);
               show_land(AFREAF, 34);
               show_land(AFRCON, 37);
               show_land(AFRBRA, 39);
               show_land(AFRMAD, 35);
               show_land(AFRSAF, 36);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("AS",margv[0])) {
               my_status|=ON_MAP;
               my_map=ASIA_MAP;
               prfmsg(MPASIA);
               show_land(ASIUKR, 30);
               show_land(ASIURA, 9);
               show_land(ASISIB, 11);
               show_land(ASITAI, 12);
               show_land(ASIKAM, 16);
               show_land(ASIALA, 17);
               show_land(ASIIRK, 13);
               show_land(ASIAFG, 8);
               show_land(ASIMON, 14);
               show_land(ASICHI, 10);
               show_land(ASIJAP, 15);
               show_land(ASIIRA, 7);
               show_land(ASIIND, 6);
               show_land(ASILIB, 33);
               show_land(ASISIA, 5);
               show_land(ASIBOR, 4);
               show_land(ASIEAF, 34);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("AU",margv[0])) {
               my_status|=ON_MAP;
               my_map=AUSTRALIA_MAP;
               prfmsg(AUSTRL);
               show_land(AUSSIA, 5);
               show_land(AUSBRN, 4);
               show_land(NGUINI, 1);
               show_land(WAUSTRL, 3);
               show_land(EAUSTRL, 2);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("EU",margv[0])) {
               my_status|=ON_MAP;
               my_map=EUROPE_MAP;
               prfmsg(EUROPE);
               show_land(EURGRN, 25);
               show_land(EURENG, 26);
               show_land(EURSCA, 27);
               show_land(EURUKR, 30);
               show_land(EURURA, 9);
               show_land(EURFRA, 28);
               show_land(EURGER, 29);
               show_land(EURAFG, 8);
               show_land(EURSPA, 32);
               show_land(EURITA, 31);
               show_land(EURIRA, 7);
               show_land(EURWAF, 38);
               show_land(EURLIB, 33);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("SO",margv[0])) {
               my_status|=ON_MAP;
               my_map=SOUTH_MAP;
               prfmsg(MAPSAM);
               show_land(SAMCAM, 20);
               show_land(SAMVEN, 42);
               show_land(SAMWAF, 38);
               show_land(SAMBRA, 39);
               show_land(SAMPER, 41);
               show_land(SAMARG, 40);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameto("NO",margv[0])) {
               my_status|=ON_MAP;
               my_map=NORTH_MAP;
               prfmsg(MAPNAM);
               show_land(NAMGRN, 25);
               show_land(NAMKAM, 16);
               show_land(NAMALA, 17);
               show_land(NAMYUK, 23);
               show_land(NAMENG, 26);
               show_land(NAMQUE, 24);
               show_land(NAMALB, 18);
               show_land(NAMONT, 22);
               show_land(NAMWUS, 19);
               show_land(NAMEUS, 21);
               show_land(NAMCAM, 20);
               show_land(NAMVEN, 42);
               prfmsg(MAPEND);
               outprf(usrnum);
               break;
          }
          else if (margc >= 1 && sameto("AD",margv[0])) {
               if (margc == 1) {
                    prfmsg(ADDHLP);
                    my_status&=~ON_MAP;
                    outprf(usrnum);
                    break;
               }
               if ((from=atol(margv[1])) > 0 && from < COUNTRIES+1) {
                    land=&land_of(from);
                    n=atol(margv[2]);
                    if (land->owner != pp->seat) {
                         prfmsg(NOTOWN,country_names[from]);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    if (pp->reserve < n || n < 1 || land->armies+n > 255) {
                         prfmsg(UNITOR);
                         if (my_status&ON_MAP) {
                              prfmsg(MAPEND);
                         }
                         outprf(usrnum);
                         break;
                    }
                    land->armies=land->armies+n;
                    pp->reserve=pp->reserve-n;
                    prfmsg(UNIDEP,n,country_names[from],land->armies);
                    if (my_status&ON_MAP) {
                         prfmsg(MAPEND);
                    }
                    outprf(usrnum);
                    update_maps(pp->game,from);
                    update_maps(pp->game,to);     /* Original: "to" has no value here */
                    return(1);
               }
               else {
                    prfmsg(CNTOOR);
                    outprf(usrnum);
                    break;
               }
          }
          else if (margc == 1 && (sameto("H",margv[0]) || sameas(margv[0],"?"))) {
               my_status&=~ON_MAP;
               prfmsg(CONHLP);
               outprf(usrnum);
               break;
          }
          else if (margc >= 1 && sameto("I",margv[0])) {
               if (margc != 1 && (from=atol(margv[1])) > 0 && from < COUNTRIES+1) {
                    land=&land_of(from);
                    gp=&my_game;
                    my_status&=~ON_MAP;
                    prfmsg(INFOSH,from,country_names[from],land->owner+1,uacoff(gp->players[land->owner])->userid,
                           land->armies,continent_names[continent_of[from]]);
                    outprf(usrnum);
                    break;
               }
               else {
                    prfmsg(INFHOW);
                    my_status&=~ON_MAP;
                    outprf(usrnum);
                    break;
               }
          }
          else if (margc == 1 && sameto("C",margv[0])) {
               my_status&=~ON_MAP;
               prfmsg(CNTHDR);
               for (from=0; from<COUNTRIES; from++) {
                    prf(" %2d %15s %2d %3d",from+1,country_names[from+1],lands[pp->game*COUNTRIES+from].owner+1,
                        lands[pp->game*COUNTRIES+from].armies);
                    if (from/3 != (from+1)/3) {
                         prf("\r");
                    }
               }
               outprf(usrnum);
               break;
          }
          else if (margc == 1 && sameas(margv[0],"EXITGAME")) {
               my_status&=~ON_MAP;
               my_status|=LEFT;
               my_status&=~PLAYING;
               add_score(-2);
               if (is_won(pp->game)) {
                    gp=&my_game;
                    for (from=0; from<SEATS; from++) {
                         if (!(gp->status[from]&LEFT) && gp->status[from]&PLAYING) {
                              n=gp->players[from];
                         }
                    }
                    i=usrnum;
                    curusr(n);
                    add_score(gp->count+1);
                    prfmsg(WINNER);
                    outprf(usrnum);
                    gp->count=0;
                    gp->flags=0;
                    usrptr->substt=MENU;
                    prfmsg(CONQST);
                    outprf(usrnum);
                    curusr(i);
                    pp->game=0;
               }
               usrptr->substt=MENU;
               prfmsg(CONQST);
               outprf(usrnum);
               break;
          }
          else {
               if (my_status&ON_MAP) {
                    prfmsg(GETHLP);
                    prfmsg(MAPEND);
                    outprf(usrnum);
                    break;
               }
               else {
                    show_game();
                    outprf(usrnum);
                    break;
               }
          }
          /* Original: an attack on or from a country that does not exist ends up here */
     case CONQUER:
          land=&land_of(pp->from);
          target=&land_of(pp->to);
          if (margc == 1 && (n=atol(margv[0])) > 0 && land->armies > n) {
               target->armies=target->armies+n;
               land->armies=land->armies-n;
               prfmsg(UNIMOV,n,country_names[pp->from],country_names[pp->to]);
               if (my_status&ON_MAP) {
                    prfmsg(MAPEND);
               }
               outprf(usrnum);
               update_maps(pp->game,pp->from);
               update_maps(pp->game,pp->to);
               usrptr->substt=GAMEON;
               return(1);
          }
          else {
               my_status&=~ON_MAP;
               prfmsg(CONQUER,country_names[pp->from],country_names[pp->to],country_names[pp->from],land->armies-1);
               outprf(usrnum);
               break;
          }
     case WATCHG:
          usrptr->substt=MENU;
          prfmsg(CONQST);
          outprf(usrnum);
          break;
     }
     return(1);
}

void list_games(void)
{
     int i, j;

     prfmsg(GAMHDR);
     for (i=0; i<number_of_games; i++) {
          gp=&games[i];
          prf("%2d -- ",i+1);
          if (gp->count == 0) {
               prfmsg(GAMEMP);
               outprf(usrnum);
          }
          else {
               if (!gp->flags&RUNNING) {
                    prfmsg(GAMORG);
               }
               else {
                    prfmsg(GAMIPR);
               }
          }
          if (gp->count != 0) {
               for (j=0; j<gp->count; j++) {
                    prf("      %s\r",uacoff(gp->players[j])->userid);
               }
          }
     }
}

void leave_game(int number)        /* the last player takes the seat       */
{
     pp=&players[usrnum];
     gp=&games[number];
     pp->game=0;
     gp->players[pp->seat]=gp->players[gp->count-1];
     players[gp->players[pp->seat]].seat=pp->seat;
     gp->status[pp->seat]=gp->status[gp->count-1];
     gp->status[gp->count-1]=0;
     gp->count--;
}

void join_game(int number)
{
     pp=&players[usrnum];
     gp=&games[number];
     pp->game=number;
     pp->seat=gp->count++;
     gp->players[pp->seat]=usrnum;
     gp->status[pp->seat]=PLAYING;
}

void show_game(void)               /* the players of the user's game       */
{
     int i;

     pp=&players[usrnum];
     gp=&my_game;
     prfmsg(GAMEIN,pp->game+1,(gp->flags&RUNNING) ? "in progress" : "being formed");
     for (i=0; i<gp->count; i++) {
          if (gp->flags&RUNNING) {
               prf("      %s (%s)\r",(gp->status[i]&LEFT) ? "Ghost Player" : uacoff(gp->players[i])->userid,
                   (gp->status[i]&PLAYING) ? "Currently Playing" : "Eliminated From Game");
          }
          else {
               prf("      %s (%s)\r",(gp->status[i]&PLAYING) ? uacoff(gp->players[i])->userid : "Ghost Player",
                   (gp->status[i]&READY) ? "Waiting To Begin" : "Waiting For More Players");
          }
     }
}

void show_countries(void)          /* the countries the user holds         */
{
     int i;

     pp=&players[usrnum];
     gp=&my_game;
     prfmsg(YOUOWN);
     for (i=0; i<COUNTRIES; i++) {
          land=&lands[pp->game*COUNTRIES+i];
          if (land->owner == pp->seat) {
               prf("#%2d  %-15s  %d\r",i+1,country_names[i+1],land->armies);
          }
     }
     outprf(usrnum);
}

void begin_game(void)
{
     int i;
     char n;
     int swap;

     if (registered == DEMO) {
          registered=DEMO_USED;
     }
     gp=&my_game;
     gp->flags|=RUNNING;
     n=usrnum;
     for (i=0; i<gp->count; i++) {
          curusr(gp->players[i]);
          players[usrnum].reserve=starting_armies/gp->count;
          prfmsg(GAMEON);
          outprf(usrnum);
          usrptr->substt=GAMEON;
     }
     curusr(n);
     for (i=0; i<COUNTRIES; i++) {
          deck[i]=i;
     }
     for (i=0; i<COUNTRIES; i++) {
          n=genrdn(0,COUNTRIES);
          swap=deck[n];
          deck[n]=deck[i];
          deck[i]=swap;
     }
     for (i=0; i<COUNTRIES; i++) {
          land=&lands[pp->game*COUNTRIES+deck[i]];
          land->owner=i%gp->count;
          land->armies=1;
          players[gp->players[i%gp->count]].reserve=players[gp->players[i%gp->count]].reserve-1;
     }
     n=usrnum;
     for (i=0; i<SEATS; i++) {     /* Original: also for empty seats       */
          curusr(gp->players[i]);
          show_countries();
     }
     curusr(n);
}

void roll_attack(char *dice, char count) /* up to three dice, highest first */
{
     char swap;

     dice[0]=0;
     dice[1]=0;
     dice[2]=0;
     dice[0]=genrdn(1,7);
     if (count > 1) {
          dice[1]=genrdn(1,7);
     }
     if (count > 2) {
          dice[2]=genrdn(1,7);
     }
     if (dice[1] > dice[0]) {
          swap=dice[0];
          dice[0]=dice[1];
          dice[1]=swap;
     }
     if (dice[2] > dice[0]) {
          swap=dice[0];
          dice[0]=dice[2];
          dice[2]=swap;
     }
     if (dice[1] < dice[2]) {
          swap=dice[1];
          dice[1]=dice[2];
          dice[2]=swap;
     }
}

void roll_defense(char *dice, char count) /* up to two dice, highest first */
{
     char swap;

     dice[0]=0;
     dice[1]=0;
     dice[0]=genrdn(1,7);
     if (count > 1) {
          dice[1]=genrdn(1,7);
     }
     if (dice[1] > dice[0]) {
          swap=dice[0];
          dice[0]=dice[1];
          dice[1]=swap;
     }
}

void compare_dice(char attack, char defense) /* one army dies              */
{
     if (attack > defense) {
          prfmsg(DEFDES);
          target->armies--;
     }
     else {
          prfmsg(OFFDES);
          land->armies--;
     }
}

void close_files(void)
{
     clsmsg(messages);
}

int is_won(char number)            /* is only one player left?             */
{
     int i, n;

     for (i=0, n=0; i<games[number].count; i++) {
          /* Original: the first test is always false, ! goes before & */
          if (!games[number].status[i]&LEFT || games[number].status[i]&PLAYING) {
               n++;
          }
     }
     if (n == 1) {
          return(1);
     }
     return(0);
}

int is_last_land(char seat, char number) /* does this player hold one country? */
{
     int i, n;

     n=0;
     for (i=0; i<COUNTRIES; i++) {
          if (lands[number*COUNTRIES+i].owner == seat) {
               n++;
          }
     }
     if (n == 1) {
          return(1);
     }
     return(0);
}

void update_maps(char number, char country) /* show a change to all who look at a map of it */
{
     int i;

     gp=&games[number];
     for (i=0; i<SEATS; i++) {
          if (gp->status[i]&ON_MAP) {
               switch (country) {
               case 1:
                    if (gp->map[i] == AUSTRALIA_MAP) {
                         show_land(NGUINI, 1);
                         outprf(gp->players[i]);
                    }
                    break;
               case 2:
                    if (gp->map[i] == AUSTRALIA_MAP) {
                         show_land(EAUSTRL, 2);
                         outprf(gp->players[i]);
                    }
                    break;
               case 3:
                    if (gp->map[i] == AUSTRALIA_MAP) {
                         show_land(WAUSTRL, 3);
                         outprf(gp->players[i]);
                    }
                    break;
               case 4:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIBOR, 4);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == AUSTRALIA_MAP) {
                         show_land(AUSBRN, 4);
                         outprf(gp->players[i]);
                    }
                    break;
               case 5:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASISIA, 5);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == AUSTRALIA_MAP) {
                         show_land(AUSSIA, 5);
                         outprf(gp->players[i]);
                    }
                    break;
               case 6:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIIND, 6);
                         outprf(gp->players[i]);
                    }
                    break;
               case 7:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRIRA, 7);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIIRA, 7);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURIRA, 7);
                         outprf(gp->players[i]);
                    }
                    break;
               case 8:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIAFG, 8);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURAFG, 8);
                         outprf(gp->players[i]);
                    }
                    break;
               case 9:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIURA, 9);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURURA, 9);
                         outprf(gp->players[i]);
                    }
                    break;
               case 10:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASICHI, 10);
                         outprf(gp->players[i]);
                    }
                    break;
               case 11:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASISIB, 11);
                         outprf(gp->players[i]);
                    }
                    break;
               case 12:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASITAI, 12);
                         outprf(gp->players[i]);
                    }
                    break;
               case 13:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIIRK, 13);
                         outprf(gp->players[i]);
                    }
                    break;
               case 14:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIMON, 14);
                         outprf(gp->players[i]);
                    }
                    break;
               case 15:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIJAP, 15);
                         outprf(gp->players[i]);
                    }
                    break;
               case 16:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIKAM, 16);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMKAM, 16);
                         outprf(gp->players[i]);
                    }
                    break;
               case 17:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIALA, 17);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMALA, 17);
                         outprf(gp->players[i]);
                    }
                    break;
               case 18:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMALB, 18);
                         outprf(gp->players[i]);
                    }
                    break;
               case 19:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMWUS, 19);
                         outprf(gp->players[i]);
                    }
                    break;
               case 20:
                    if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMCAM, 20);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMCAM, 20);
                         outprf(gp->players[i]);
                    }
                    break;
               case 21:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMEUS, 21);
                         outprf(gp->players[i]);
                    }
                    break;
               case 22:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMONT, 22);
                         outprf(gp->players[i]);
                    }
                    break;
               case 23:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMYUK, 23);
                         outprf(gp->players[i]);
                    }
                    break;
               case 24:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMQUE, 24);
                         outprf(gp->players[i]);
                    }
                    break;
               case 25:
                    if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURGRN, 25);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMGRN, 25);
                         outprf(gp->players[i]);
                    }
                    break;
               case 26:
                    if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURENG, 26);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMENG, 26);
                         outprf(gp->players[i]);
                    }
                    break;
               case 27:
                    if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURSCA, 27);
                         outprf(gp->players[i]);
                    }
                    break;
               case 28:
                    if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURFRA, 28);
                         outprf(gp->players[i]);
                    }
                    break;
               case 29:
                    if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURGER, 29);
                         outprf(gp->players[i]);
                    }
                    break;
               case 30:
                    if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIUKR, 30);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURUKR, 30);
                         outprf(gp->players[i]);
                    }
                    break;
               case 31:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRITA, 31);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURITA, 31);
                         outprf(gp->players[i]);
                    }
                    break;
               case 32:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRSPA, 32);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURSPA, 32);
                         outprf(gp->players[i]);
                    }
                    break;
               case 33:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRLIB, 33);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == ASIA_MAP) {
                         show_land(ASILIB, 33);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURLIB, 33);
                         outprf(gp->players[i]);
                    }
                    break;
               case 34:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFREAF, 34);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == ASIA_MAP) {
                         show_land(ASIEAF, 34);
                         outprf(gp->players[i]);
                    }
                    break;
               case 35:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRMAD, 35);
                         outprf(gp->players[i]);
                    }
                    break;
               case 36:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRSAF, 36);
                         outprf(gp->players[i]);
                    }
                    break;
               case 37:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRCON, 37);
                         outprf(gp->players[i]);
                    }
                    break;
               case 38:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRWAF, 38);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == EUROPE_MAP) {
                         show_land(EURWAF, 38);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMWAF, 38);
                         outprf(gp->players[i]);
                    }
                    break;
               case 39:
                    if (gp->map[i] == AFRICA_MAP) {
                         show_land(AFRBRA, 39);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMBRA, 39);
                         outprf(gp->players[i]);
                    }
                    break;
               case 40:
                    if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMARG, 40);
                         outprf(gp->players[i]);
                    }
                    break;
               case 41:
                    if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMPER, 41);
                         outprf(gp->players[i]);
                    }
                    break;
               case 42:
                    if (gp->map[i] == NORTH_MAP) {
                         show_land(NAMVEN, 42);
                         outprf(gp->players[i]);
                    }
                    else if (gp->map[i] == SOUTH_MAP) {
                         show_land(SAMVEN, 42);
                         outprf(gp->players[i]);
                    }
                    break;
               }
               prfmsg(MAPEND);
               outprf(gp->players[i]);
          }
     }
}

void hang_up(void)                 /* a user lost the connection           */
{
     int i, n, me;

     pp=&players[usrnum];
     if (pp->game != 0) {          /* Original: misses the first game      */
          gp=&my_game;
          if (gp->flags&RUNNING) {
               setmbk(messages);
               my_status|=LEFT;
               my_status&=~PLAYING;
               add_score(-2);
               if (is_won(pp->game)) {
                    gp=&my_game;
                    for (i=0; i<SEATS; i++) {
                         if (!(gp->status[i]&LEFT) && gp->status[i]&PLAYING) {
                              n=gp->players[i];
                         }
                    }
                    me=usrnum;
                    curusr(n);
                    add_score(gp->count+1);
                    prfmsg(WINNER);
                    outprf(usrnum);
                    gp->count=0;
                    gp->flags=0;
                    usrptr->substt=MENU;
                    prfmsg(CONQST);
                    outprf(usrnum);
                    curusr(me);
                    pp->game=0;
                    rstmbk();
               }
          }
          else {
               leave_game(pp->game);
          }
     }
}

#include "license.h"

void show_scores(void)             /* the ten best players                 */
{
     int i;

     setbtv(scores);
     prfmsg(HIGHHD);
     if (ahibtv(&score,0)) {
          prfmsg(HIGLIN,1,score.points,score.userid);
     }
     for (i=0; i<9; i++) {
          if (altbtv(&score,&score,0)) {
               prfmsg(HIGLIN,i+2,score.points,score.userid);
          }
     }
     outprf(usrnum);
}

void add_score(int points)         /* adds to the current user's points    */
{
     setbtv(scores);
     setmem(&score,SCORESIZ,0);
     if (acqbtv(&score,usaptr->userid,1)) {
          delbtv();
     }
     score.points+=points;
     if (score.points < 0) {
          score.points=0;
     }
     strcpy(score.userid,usaptr->userid);
     strcpy(score.key,spr("%5d%s",score.points,usaptr->userid));
     if (score.points > 0) {
          dinsbtv(&score);
     }
     rstbtv();
}
