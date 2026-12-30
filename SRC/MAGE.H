/* MAGE.H: Tele-Mage 2.20, limits, records and prototypes.  The names are ours. */

#define NUM_SPELLS      55
#define NUM_ODDS        14              /* what the computer mage knows of a player (percent)   */
#define NUM_QUEUE       5
#define NUM_AI          5               /* computer mages to choose from                        */
#define NUM_RANKS       13
#define NUM_LEVELS      10              /* levels that are gained by points                     */
#define MAX_LEVEL       14
#define RECORD_SIZE     100
#define OLD_RECORD_SIZE 50
#define FULL_HEALTH     20
#define FULL_MANA       100
#define NO_ONE          (-1)

/* state of the game (game) */
#define NO_GAME         0
#define GAME_STARTING   1
#define GAME_RUNNING    2

/* what a user sees of the game (player.view) */
#define VIEW_OFF        0
#define VIEW_ON         1
#define VIEW_OK         2

/* who gets a message, see send() */
#define OTHERS          0
#define ONLY            1

/* player.flags */
#define PLAYING         0x0001
#define ABORTING        0x0002
#define BLOCKING        0x0004
#define INSTANTLY       0x0008
#define PRISMATIC       0x0010
#define LOW_SPELLS      0x0020          /* cast no spell above the MAXFR12 level                */
#define TWISTED         0x0040
#define DISEASED        0x0080
#define USED_FIRE       0x0100          /* these three together give "quake"                    */
#define USED_FREEZE     0x0200
#define USED_WIND       0x0400

/* player.secrets: the secret spells found so far */
#define K_DEFENSELESS   0x0001
#define K_DISCHARGE     0x0002
#define K_BOGGLE        0x0004
#define K_ADDLE         0x0008
#define K_DISEASE       0x0010
#define K_FREEZE        0x0020
#define K_ENLIGHTEN     0x0040
#define K_BEESWARM      0x0080
#define K_RECHARGE      0x0100
#define K_VANISH        0x0200
#define K_STEALTH       0x0400
#define K_ARMOR         0x0800
#define K_DEATHWISH     0x1000
#define K_SUMMON        0x2000
#define K_ALL           0x7FFF

/* kinds of spells (spell.kind) */
#define SPECIAL         0
#define DAMAGE          1
#define HEALING         2
#define AFFLICTION      3
#define DEFENSE         4

/* spell.number */
#define S_NONE          0
#define S_LIGHTNING     1
#define S_BOOST         2
#define S_HEAL          3
#define S_BLOCK         4
#define S_SHIELD        5
#define S_DART          6
#define S_DRAIN         7
#define S_CONFUSION     8
#define S_ABSORB        9
#define S_REDIRECT      10
#define S_RESTORE       11
#define S_FIREBALL      12
#define S_BLESS         13
#define S_CURSE         14
#define S_INSTANT       15
#define S_BLAST         16
#define S_INVERT        17
#define S_PHASE         18
#define S_LEECH         19
#define S_FIRESTORM     20
#define S_PRISM         21
#define S_TIMESTOP      22
#define S_FORK          23
#define S_CLEANSE       24
#define S_AMNESIA       25
#define S_DEFENSELESS   26
#define S_DISCHARGE     27
#define S_TELEPATHY     28
#define S_SOULFIRE      29
#define S_EXORBITANT    30
#define S_BOGGLE        31
#define S_MANAROT       32
#define S_WHIRLWIND     33
#define S_ADDLE         34
#define S_TWIST         35
#define S_FUBAR         36
#define S_SYPHON        37
#define S_MAGNIFY       38
#define S_BLOODMANA     39
#define S_DISEASE       40
#define S_FREEZE        41
#define S_QUAKE         42
#define S_ENLIGHTEN     43
#define S_BEESWARM      44
#define S_RECHARGE      45
#define S_VANISH        46
#define S_STEALTH       47
#define S_ARMOR         48
#define S_DEATHWISH     49
#define S_CHAOS         50
#define S_SPHERE        51
#define S_THIEVE        52
#define S_SUMMON        53
#define S_RELEASE       54

/* the computer mage's opinion of its opponent (player.odds) */
#define O_CONFUSION     0
#define O_SHIELD        1
#define O_DART          2
#define O_TWIST         3
#define O_FIREBALL      4
#define O_BLAST         5
#define O_CURSE         6
#define O_LEECH         7
#define O_MANA          8               /* mana the opponent usually keeps                      */
#define O_REACTION      9               /* seconds before a spell hits                          */
#define O_MAGNIFY       10
#define O_SYPHON        11
#define O_RELEASE       12
#define O_SELF_TWIST    13

struct spell {
     char name[25];
     char description[60];
     int mana;
     int time;                          /* seconds it takes to cast                             */
     int level;                         /* -1: a secret spell                                   */
     int message;                       /* text of the spellbook                                */
     int kind;
     int number;
};

/* a user in the game; the entry after the last user is the computer mage */
struct player {
     int spell;                         /* being cast, an index of spells[]                     */
     int view;
     int mana;
     int time;                          /* seconds until the spell is cast                      */
     int focus;                         /* the target                                           */
     int health;
     int level;
     char deaths;                       /* today, at level 1                                    */
     unsigned kills;
     long score;
     unsigned shield;                   /* these are seconds left                               */
     unsigned absorb;
     unsigned curse;
     unsigned leech;
     unsigned freeze;
     unsigned magnify;                  /* points, not seconds                                  */
     unsigned bloodmana;
     int idle;
     unsigned armor;                    /* number of hits                                       */
     int leech_tick;
     int swarm_tick;
     int steal_tick;
     int victim;                        /* whose points are taken; oneself: nobody              */
     unsigned swarm;
     unsigned boggle;
     unsigned bless;
     unsigned manarot;
     unsigned phase;
     unsigned vanish;
     unsigned stealth;
     unsigned invert;
     int redirect;                      /* who gets the next spell                              */
     int fork;                          /* who gets the next spell as well                      */
     int confused;
     int max_health;
     int shield_hits;
     int lightning_hits;
     int exorbitant;
     unsigned flags;
     unsigned secrets;
     int spells_cast;
     int real_level;
     int inputs;                        /* against macros                                       */
     int aborts;
     int focuses;
     unsigned char odds[NUM_ODDS];
};

/* a record of NFOTMPLY.DAT, RECORD_SIZE bytes */
struct record {
     char userid[UIDSIZ];
     int level;
     int view;
     int max_health;
     int kills;
     long score;
     char may_summon;
     char deaths;
     char odds[NUM_ODDS + 1];
     char spare[41];
};

/* a record of NFOTM.DAT, the file of older versions */
struct old_record {
     char userid[UIDSIZ];
     int level;
     int view;
     int max_health;
     int kills;
     long score;
     char may_summon;
     char deaths;
     char spare[6];
};

/* a spell that the computer mage means to cast */
struct plan {
     int number;
     int target;
};

void EXPORT init__mage(void);
void debug_message(char *message);
void midnight_cleanup(void);
char *text_top(void);
char *text_high_mage(void);
char *name_of(int who);
char sex_of(int who);
char *text_top_score(void);
char *text_high_credits(void);
char *text_game(void);
char *text_class(void);
char *text_userid(void);
char *text_in_game(void);
char *text_level(void);
char *text_kills(void);
char *text_status(void);
char *text_score(void);
void announce_version(void);
void find_high_player(void);
int registered(void);
char *activation_code(void);
int mage_hook(int code);
void print_info(void);
void shut_down(void);
int log_on(void);
void new_record(void);
void delete_account(char *userid);
void hang_up(void);
void save_player(int who);
int mage_input(void);
int can_cast(int who, int spell);
int must_wait(int who);
void quit_game(void);
int may_play(void);
int in_channel(int who);
void send(int who, int only);
void announce_game(int who);
char *health_text(int health);
int find_player(char *name, int who);
int find_target(char *name);
int look_at(char *name);
int count_defenses(int who);
char *defenses(int who);
char *enchantments(int who);
char *afflictions(int who);
char *spell_of(int who);
char *redirect_of(int who);
char *fork_of(int who);
char *are_or_is(int who);
char *you_or_name(int who);
char *rank_of(int who);
void count_down(void);
void start_battle(void);
int count_players(void);
void list_mages(void);
void scan_users(void);
void list_spells(void);
char *focus_of(int who, int viewer);
int log_off(void);
void end_inactive_game(void);
void end_long_game(void);
void player_dies(int who);
void find_level(int who);
int mage_cast(char *name, int target);
void mage_focus(int target);
int mage_reacts(void);
void mage_abort(void);
int mage_undefends(void);
void mage_helps_itself(void);
void mage_attacks(void);
char *spell_name(int number);
void mage_thinks(void);
void reset_mage(void);
int mage_chance(int what);
void mage_learns(void);
void game_tick(void);
void cast_spell(int who);
void do_spell(int caster, int target, int spell, int by_prism);
void reset_player(int who);
char *article(int spell);

void timestop(int caster);
void chaos(int caster);
void firestorm(int caster);
void whirlwind(int caster);
void quake(int caster);
void soulfire(int caster);
void cleanse(int caster);
void defenseless(int caster);
void amnesia(int caster);
void fireball(int caster, int target, int by_prism);
void deathwish(int caster, int target, int by_prism);
void telepathy(int caster, int target, int by_prism);
void lightning(int caster, int target, int by_prism);
void discharge(int caster, int target, int by_prism);
void blast(int caster);
void dart(int caster, int target, int by_prism);
void prism(int caster);
void block(int caster, int target, int by_prism);
void armor(int caster, int target, int by_prism);
void enlighten(int caster, int target, int by_prism);
void shield(int caster, int target, int by_prism);
void invert(int caster, int target, int by_prism);
void magnify(int caster, int target, int by_prism);
void bloodmana(int caster, int target, int by_prism);
void release(int caster, int target, int by_prism);
void twist(int caster, int target, int by_prism);
void disease(int caster, int target, int by_prism);
void curse(int caster, int target, int by_prism);
void manarot(int caster, int target, int by_prism);
void leech(int caster, int target, int by_prism);
void beeswarm(int caster, int target, int by_prism);
void thieve(int caster, int target);
void summon(int caster, int target);
void freeze(int caster, int target, int by_prism);
void fubar(int caster, int target, int by_prism);
void boggle(int caster, int target, int by_prism);
void phase(int caster, int target, int by_prism);
void vanish(int caster, int target, int by_prism);
void stealth(int caster, int target, int by_prism);
void instant(int caster, int target, int by_prism);
void absorb(int caster, int target, int by_prism);
void heal(int caster, int target, int by_prism);
void sphere(int caster, int target);
void boost(int caster, int target, int by_prism);
void recharge(int caster, int target, int by_prism);
void drain(int caster, int target, int by_prism);
void syphon(int caster, int target, int by_prism);
void redirect(int caster);
void fork(int caster);
void confusion(int caster, int target, int by_prism);
void addle(int caster, int target);
void bless(int caster, int target, int by_prism);
void exorbitant(int caster);
void restore(int caster, int target, int by_prism);

int is_blessed(int who);
void add_health(int who, int amount, int no_limit, int reversed);
void add_mana(int who, int amount, int no_limit);
void take_health(int who, int amount, int blockable, int reversed);
void disturb(int who);
void random_focus(int who, int confuse);
void tell_spell(int caster, int target, int to_caster, int to_target, int to_others);
