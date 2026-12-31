/* MAGE.C: Tele-Mage 2.20 for The Major BBS and Worldgroup (DOS), by InfoComm.
 *
 * Rebuilt from NFOTM.DLL of 1996-04-01.  The names and comments are ours.  Remarks that start with "Original:"
 * mark behaviour that looks like a mistake and is kept as it is.
 *
 * The game is a hook of the Entertainment Teleconference (GALETL).  Players cast spells at each other; once a
 * second game_tick() moves everything on.  A single player fights a mage played by the computer, which has the
 * player number nterms. */
#include "gcomm.h"
#include "majorbbs.h"
#ifndef GCWINNT
#include "plstuff.h"
#include "flash.h"
#include "etlapi.h"
#else
#include "wg3_compat.h"
#endif
#include "nfotm.h"
#include "mage.h"
#include "license.h"

long license_key = LICENSE_KEY; /* Module registration constant */
char *mage_version = "2.20"; /* Version shown in announcements */

int default_odds[NUM_ODDS] = {25, 50, 20, 90, 25, 90, 10, 10, 30, 1, 5, 40, 75, 40}; /* Initial opponent model for the computer mage */

char high_player[UIDSIZ] = "NONE"; /* the player with the highest score */
int high_level = 0; /* Level of the leading player */
int high_kills = 0; /* Kills by the leading player */
long high_score = 0; /* Best score on file */

struct spell spells[NUM_SPELLS] = { /* Spellbook indexed by spell number */
     {"none", "",
          0, 0, 0, NOSUCH, SPECIAL, S_NONE},
     {"lightning", "Lightning does 3 points of damage.",
          25, 5, 1, LIGHTNI, DAMAGE, S_LIGHTNING},
     {"boost", "Restores 30 mana.",
          0, 15, 1, BOOST, DEFENSE, S_BOOST},
     {"heal", "Minor healing which restores 2 life points.",
          20, 4, 1, HEAL, HEALING, S_HEAL},
     {"block", "Blocks next direct damage spell.",
          20, 6, 1, BLOCK, DEFENSE, S_BLOCK},
     {"shield", "Blocks direct damage for the next 3 seconds.",
          20, 0, 2, SHIELD, DEFENSE, S_SHIELD},
     {"dart", "A dart does 1 point of damage to target.",
          22, 3, 2, DART, DAMAGE, S_DART},
     {"drain", "Reduces a players mana by 30.",
          0, 15, 2, DRAIN, AFFLICTION, S_DRAIN},
     {"confusion", "Causes opponent to refocus on random player.",
          20, 4, 3, CONFUSI, AFFLICTION, S_CONFUSION},
     {"absorb", "Absorbs 1/2 of all damage for a 30 seconds.",
          20, 5, 3, ABSORB, DEFENSE, S_ABSORB},
     {"telepathy", "Get detailed info on another players status.",
          8, 0, 3, TELEPAT, SPECIAL, S_TELEPATHY},
     {"redirect", "Redirects the next spell cast at you to opponent.",
          25, 5, 4, REDIREC, AFFLICTION, S_REDIRECT},
     {"restore", "Major healing which restores 5 life points.",
          30, 10, 4, RESTORE, HEALING, S_RESTORE},
     {"twist", "Reverse next healing/damage spell.",
          25, 1, 4, TWIST, SPECIAL, S_TWIST},
     {"fireball", "Conjure a fireball that does 5 damage.",
          25, 10, 5, FIREBAL, DAMAGE, S_FIREBALL},
     {"bless", "Protection from curse and leech spells for a time",
          10, 5, 5, BLESS, DEFENSE, S_BLESS},
     {"whirlwind", "Confuses all players in game",
          30, 8, 5, WHIRLWI, AFFLICTION, S_WHIRLWIND},
     {"curse", "Keeps player from casting spells for 30 seconds.",
          30, 10, 6, CURSE, AFFLICTION, S_CURSE},
     {"instant", "Reduces the casting time of next spell to 0.",
          35, 1, 6, INSTANT, DEFENSE, S_INSTANT},
     {"manarot", "Causes players mana to degenerate for 30 seconds.",
          10, 10, 6, MANAROT, AFFLICTION, S_MANAROT},
     {"blast", "Does 6 damage to target, 3 to you, and can't be blocked.",
          45, 6, 7, BLAST, DAMAGE, S_BLAST},
     {"invert", "Reverses damage and healing effects for 25 seconds.",
          40, 2, 7, INVERT, SPECIAL, S_INVERT},
     {"fork", "Next spell is duplicated to target of fork.",
          40, 12, 7, FORK, AFFLICTION, S_FORK},
     {"phase", "Cannot be hit with direct damage for 45 seconds.",
          50, 15, 8, PHASE, DEFENSE, S_PHASE},
     {"amnesia", "Causes all spells being cast to be canceled.",
          15, 2, 8, AMNESIA, AFFLICTION, S_AMNESIA},
     {"syphon", "Takes 15 mana from target and gives it to caster.",
          0, 15, 8, SYPHON, AFFLICTION, S_SYPHON},
     {"leech", "Does 1 damage every 5 seconds for 60 seconds.",
          45, 20, 9, LEECH, AFFLICTION, S_LEECH},
     {"cleanse", "Removes all enchantments, afflicitions, and defenses.",
          35, 8, 9, CLEANSE, SPECIAL, S_CLEANSE},
     {"magnify", "Adds 1 to all health or damage for entire game.",
          30, 10, 9, MAGNIFY, SPECIAL, S_MAGNIFY},
     {"firestorm", "Cause 3 points of damage to all other players.",
          40, 10, 10, FIRESTO, DAMAGE, S_FIRESTORM},
     {"fubar", "Drain a players level for the rest of the game.",
          60, 15, 10, FUBAR, AFFLICTION, S_FUBAR},
     {"bloodmana", "Makes target lose 1 HP per spell for 60 seconds.",
          35, 1, 10, BLOODMA, AFFLICTION, S_BLOODMANA},
     {"release", "Causes target to release current spell instantly.",
          15, 0, 10, RELEASE, SPECIAL, S_RELEASE},
     {"prism", "Prisms next spell targeted at you to everyone else.",
          45, 5, 11, NODESC, SPECIAL, S_PRISM},
     {"timestop", "Freezes everyone else for 1 minute.",
          50, 30, 12, NODESC, AFFLICTION, S_TIMESTOP},
     {"defenseless", "Destroys all defenses in game.",
          10, 0, -1, NODESC, AFFLICTION, S_DEFENSELESS},
     {"discharge", "Release a bolt of energy at opponent.",
          0, 0, -1, NODESC, DAMAGE, S_DISCHARGE},
     {"soulfire", "Player-based damage spell.",
          28, 5, -1, NODESC, DAMAGE, S_SOULFIRE},
     {"exorbitant", "Removes 100 mana barrier for a time.",
          10, 10, -1, NODESC, DEFENSE, S_EXORBITANT},
     {"boggle", "Causes random focusing for 60 seconds.",
          45, 15, -1, NODESC, AFFLICTION, S_BOGGLE},
     {"addle", "Causes stealth confusion on a player.",
          0, 0, -1, NODESC, SPECIAL, S_ADDLE},
     {"disease", "Diseases another player.",
          25, 10, -1, NODESC, AFFLICTION, S_DISEASE},
     {"freeze", "Freeze a player for 60 seconds.",
          40, 15, -1, NODESC, AFFLICTION, S_FREEZE},
     {"quake", "Causes damage and confusion to all players.",
          50, 5, -1, NODESC, AFFLICTION, S_QUAKE},
     {"enlighten", "Gives target secret knowledge.",
          15, 5, -1, NODESC, DEFENSE, S_ENLIGHTEN},
     {"beeswarm", "Confusion and damage for 30 seconds.",
          35, 12, -1, NODESC, AFFLICTION, S_BEESWARM},
     {"recharge", "Completely refills mana pool.",
          0, 30, -1, NODESC, DEFENSE, S_RECHARGE},
     {"vanish", "Prevents other players from focusing on you.",
          40, 5, -1, NODESC, DEFENSE, S_VANISH},
     {"stealth", "Hides spell being cast from others.",
          25, 5, -1, NODESC, DEFENSE, S_STEALTH},
     {"armor", "Provides defense against direct damage spells.",
          20, 6, -1, NODESC, DEFENSE, S_ARMOR},
     {"deathwish", "Does 5 direct damage and drains mana to 0.",
          35, 15, -1, NODESC, AFFLICTION, S_DEATHWISH},
     {"chaos", "?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?\?",
          50, 25, -1, NODESC, SPECIAL, S_CHAOS},
     {"thieve", "Drain players points",
          25, 0, -1, NODESC, SPECIAL, S_THIEVE},
     {"summon", "Summon Black Ivy to fight opponent.",
          50, 10, -1, NODESC, SPECIAL, S_SUMMON},
     {"sphere of restoration", "Gatekeeper-only spell",
          0, 0, -1, NODESC, SPECIAL, S_SPHERE}
};

int debug_user = NO_ONE; /* gets the debug messages */
int summoned = NO_ONE;   /* whom the summoned mage fights */
int summoner = NO_ONE; /* Player who called the computer mage */
int deaths_high = 0; /* players of level HILEVEL and up that died */
int deaths_11 = 0;   /* ... of level 11 and up */
int deaths_12 = 0;   /* ... of level 12 and up */
int deaths = 0; /* Death count */
long points = 0; /* for the winner */
long pot = 0;    /* credits for the winner */
int practice = 0; /* Practice battle flag */
int bet = 0; /* Wager for the current battle */
int time_stopper = NO_ONE; /* Mage who stopped the clock */
int chaos_left = 0; /* Seconds of chaos remaining */
int time_stopped = 0; /* Time stop counter */

struct module mage_module = {"", /* the name comes from NFOTM.MDF */ /* Host callback table */
  log_on, NULL, NULL, NULL, log_off, hang_up, midnight_cleanup, delete_account, shut_down};

/* what the computer mage plans and remembers */
int mage_target; /* Computer mage's intended opponent */
int player_cast; /* the opponent has just cast a spell */
struct plan queue[NUM_QUEUE]; /* Planned casts in execution order */
int abort_at;      /* abort when the opponent has this time left */
int hit_confusion; /* how often a spell did what it was cast for ... */
int hit_shield; /* Shield successes */
int hit_dart; /* Dart successes */
int hit_twist; /* Twist successes */
int hit_fireball; /* Fireball successes */
int hit_blast; /* Blast successes */
int hit_curse; /* Curse successes */
int hit_leech; /* Leech successes */
int hit_syphon; /* Syphon successes */
int hit_release; /* Release successes */
int hit_self_twist; /* Self twist successes */
int try_confusion; /* ... and how often it was cast */
int try_shield; /* Shield attempts */
int try_dart; /* Dart attempts */
int try_twist; /* Twist attempts */
int try_fireball; /* Fireball attempts */
int try_blast; /* Blast attempts */
int try_curse; /* Curse attempts */
int try_leech; /* Leech attempts */
int try_syphon; /* Syphon attempts */
int try_release; /* Release attempts */
int try_self_twist; /* Self twist attempts */
int try_cast; /* Cast attempts */
int out_of_mana; /* Mana shortage counter */
int spare1, spare2, spare3, spare4; /* never used */
int dart_to_disturb; /* Interrupt attempt with Dart */
int leech_healed; /* Recovery during Leech */
int magnified; /* Magnify state */
int released; /* Release state */
int self_twisted; /* Opponent cast Twist on self */

struct player *player; /* the current user */
struct player *players; /* One slot per line plus the computer mage */
struct player *mage; /* for a moment, any player */
char mage_sex; /* Pronoun selection for the active mage */
char ai_sex[NUM_AI]; /* Pronoun selection by computer opponent */

/* the options of NFOTM.MSG */
int allow_high_mage; /* Enable the high mage encounter */
int high_mage_kills; /* Kill setting for the high mage */
int allow_bets; /* Permit credit wagers */
int default_bet; /* Initial wager */
int max_deaths; /* Daily limit on level-one deaths */
char *practice_name; /* Practice opponent's name */
char practice_sex; /* Practice opponent's pronouns */
char *high_mage_name; /* Name used in high mage announcements */
char high_mage_sex; /* High mage pronouns */
int high_mage_difficulty; /* High mage challenge setting */
int high_mage_level; /* High mage starting rank */
int high_mage_health; /* High mage starting hit points */
int high_mage_mana; /* High mage starting spell energy */
int allow_tagteams; /* Enable team play */
int tagteam_done; /* Team phase complete */
int adjust_step; /* Difficulty change per adjustment */
int adjust_difficulty; /* Automatic difficulty setting */
int opponent; /* the player that fights the computer mage */
int mage_playing; /* Computer opponent in play */
int use_sphere; /* Restoration sphere policy */
int no_adjusting; /* Suppress automatic adjustments */
int allow_ai; /* Enable computer opponents */
int difficulty; /* of the computer mage, 1 (hard) to 10 */
int ai_difficulty[NUM_AI]; /* Challenge level by opponent */
int high_level_from; /* HILEVEL */
int start_health; /* Initial hit points */
int max_level_for_12; /* Level cap for rank twelve */
int seconds_to_start; /* Pregame countdown */
int show_ad; /* Advertise the game */
int show_all_spells; /* Include all spells in the listing */
int default_view; /* Initial message preference */
int start_delay; /* Countdown length in seconds */
int game; /* Current battle phase */
int max_idle; /* Inactivity limit */
int min_spells; /* Minimum spell count */
int game_time; /* Normal battle time limit */
int practice_time; /* Practice time limit */
int time_left; /* Remaining battle time */
int idle_time; /* Elapsed inactivity */
int guardian; /* the fight for level 13 is on */
int high_player_credits; /* Credit setting for the leading player */
int private_channels; /* Private channel policy */
int limit_channel; /* Restrict play by channel */
int notify_all; /* Conference announcement scope */
long level_value[NUM_RANKS + 1]; /* points for a player of level 1 to 13 */
int level_points[NUM_LEVELS];    /* points needed for a level */
int limit_inputs; /* Enable input rate checks */
int input_limit; /* Input rate threshold */
int input_maximum; /* Maximum allowed input count */
int abort_limit; /* Cancellations allowed per player */
int focus_limit; /* Target changes allowed per player */
int guardian_secrets; /* Secret spells for the guardian */
char *mage_channel; /* Conference channel for play */
char *view_key; /* Access key for viewing */
char *activation; /* Configured registration text */
char *default_high_player; /* Fallback leader name */
char mage_name[UIDSIZ]; /* Active computer opponent's name */
char *ai_name[NUM_AI]; /* Names of computer opponents */
char spare_text[100]; /* never used */
int mage_state; /* Computer mage decision state */
#ifdef GCWINNT
MSGFILE *messages; /* Module message bank */
#else
FILE *messages; /* Module message bank */
#endif
FILE *debug_file; /* Diagnostic output */
BTVFILE *scores; /* Current Btrieve player file */
BTVFILE *old_scores; /* Legacy player file for conversion */
#ifdef GCWINNT
struct ffblk found; /* File search result */
#else
struct fndblk found; /* File search result */
#endif
struct old_record old_record; /* Legacy player being converted */
struct record record; /* Score record used for file I/O */

/* Read module options, open score files and register the conference hook. */
void EXPORT init__mage(void)
{
     int i;

     srand((unsigned)time(NULL));
     stzcpy(mage_module.descrp, gmdnam("NFOTM.MDF"), MNMSIZ);
     mage_state = register_module(&mage_module);
     messages = opnmsg("NFOTM.MCV");
     scores = opnbtv("nfotmply.dat", RECORD_SIZE);
     player = (struct player *)alczer(sizeof(struct player));
     players = (struct player *)alczer((nterms + 1) * sizeof(struct player));
     for (i = 0; i < nterms + 1; i++) {
          setmem(&players[i], sizeof(struct player), 0);
     }
     if (fnd1st(&found, "nfotm.dat", 0)) {
          shocst("TELEMAGE AUTO-UPDATE", "Converting player database...");
          old_scores = opnbtv("nfotm.dat", OLD_RECORD_SIZE);
          i = 0;
          while (slobtv(&old_record)) {
               int j;

               i++;
               strcpy(record.userid, old_record.userid);
               record.level = old_record.level;
               record.view = old_record.view;
               record.max_health = old_record.max_health;
               record.kills = old_record.kills;
               record.score = old_record.score;
               record.may_summon = old_record.may_summon;
               record.deaths = old_record.deaths;
               delbtv();
               setbtv(scores);
               if (!qeqbtv(record.userid, 0)) {
                    /* Original: fills in player, not record. */
                    for (j = 0; j < NUM_ODDS; j++) {
                         if (player->odds[j] == 0) {
                              player->odds[j] = default_odds[j];
                         }
                    }
                    insbtv(&record);
               }
               rstbtv();
          }
          clsbtv(old_scores);
#ifdef GCWINNT
          unlink(found.ff_name);
          if (fnd1st(&found, "nfotm.vir", 0)) {
               unlink(found.ff_name);
          }
#else
          unlink(found.name);
          if (fnd1st(&found, "nfotm.vir", 0)) {
               unlink(found.name);
          }
#endif
          shocst("TELEMAGE AUTO-UPDATE", "Complete! %d records updated", i);
     }
     setmbk(messages);
     view_key = stgopt(VIEWKEY);
     activation = stgopt(ACTCODE);
     default_high_player = stgopt(DEFHIP);
     default_view = tokopt(SHWMAGE, "ON", "OK", NULL);
     min_spells = numopt(NOCHEAT, 0, 20);
     adjust_difficulty = ynopt(AIEQUAL);
     allow_tagteams = ynopt(ATGTEAM);
     allow_bets = ynopt(ALLWBET);
     default_bet = numopt(DFTBET, 1, 10000);
     max_deaths = numopt(MAXDETH, 0, 100);
     limit_inputs = ynopt(MACSUP);
     adjust_step = numopt(AIEQNUM, 1, 19);
     abort_limit = numopt(ABRTLIM, 0, 100);
     focus_limit = numopt(FOCSLIM, 0, 100);
     use_sphere = ynopt(LAIUSR);
     guardian_secrets = ynopt(LAISTL);
     for (i = 0; i < NUM_AI; i++) {
          ai_name[i] = stgopt(AINAME1 + i * 4);
          ai_difficulty[i] = 11 - numopt(AILVEL1 + i * 4, 1, 10);
          if (tokopt(AISEX1 + i * 4, "MALE", NULL)) {
               ai_sex[i] = 'M';
          }
          else {
               ai_sex[i] = 'F';
          }
     }
     practice_name = stgopt(AINAMEP);
     if (tokopt(AISEXP, "MALE", NULL)) {
          practice_sex = 'M';
     }
     else {
          practice_sex = 'F';
     }
     high_mage_name = stgopt(AINAMEH);
     high_mage_difficulty = 11 - numopt(AILVELH, 1, 10);
     if (tokopt(AISEXH, "MALE", NULL)) {
          high_mage_sex = 'M';
     }
     else {
          high_mage_sex = 'F';
     }
     allow_high_mage = ynopt(ALWHIAI);
     high_mage_kills = numopt(HIAIKIL, 1, 50);
     high_mage_level = numopt(AIHILVL, 1, 13);
     high_mage_health = numopt(AIHIHIT, 1, 50);
     high_mage_mana = numopt(AIHIMAN, 1, 500);
     show_ad = ynopt(LOGONAD);
     show_all_spells = ynopt(SHOWALL);
     if (registered()) {
          limit_channel = ynopt(LMT2CHN);
     }
     else {
          limit_channel = 0;
     }
     notify_all = ynopt(NTFYALL);
     mage_channel = stgopt(TMCHANL);
     high_level_from = numopt(HILEVEL, 1, 10);
     start_health = numopt(HIFOR11, 5, 20);
     max_level_for_12 = numopt(MAXFR12, 1, 5);
     private_channels = ynopt(PRVTCHN);
     allow_ai = ynopt(ALLOWAI);
     start_delay = numopt(STRTME, 1, 600);
     high_player_credits = numopt(HICREDS, 0, 10000);
     max_idle = numopt(INACT, 1, 5000);
     game_time = numopt(GTIME, 1, 5000);
     practice_time = numopt(PGTIME, 1, 5000);
     for (i = 0; i < NUM_RANKS; i++) {
          level_value[i] = numopt(LVL01PL + i, 1, 1000);
     }
     level_value[NUM_RANKS] = 0;
     level_points[0] = 0;
     for (i = 1; i < NUM_LEVELS; i++) {
          level_points[i] = numopt(MINPT02 - 1 + i, 1, 1000);
     }
     register_textvar("MAGE_TOP", text_top);
     register_textvar("MAGE_TOP_SCORE", text_top_score);
     register_textvar("MAGE_CLASS", text_class);
     register_textvar("MAGE_LEVEL", text_level);
     register_textvar("MAGE_KILLS", text_kills);
     register_textvar("MAGE_STATUS", text_status);
     register_textvar("MAGE_SCORE", text_score);
     register_textvar("MAGE_USERID", text_userid);
     register_textvar("MAGE_INGAME", text_in_game);
     register_textvar("MAGE_GAME_STAT", text_game);
     register_textvar("MAGE_HIGH_CRED", text_high_credits);
     register_textvar("MAGE_HIGHAI", text_high_mage);
     rtkick(1, announce_version);
     rstmbk();
}

/* Debug messages go to a file and to the Sysop who typed "sys debug". */
void debug_message(char *message)
{
     if (debug_user > NO_ONE) {
          if ((debug_file = fopen("nfomage.dbg", "a+")) != NULL) {
               fprintf(debug_file, "%s\n", message);
               fclose(debug_file);
          }
          tlcpmt();
          pmlt("%s%s\r", "Tele-Mage Debug: ", message);
          outmlt(debug_user);
          clrmlt();
     }
}

/* The high player gets credits, and everyone may die again. */
void midnight_cleanup(void)
{
     if (high_player_credits) {
          /* A negative deduction adds the credits. */
          gdedcrd(high_player, high_player_credits * -1, 1, 0);
          shocst("TELE-MAGE HIGH PLAYER", "%s posted %d credits", high_player, high_player_credits);
     }
     setbtv(scores);
     if (slobtv(&record)) {
          do {
               record.deaths = 0;
               updbtv(&record);
          } while (snxbtv(&record));
     }
     rstbtv();
}

/* text variables */

char *text_top(void)
{
     return high_player;
}

/* Return the high mage name for message substitution. */
char *text_high_mage(void)
{
     return high_mage_name;
}

/* Resolve a player slot to a user ID or the computer mage's name. */
char *name_of(int who)
{
     if (who < nterms) {
          return uacoff(who)->userid;
     }
     return mage_name;
}

/* Return the sex used for the player's message substitutions. */
char sex_of(int who)
{
     if (who < nterms) {
          return uacoff(who)->sex;
     }
     return mage_sex;
}

/* Return the leading score for message substitution. */
char *text_top_score(void)
{
     static char text[10]; /* Result retained until the next call */

     sprintf(text, "%d", high_score);
     return text;
}

/* Return the credit adjustment for the leader for message substitution. */
char *text_high_credits(void)
{
     static char text[10]; /* Result retained until the next call */

     sprintf(text, "%d", high_player_credits * -1);
     return text;
}

/* Return the battle phase or countdown for message substitution. */
char *text_game(void)
{
     static char text[35]; /* Result retained until the next call */

     if (game == NO_GAME) {
          sprintf(text, "No game in progress");
     }
     else if (game == GAME_STARTING) {
          sprintf(text, "Game starts in %d seconds", seconds_to_start);
     }
     else if (game == GAME_RUNNING) {
          sprintf(text, "Game in progress");
     }
     return text;
}

/* Return the selected player's rank for message substitution. */
char *text_class(void)
{
     return rank_of(othusn);
}

/* Return the selected user ID for message substitution. */
char *text_userid(void)
{
     return uacoff(othusn)->userid;
}

/* Return an asterisk for a participating player for message substitution. */
char *text_in_game(void)
{
     if (players[othusn].flags & PLAYING) {
          return "*";
     }
     return " ";
}

/* Return the selected player level for message substitution. */
char *text_level(void)
{
     static char text[5]; /* Result retained until the next call */

     sprintf(text, "%d", players[othusn].level);
     return text;
}

/* Return the selected kill count for message substitution. */
char *text_kills(void)
{
     static char text[5]; /* Result retained until the next call */

     sprintf(text, "%d", players[othusn].kills);
     return text;
}

/* Return the view mode label for message substitution. */
char *text_status(void)
{
     char *status[] = {"OFF", "ON", "OK"}; /* Message preferences by view mode */

     return status[players[othusn].view];
}

/* Return the selected player score for message substitution. */
char *text_score(void)
{
     static char text[10]; /* Result retained until the next call */

     sprintf(text, "%d", players[othusn].score);
     return text;
}

/* Send the module version announcement. */
void announce_version(void)
{
     shocst("INFOCOMM: TELE-MAGE", "Tele-Mage version %s loaded", mage_version);
     if (registered() > 0) {
          shocst("TELE-MAGE: REGISTERED VERSION", "Registered version loaded");
     }
     else {
          shocst("TELE-MAGE: UNREGISTERED VERSION", "Call (901)372-8266 to register!");
     }
     find_high_player();
     addhook(NULL, mage_hook);
}

/* Scan the score file for the leading player. */
void find_high_player(void)
{
     setbtv(scores);
     if (slobtv(&record)) {
          strcpy(high_player, record.userid);
          high_level = record.level;
          high_kills = record.kills;
          high_score = record.score;
          while (snxbtv(&record)) {
               if (record.score > high_score || (record.score == high_score && record.kills > high_kills)) {
                    strcpy(high_player, record.userid);
                    high_level = record.level;
                    high_kills = record.kills;
                    high_score = record.score;
               }
          }
     }
     if (high_score <= 0) {
          strcpy(high_player, default_high_player);
     }
     rstbtv();
}

/* Test whether the installation is registered. */
int registered(void)
{
     if (sameas(activation_code(), activation) || sameas(bturno, EXEMPT_BOARD)) {
          return 1;
     }
     return 0;
}

/* The code that belongs to this BBS. */
char *activation_code(void)
{
     static char code[20];
     long number = 0;
     long key = 0;
     long first = 0;
     long bit = 1;
     long second = 0;
     char last_part[10];
     long bits[32];
     char first_part[20];
     int by_number; /* Numeric target selection */
     unsigned i;

     for (i = 0; i < 32; i++) {
          bits[i] = bit;
          bit = bit << 1;
     }
     number = atol(bturno);
     key = license_key;
     for (i = 0, by_number = 1; i < 32; i++) {
          if (by_number) {
               if (bits[31 - i] & number) {
                    first &= ~bits[i];
               }
               else {
                    first |= bits[i];
               }
               by_number = 0;
          }
          else {
               if (bits[31 - i] & key) {
                    first &= ~bits[i];
               }
               else {
                    first |= bits[i];
               }
               by_number = 1;
          }
     }
     for (i = 1; i < 32; i += 2) {
          if (bits[32 - i] & number) {
               second |= bits[(i + 1) / 2];
          }
          else {
               second &= ~bits[(i + 1) / 2];
          }
     }
     ultoa(second, last_part, 36);
     ultoa(first, first_part, 10);
     bit = atol(first_part);
     ultoa(bit, code, 36);
     strcpy(code, strupr(code));
     strcat(code, "-");
     strcat(code, strupr(last_part));
     return code;
}

/* called by the teleconference */
int mage_hook(int code)
{
     setbtv(scores);
     player = &players[usrnum];
     switch (code) {
     case TH_INFO:
          print_info();
          return 1;
     case TH_INPUT:
          return mage_input();
     }
     rstbtv();
     return 0;
}

/* Print the module information for the caller. */
void print_info(void)
{
     setmbk(messages);
     prfmsg(MGEINF2);
     rstmbk();
}

/* Close the module's files and release its resources. */
void shut_down(void)
{
#ifdef GCWINNT
     delhook(0);
#endif
     setbtv(scores);
     setmbk(messages);
     clsmsg(messages);
     clsbtv(scores);
}

/* Initialize the caller's Tele-Mage session. */
int log_on(void)
{
     int i;

     setbtv(scores);
     setmbk(messages);
     player = &players[usrnum];
     reset_player(usrnum);
     if (!acqbtv(&record, usaptr->userid, 0)) {
          new_record();
     }
     strcpy(player->odds, record.odds);
     for (i = 0; i < NUM_ODDS; i++) {
          if (player->odds[i] == 0) {
               player->odds[i] = default_odds[i];
          }
     }
     player->view = record.view;
     player->level = record.level;
     player->deaths = record.deaths;
     player->max_health = record.max_health;
     player->kills = record.kills;
     player->score = record.score;
     if (record.may_summon) {
          player->secrets |= K_SUMMON;
     }
     if (player->level < 1) {
          find_level(usrnum);
     }
     player->real_level = player->level;
     if (show_ad) {
          prfmlt(MAGEAD);
          outmlt(usrnum);
     }
     rstbtv();
     rstmbk();
     return 0;
}

/* Set initial values for a first-time player. */
void new_record(void)
{
     int i;

     strcpy(record.userid, usaptr->userid);
     record.level = 1;
     record.view = default_view;
     record.max_health = start_health;
     record.score = 0;
     record.may_summon = 0;
     record.kills = 0;
     for (i = 0; i < NUM_ODDS; i++) {
          record.odds[i] = default_odds[i];
     }
     record.odds[NUM_ODDS] = 0;
     insbtv(&record);
}

/* Remove the departing account's score record. */
void delete_account(char *userid)
{
     setbtv(scores);
     if (acqbtv(NULL, userid, 0)) {
          delbtv();
     }
     rstbtv();
}

/* Remove a disconnected caller from play. */
void hang_up(void)
{
     if (usrnum == debug_user) {
          debug_user = NO_ONE;
     }
     setmbk(messages);
     player = &players[usrnum];
     if ((player->flags & PLAYING) && game == GAME_RUNNING) {
          player_dies(usrnum);
     }
     else if (player->flags & PLAYING) {
          player->flags &= ~PLAYING;
     }
     save_player(usrnum);
     player->level = 1;
     player->real_level = 1;
     player->kills = 0;
     player->score = 0;
     rstmbk();
}

/* Copy the player's persistent statistics to the score file. */
void save_player(int who)
{
     if (who >= nterms) {
          return;
     }
     setbtv(scores);
     player = &players[who];
     acqbtv(&record, uacoff(who)->userid, 0);
     record.view = player->view;
     record.level = player->level;
     record.max_health = player->max_health;
     record.kills = player->kills;
     record.score = player->score;
     record.deaths = player->deaths;
     strcpy(record.odds, player->odds);
     if (player->secrets & K_SUMMON) {
          record.may_summon = 1;
     }
     else {
          record.may_summon = 0;
     }
     updbtv(&record);
     rstbtv();
}

/* Handles a line of input; 1 if it was for the game. */
int mage_input(void)
{
     int handled; /* Command recognized */
     int i;
     int target; /* Target player slot */

     handled = 0;
     setmbk(messages);
     if (sameas(margv[0], "mage")) {
          if (sameas(margv[1], "off")) {
               prfmlt(VIEWTOG, "OFF");
               prfmlt(MAGEOFF);
               if ((player->flags & PLAYING) && game == GAME_RUNNING) {
                    quit_game();
               }
               outmlt(usrnum);
               player->view = VIEW_OFF;
               handled = 1;
          }
          else if (sameas(margv[1], "on") && hasmkey(VIEWKEY)) {
               player->view = VIEW_ON;
               prfmlt(VIEWTOG, "ON");
               prfmlt(MAGEON);
               outmlt(usrnum);
               handled = 1;
          }
          else if (sameas(margv[1], "ok") && hasmkey(VIEWKEY)) {
               player->view = VIEW_OK;
               prfmlt(VIEWTOG, "OK");
               prfmlt(MAGEOK);
               outmlt(usrnum);
               handled = 1;
          }
          else if (sameas(margv[1], "help") || sameas(margv[1], "?")) {
               prfmlt(MHELP2);
               if (!registered()) {
                    pmlt("*** UNREGISTERED VERSION - Please ask your Sysop to register this game!\r");
               }
               tlcpmt();
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (sameas(margv[1], "info")) {
               prfmlt(MINFO);
               outmlt(usrnum);
               pmlt("\r                          Tele-Mage (c) 1995 InfoComm\r");
               pmlt("                  Voice: (901) 372-8266    BBS: (901) 382-5972\r");
               tlcpmt();
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (sameas(margv[1], "points")) {
               prfmlt(MGEPTH);
               for (i = 0; i < 10; i++) {
                    prfmlt(MGEPTS, i + 1, level_value[i]);
               }
               tlcpmt();
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (sameas(margv[1], "levels")) {
               prfmlt(MGELVH);
               for (i = 0; i < NUM_LEVELS; i++) {
                    prfmlt(MGELVL, i + 1, level_points[i]);
               }
               tlcpmt();
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (player->view == VIEW_OFF) {
               prfmlt(NOTON);
               outmlt(usrnum);
               handled = 1;
          }
          else if (sameas(margv[1], "start") && player->view) {
               if (may_play()) {
                    if (max_deaths && player->deaths >= max_deaths) {
                         prfmlt(DED4DAY);
                         outmlt(usrnum);
                         clrmlt();
                    }
                    else if (player->flags & PLAYING) {
                         prfmlt(ALRDY);
                         send(usrnum, ONLY);
                    }
                    else if (game == NO_GAME) {
                         player->flags |= PLAYING;
                         announce_game(usrnum);
                         game = GAME_STARTING;
                         prfmlt(USTART);
                         player->real_level = player->level;
                         send(usrnum, ONLY);
                         seconds_to_start = start_delay;
                         practice = 0;
                         rtkick(1, count_down);
                    }
                    else if (game == GAME_STARTING) {
                         player->flags |= PLAYING;
                         prfmlt(FGHTON);
                         if (bet) {
                              prfmlt(INBET, l2as(level_value[player->level - 1] * (long)bet));
                         }
                         send(usrnum, ONLY);
                         prfmlt(OTHFGT, usaptr->userid);
                         send(usrnum, OTHERS);
                         player->real_level = player->level;
                    }
                    else if (game == GAME_RUNNING) {
                         prfmlt(NOTNOW);
                         send(usrnum, ONLY);
                         handled = 1;
                    }
               }
               handled = 1;
          }
          else if (sameas(margv[1], "practice") && player->view) {
               if (may_play()) {
                    if (game == NO_GAME) {
                         player->flags |= PLAYING;
                         game = GAME_RUNNING;
                         practice = 1;
                         prfmlt(STRTPR);
                         player->real_level = player->level;
                         send(usrnum, ONLY);
                         seconds_to_start = start_delay;
                         rtkick(1, start_battle);
                    }
                    else {
                         prfmlt(NOPRAC);
                         outmlt(usrnum);
                         clrmlt();
                    }
               }
               handled = 1;
          }
          else if (sameas(margv[1], "bet") && player->view) {
               if (!allow_bets) {
                    prfmlt(NOBETS);
                    send(usrnum, ONLY);
               }
               else if (may_play()) {
                    if (player->flags & PLAYING) {
                         prfmlt(ALRDY);
                         send(usrnum, ONLY);
                    }
                    else if (game == NO_GAME) {
                         player->flags |= PLAYING;
                         if (margc == 3) {
                              if ((bet = atoi(margv[2])) <= 0 || bet >= 10000) {
                                   prfmlt(INVALBT);
                                   send(usrnum, ONLY);
                                   bet = 0;
                              }
                         }
                         else {
                              bet = default_bet;
                         }
                         if (bet) {
                              announce_game(usrnum);
                              game = GAME_STARTING;
                              prfmlt(USTART);
                              prfmlt(STRTBET, bet, l2as(level_value[player->level - 1] * (long)bet));
                              player->real_level = player->level;
                              send(usrnum, ONLY);
                              seconds_to_start = start_delay;
                              practice = 0;
                              rtkick(1, count_down);
                         }
                    }
                    else if (game == GAME_RUNNING) {
                         prfmlt(NOTNOW);
                         send(usrnum, ONLY);
                    }
               }
               handled = 1;
          }
          else if (sameas(margv[1], "scan")) {
               scan_users();
               handled = 1;
          }
          else if (sameas(margv[1], "quit")) {
               quit_game();
               handled = 1;
          }
     }
     else if (sameas(margv[0], "sys") && hasmkey(SYSKEY) && registered()) {
          if (margc == 3 && sameas(margv[1], "level")) {
               player->real_level = atoi(margv[2]);
               if (player->real_level > 0 && player->real_level < 15) {
                    player->level = player->real_level;
                    tlcpmt();
                    pmlt("Your level has been updated to %d\r", player->level);
               }
               else {
                    player->real_level = player->level;
                    tlcpmt();
                    pmlt("Levels must be from 1 - 14\r");
               }
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (margc == 3 && sameas(margv[1], "score")) {
               tlcpmt();
               pmlt("Your score is now %s\r", margv[2]);
               outmlt(usrnum);
               clrmlt();
               player->score = atoi(margv[2]);
               handled = 1;
          }
          else if (margc == 3 && sameas(margv[1], "kills")) {
               tlcpmt();
               pmlt("You now have %s kills.\r", margv[2]);
               outmlt(usrnum);
               clrmlt();
               player->kills = atoi(margv[2]);
               handled = 1;
          }
          else if (margc == 3 && sameas(margv[1], "ai")) {
               tlcpmt();
               i = atoi(margv[2]);
               if (i > 0 && i <= 10) {
                    difficulty = 11 - i;
                    pmlt("A.I. difficulty set to %d\r", i);
               }
               else {
                    pmlt("A.I. difficulty must be a number 0 - 10\r");
               }
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (margc == 2 && sameas(margv[1], "debug")) {
               tlcpmt();
               if (usrnum == debug_user) {
                    pmlt("Debug messages will now be sent to no one!\r", i);
                    debug_user = NO_ONE;
               }
               else {
                    pmlt("Debug messages will now be sent to you!\r");
                    debug_user = usrnum;
               }
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
          else if (margc == 2 && sameas(margv[1], "info")) {
               tlcpmt();
               prfmlt(SYSINFO, players[usrnum].odds[0], players[usrnum].odds[1], players[usrnum].odds[2],
                 players[usrnum].odds[3], players[usrnum].odds[4], players[usrnum].odds[5],
                 players[usrnum].odds[6], players[usrnum].odds[7], players[usrnum].odds[8],
                 players[usrnum].odds[9], players[usrnum].odds[10], players[usrnum].odds[11],
                 players[usrnum].odds[12], players[usrnum].odds[13]);
               outmlt(usrnum);
               clrmlt();
               handled = 1;
          }
     }
     else if (sameas(margv[0], "stat") && player->view) {
          prfmlt(URSTAT, spell_of(usrnum), player->time, name_of(player->focus), player->level, rank_of(usrnum),
            player->kills, l2as(player->score), player->mana, health_text(player->health), player->health,
            redirect_of(usrnum), fork_of(usrnum), defenses(usrnum), afflictions(usrnum), enchantments(usrnum));
          outmlt(usrnum);
          handled = 1;
     }
     else if (sameas(margv[0], "focus") && (player->flags & PLAYING) && player->view
       && !(handled = must_wait(usrnum))) {
          if (may_play()) {
               rstrin();
               if (focus_limit && players[usrnum].focuses > focus_limit) {
                    prfmlt(HITFLIM);
                    send(usrnum, ONLY);
               }
               else if (margc == 1 || sameas(margv[1], "?")) {
                    prfmlt(NOTFOC);
                    send(usrnum, ONLY);
               }
               else if (players[usrnum].confused) {
                    prfmlt(CNTFOC);
                    send(usrnum, ONLY);
               }
               else if (!sameas(margv[1], "self")) {
                    if ((i = find_player(margv[1], usrnum)) > NO_ONE) {
                         if (usrnum != i) {
                              player->focus = i;
                              player->focuses++;
                              prfmlt(FOCUS, name_of(i));
                              send(usrnum, ONLY);
                              prfmlt(URFCS, usaptr->userid);
                              send(i, ONLY);
                         }
                         else {
                              prfmlt(FOCONU);
                              send(usrnum, ONLY);
                              player->focus = usrnum;
                              player->focuses++;
                         }
                    }
               }
               else {
                    prfmlt(FOCONU);
                    send(usrnum, ONLY);
                    player->focus = usrnum;
                    player->focuses++;
               }
          }
          handled = 1;
     }
     else if (sameas(margv[0], "look") && player->view && !(handled = must_wait(usrnum)) && margc >= 2) {
          if (may_play()) {
               rstrin();
               if (sameas(margv[1], "self")) {
                    prfmlt(FOCONU);
                    send(usrnum, ONLY);
                    player->focus = usrnum;
               }
               look_at(margv[1]);
          }
          handled = 1;
     }
     else if (sameas(margv[0], "abort") && (player->flags & PLAYING) && player->view
       && !(handled = must_wait(usrnum))) {
          if (may_play()) {
               if (player->spell == 0) {
                    prfmlt(NOTCST);
                    send(usrnum, ONLY);
               }
               else if (player->confused) {
                    prfmlt(CNTFOC);
                    send(usrnum, ONLY);
               }
               else if (!abort_limit || players[usrnum].aborts < abort_limit) {
                    player->flags |= ABORTING;
                    player->aborts++;
               }
               else {
                    prfmlt(HITALIM);
               }
               handled = 1;
          }
     }
     else if (sameas(margv[0], "mages") && player->view && !(handled = must_wait(usrnum))) {
          list_mages();
          handled = 1;
     }
     else if (sameas(margv[0], "spells") && player->view) {
          list_spells();
          handled = 1;
     }
     else if (sameas(margv[0], "cast") && (player->flags & PLAYING) && !(handled = must_wait(usrnum))
       && margc > 1) {
          if (may_play()) {
               for (i = 0; i < NUM_SPELLS; i++) {
                    if (sameto(margv[1], spells[i].name)) {
                         if (time_stopped > 0 && usrnum != time_stopper) {
                              prfmlt(TMESTP);
                              send(usrnum, ONLY);
                         }
                         else if (player->freeze) {
                              prfmlt(FROZEN);
                              send(usrnum, ONLY);
                         }
                         else if (player->curse) {
                              prfmlt(URCRSD);
                              send(usrnum, ONLY);
                         }
                         else if (player->spell) {
                              prfmlt(CASTINA, spells[player->spell].name);
                              send(usrnum, ONLY);
                         }
                         else if (!can_cast(usrnum, i)) {
                              prfmlt(TOOLOW, spells[i].level);
                              send(usrnum, ONLY);
                         }
                         else if (player->mana < spells[i].mana) {
                              prfmlt(TOOWEAK);
                              send(usrnum, ONLY);
                         }
                         else {
                              rstrin();
                              target = 1;
                              if (margc >= 3) {
                                   if (sameas(margv[2], "self") && margc == 3) {
                                        player->focus = usrnum;
                                   }
                                   else if ((target = find_target(margv[2])) >= 0) {
                                        if (usrnum != target) {
                                             if (player->focus != target) {
                                                  player->focus = target;
                                                  prfmlt(URFCS, usaptr->userid);
                                                  send(target, ONLY);
                                             }
                                        }
                                        else {
                                             player->focus = usrnum;
                                        }
                                   }
                                   else {
                                        prfmlt(NOCAST);
                                        send(usrnum, ONLY);
                                   }
                              }
                              if (target > NO_ONE) {
                                   player->spell = i;
                                   player->time = spells[i].time;
                                   prfmlt(UCAST, spells[i].name);
                                   send(usrnum, ONLY);
                                   if (spells[i].number != S_ADDLE && !player->stealth) {
                                        prfmlt(OTHCAST, usaptr->userid, article(i), spells[i].name);
                                        send(usrnum, OTHERS);
                                   }
                              }
                         }
                         i = NUM_SPELLS;
                         handled = 1;
                    }
               }
               if (handled != 1) {
                    prfmlt(NOSUCH);
                    send(usrnum, ONLY);
               }
          }
          handled = 1;
     }
     else if (sameas(margv[0], "spellbook")) {
          if (margc > 1) {
               rstrin();
               prfmlt(BOOKHED, margv[1]);
               for (i = 0; i < NUM_SPELLS; i++) {
                    if (sameto(margv[1], spells[i].name) && spells[i].message != NOSUCH
                      && spells[i].message != NODESC
                      && (show_all_spells || spells[i].level <= players[usrnum].level)) {
                         prfmlt(spells[i].message, i, spells[i].mana, spells[i].time, spells[i].level);
                         outmlt(usrnum);
                         handled = 1;
                    }
               }
               if (handled != 1) {
                    prfmlt(NOSUCH);
                    outmlt(usrnum);
                    handled = 1;
               }
          }
          else {
               prfmlt(BOOKCON);
               for (target = 1; target <= 10; target++) {
                    if (players[usrnum].level >= target || show_all_spells) {
                         prfmlt(BOOKLVL, target);
                         for (i = 0; i < NUM_SPELLS; i++) {
                              if (spells[i].level == target) {
                                   prfmlt(BOOKCTP, spells[i].name);
                              }
                         }
                    }
               }
               pmlt("\r");
               outmlt(usrnum);
               handled = 1;
          }
     }
     else if (sameas(margv[0], "x") && (player->flags & PLAYING)) {
          prfmlt(OUTWRN);
          outmlt(usrnum);
          clrmlt();
          handled = 0;
     }
     rstmbk();
     return handled;
}

/* Test whether the player can cast the requested spell. */
int can_cast(int who, int spell)
{
     int i;

     if (players[who].level > 13) {
          return 1;
     }
     if (spells[spell].level <= 0) {
          switch (spells[spell].number) {
          case S_DEFENSELESS:
               if (players[who].secrets & K_DEFENSELESS) {
                    return 1;
               }
               break;
          case S_DISCHARGE:
               if (players[who].secrets & K_DISCHARGE) {
                    return 1;
               }
               break;
          case S_SOULFIRE:
               if (sameas(name_of(who), high_player)) {
                    return 1;
               }
               break;
          case S_EXORBITANT:
               if (players[who].mana == FULL_MANA && players[who].level >= 5 && (players[who].flags & PLAYING)
                 && game == GAME_RUNNING) {
                    return 1;
               }
               break;
          case S_BOGGLE:
               if (players[who].secrets & K_BOGGLE) {
                    return 1;
               }
               break;
          case S_ADDLE:
               if (players[who].secrets & K_ADDLE) {
                    return 1;
               }
               break;
          case S_DISEASE:
               if (players[who].secrets & K_DISEASE) {
                    return 1;
               }
               break;
          case S_FREEZE:
               if ((players[who].secrets & K_FREEZE) && (players[who].flags & PLAYING)) {
                    return 1;
               }
               break;
          case S_QUAKE:
               if ((players[who].flags & USED_FIRE) && (players[who].flags & USED_FREEZE)
                 && (players[who].flags & USED_WIND)) {
                    return 1;
               }
               break;
          case S_ENLIGHTEN:
               if (players[who].secrets & K_ENLIGHTEN) {
                    return 1;
               }
               break;
          case S_BEESWARM:
               if ((players[who].secrets & K_BEESWARM) || players[who].level == 13) {
                    return 1;
               }
               break;
          case S_RECHARGE:
               if ((players[who].secrets & K_RECHARGE) || players[who].level == 13) {
                    return 1;
               }
               break;
          case S_VANISH:
               if ((players[who].secrets & K_VANISH) || players[who].level == 13) {
                    return 1;
               }
               break;
          case S_STEALTH:
               if ((players[who].secrets & K_STEALTH) || players[who].level == 13) {
                    return 1;
               }
               break;
          case S_ARMOR:
               if ((players[who].secrets & K_ARMOR) || players[who].level == 13) {
                    return 1;
               }
               break;
          case S_DEATHWISH:
               if (players[who].secrets & K_DEATHWISH) {
                    return 1;
               }
               break;
          case S_CHAOS:
               if ((players[who].secrets & K_ADDLE) && players[who].level > 3 && players[who].mana > 50
                 && players[who].mana < 75) {
                    return 1;
               }
               break;
          case S_THIEVE:
               for (i = 0; i < nterms; i++) {
                    if (sameas(uacoff(i)->userid, high_player) && (players[i].flags & PLAYING) && i != who
                      && players[i].mana <= 5) {
                         return 1;
                    }
               }
               break;
          case S_SUMMON:
               if (players[who].secrets & K_SUMMON) {
                    return 1;
               }
               break;
          default:
               break;
          }
     }
     else if (players[who].level >= spells[spell].level) {
          return 1;
     }
     return 0;
}

/* 1 if there is no fight or the user typed too much */
int must_wait(int who)
{
     if (game != GAME_RUNNING) {
          if (game) {
               prfmlt(NOTYET);
          }
          else {
               prfmlt(NOBAT);
          }
          send(who, ONLY);
          return 1;
     }
     if (players[usrnum].inputs > input_limit && (players[usrnum].flags & PLAYING) && limit_inputs) {
          prfmlt(TOOMANY);
          outmlt(usrnum);
          return 1;
     }
     if ((players[usrnum].flags & PLAYING) && players[usrnum].inputs < input_maximum) {
          players[usrnum].inputs++;
     }
     return 0;
}

/* Withdraw a player and update the battle state. */
void quit_game(void)
{
     if (game == GAME_RUNNING && (players[usrnum].flags & PLAYING)) {
          prfmlt(YOUQUIT);
          outmlt(usrnum);
          prfmlt(OTHQUIT, name_of(usrnum));
          send(usrnum, OTHERS);
          player_dies(usrnum);
     }
     else {
          prfmlt(DROPOUT);
          send(usrnum, ONLY);
          prfmlt(OTDPOUT, name_of(usrnum));
          send(usrnum, OTHERS);
          players[usrnum].flags &= ~PLAYING;
     }
}

/* Has the user the key, and is this a channel for the game? */
int may_play(void)
{
     int ok;

     ok = 1;
     if (!hasmkey(MAGEKEY)) {
          prfmlt(NOACS);
          ok = 0;
     }
#ifdef GCWINNT
     else if (limit_channel && !nt_tlc_in_channel(usrnum, mage_channel, private_channels)) {
#else
     else if (limit_channel
       && ((!sameas(chnlst[tlcoff(usrnum)->channel].name, mage_channel) && !private_channels)
         || (tlcptr->channel < CHNOFF && !sameas(chnlst[tlcoff(usrnum)->channel].name, mage_channel)))) {
#endif
          if (private_channels && strlen(mage_channel)) {
               prfmlt(WCHAN1, mage_channel);
          }
          else if (private_channels) {
               prfmlt(WCHAN2);
          }
          else if (strlen(mage_channel)) {
               prfmlt(WCHAN3, mage_channel);
          }
          else {
               prfmlt(CHNERR);
          }
          ok = 0;
     }
     outmlt(usrnum);
     return ok;
}

/* Check membership in the game channel. */
int in_channel(int who)
{
#ifdef GCWINNT
     if (limit_channel) {
          return nt_tlc_in_channel(who, mage_channel, private_channels);
     }
     return 1;
#else
     if (user[who].class == ACTUSR && limit_channel
       && ((!sameas(chnlst[tlcoff(who)->channel].name, mage_channel) && !private_channels)
         || (tlcoff(who)->channel < CHNOFF && !sameas(chnlst[tlcoff(who)->channel].name, mage_channel)))) {
          return 0;
     }
     return 1;
#endif
}

/* Sends the message to one user (ONLY) or to all others who see the game (OTHERS). */
void send(int who, int only)
{
     int i;
     struct user *other;

     if (who != nterms || !only) {
          tlcpmt();
          if (!only) {
#ifdef GCWINNT
               for (i = 0; i < nterms; i++) {
                    other = usroff(i);
#else
               for (i = 0, other = user; i < nterms; i++, other++) {
#endif
                    if (other->state == tlcstt && other->substt != CHTING && i != who
                      && uhskey(name_of(i), view_key) && in_channel(i)
                      && (players[i].view == VIEW_OK || (players[i].flags & PLAYING))) {
                         outmlt(i);
                    }
               }
          }
#ifdef GCWINNT
          else if (who >= 0 && usroff(who)->state == tlcstt && usroff(who)->substt != CHTING
            && (players[who].view == VIEW_OK || (players[who].flags & PLAYING)) && in_channel(who)) {
#else
          else if (user[who].state == tlcstt && user[who].substt != CHTING
            && (players[who].view == VIEW_OK || (players[who].flags & PLAYING)) && in_channel(who)
            && who >= 0) {
#endif
               outmlt(who);
          }
     }
     clrmlt();
}

/* Tells everyone that a game starts. */
void announce_game(int who)
{
     int i;
     char where[256];

     for (i = 0; i < nterms; i++) {
#ifdef GCWINNT
          if (usroff(i)->state == tlcstt && usroff(i)->substt != CHTING && i != who && uhskey(name_of(i), view_key)
#else
          if (user[i].state == tlcstt && user[i].substt != CHTING && i != who && uhskey(name_of(i), view_key)
#endif
            && in_channel(i) && players[i].view) {
               prfmlt(STRTING, rank_of(usrnum), name_of(usrnum));
               if (bet) {
                    prfmlt(BETNOTE, l2as(level_value[players[i].level - 1] * (long)bet));
               }
               tlcpmt();
               outmlt(i);
               clrmlt();
          }
     }
     if (notify_all) {
          if (limit_channel) {
               if (private_channels && strlen(mage_channel)) {
                    sprintf(where, "Join your private teleconference channel or the %s channel", mage_channel);
               }
               else if (private_channels) {
                    sprintf(where, "Join your private teleconference channel");
               }
               else {
                    sprintf(where, "Join the %s teleconference channel", mage_channel);
               }
          }
          else {
               strcpy(where, "Enter teleconference");
          }
          for (othusn = 0; othusn < nterms; othusn++) {
#ifdef GCWINNT
               if (othusn != who && uhskey(name_of(othusn), view_key) && usroff(othusn)->usrcls == ACTUSR
                 && players[othusn].view
                 && ((usroff(othusn)->state == tlcstt && !in_channel(othusn)) || usroff(othusn)->state != tlcstt)) {
#else
               if (othusn != who && uhskey(name_of(othusn), view_key) && user[othusn].class == ACTUSR
                 && players[othusn].view
                 && ((user[othusn].state == tlcstt && !in_channel(othusn)) || user[othusn].state != tlcstt)) {
#endif
                    prfmlt(GLOSTRT, rank_of(usrnum), name_of(usrnum), where);
                    if (bet) {
                         /* Original: i is no longer a user here. */
                         prfmlt(BETNOTE, l2as(level_value[players[i].level - 1] * (long)bet));
                    }
                    injoth();
               }
          }
     }
     clrmlt();
}

/* Format health for the status display. */
char *health_text(int health)
{
     if (health >= 20) {
          return "perfect";
     }
     if (health >= 16) {
          return "excellent";
     }
     if (health >= 11) {
          return "good";
     }
     if (health >= 6) {
          return "poor";
     }
     return "near death";
}

/* The number of the player with this name, or the start of it; -1 if there is no such player. */
int find_player(char *name, int who)
{
     int i;
     int count; /* Number of entries */
     int found_player; /* Matching player slot */

     count = 0;
     debug_message(spr("Focus user %d on '%s'", who, name));
     if (mage_playing && sameto(name, mage_name)) {
          found_player = nterms;
          count = 1;
     }
     else {
          for (i = 0; i < nterms; i++) {
               if (sameto(name, name_of(i)) && (players[i].flags & PLAYING)) {
                    count++;
                    found_player = i;
                    if (sameas(name, name_of(i))) {
                         count = 1;
                         i = nterms;
                    }
               }
          }
     }
     if (count > 1) {
          prfmlt(MORT1, name, count);
          send(who, ONLY);
          return -1;
     }
     else if (count == 1) {
          if (players[who].focus == found_player) {
               prfmlt(ARDYFC, name_of(found_player));
               send(who, ONLY);
               return -1;
          }
          else if (players[found_player].vanish && found_player != who) {
               prfmlt(VANISHD, name_of(found_player));
               send(who, ONLY);
               return -1;
          }
          else {
               return found_player;
          }
     }
     else if (count == 0) {
          prfmlt(NOFOC, name);
          send(who, ONLY);
          return -1;
     }
     return -1;
}

/* The same for "cast <spell> <name>". */
int find_target(char *name)
{
     int i;
     int count; /* Number of entries */
     int found_player; /* Matching player slot */

     count = 0;
     debug_message(spr("Autofocus on '%s'", name));
     if (mage_playing && sameto(name, mage_name)) {
          found_player = nterms;
          count = 1;
     }
     else {
          for (i = 0; i < nterms; i++) {
               if (sameto(name, name_of(i)) && (players[i].flags & PLAYING)) {
                    if (sameas(name, name_of(i))) {
                         return i;
                    }
                    count++;
                    found_player = i;
               }
          }
     }
     if (count > 1) {
          prfmlt(MORT1, name, count);
          send(usrnum, ONLY);
          return -1;
     }
     else if (count == 1) {
          if (players[usrnum].confused) {
               prfmlt(CNTFOC);
               send(usrnum, ONLY);
               return -1;
          }
          else if (players[found_player].vanish && usrnum != found_player) {
               prfmlt(VANISHD, name_of(found_player));
               send(usrnum, ONLY);
               return -1;
          }
          else {
               return found_player;
          }
     }
     else if (count == 0) {
          prfmlt(NOFOC, name);
          send(usrnum, ONLY);
          return -1;
     }
     return -1;
}

/* Show the selected mage's condition. */
int look_at(char *name)
{
     int i;
     int count; /* Number of entries */
     int who; /* Player slot */

     count = 0;
     if (mage_playing && sameto(name, mage_name)) {
          who = nterms;
          count = 1;
     }
     else {
          for (i = 0; i < nterms; i++) {
               if (sameto(name, name_of(i)) && (players[i].flags & PLAYING) && usrnum != i) {
                    count++;
                    who = i;
               }
          }
     }
     if (count > 1) {
          prfmlt(MORT1, name, count);
          send(usrnum, ONLY);
     }
     else if (count == 1) {
          prfmlt(LOOK, rank_of(who), you_or_name(who), are_or_is(who), health_text(players[who].health),
            focus_of(who, usrnum), spell_of(who), redirect_of(who), fork_of(who), defenses(who),
            afflictions(who), enchantments(who));
          send(usrnum, ONLY);
          return 1;
     }
     else {
          prfmlt(NOFOC, name);
          send(usrnum, ONLY);
     }
     return 0;
}

/* Count active defenses on the selected player. */
int count_defenses(int who)
{
     int count; /* Number of entries */

     count = 0;
     if (players[who].shield) {
          count++;
     }
     if (players[who].absorb) {
          count++;
     }
     if (players[who].phase) {
          count++;
     }
     if (players[who].bless) {
          count++;
     }
     if (players[who].flags & BLOCKING) {
          count++;
     }
     if (players[who].armor) {
          count++;
     }
     return count;
}

/* Format the list of active defenses. */
char *defenses(int who)
{
     static char text[75]; /* Result retained until the next call */
     int count; /* Number of entries */
     char armor_text[16]; /* Formatted armor description */

     strcpy(text, "");
     count = count_defenses(who);
     if (count == 0) {
          strcpy(text, "None");
     }
     else {
          if (players[who].shield) {
               count--;
               strcat(text, "Shielded");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].absorb) {
               count--;
               strcat(text, "Absorbing");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].phase) {
               count--;
               strcat(text, "Phased");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].bless) {
               count--;
               strcat(text, "Blessed");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].flags & BLOCKING) {
               count--;
               strcat(text, "Blocked");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].armor) {
               count--;
               sprintf(armor_text, "Armor (%d)", players[who].armor);
               strcat(text, armor_text);
               if (count) {
                    strcat(text, ", ");
               }
          }
     }
     return text;
}

/* Format the player's beneficial spell effects. */
char *enchantments(int who)
{
     static char text[75]; /* Result retained until the next call */
     int count; /* Number of entries */

     count = 0;
     strcpy(text, "");
     if (players[who].flags & INSTANTLY) {
          count++;
     }
     if (players[who].invert) {
          count++;
     }
     if (players[who].magnify) {
          count++;
     }
     if (players[who].flags & TWISTED) {
          count++;
     }
     if (players[who].flags & PRISMATIC) {
          count++;
     }
     if (players[who].vanish) {
          count++;
     }
     if (players[who].stealth) {
          count++;
     }
     if (count == 0) {
          strcpy(text, "None");
     }
     else {
          if (players[who].flags & INSTANTLY) {
               count--;
               strcat(text, "Instant");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].invert) {
               count--;
               strcat(text, "Invert");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].flags & TWISTED) {
               count--;
               strcat(text, "Twist");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].flags & PRISMATIC) {
               count--;
               strcat(text, "Prism");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].magnify) {
               count--;
               strcat(text, "Magnify");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].vanish) {
               count--;
               strcat(text, "Vanish");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].stealth) {
               count--;
               strcat(text, "Stealth");
               if (count) {
                    strcat(text, ", ");
               }
          }
     }
     return text;
}

/* Format the player's harmful spell effects. */
char *afflictions(int who)
{
     static char text[85]; /* Result retained until the next call */
     int count; /* Number of entries */

     count = 0;
     strcpy(text, "");
     if (players[who].curse) {
          count++;
     }
     if (players[who].leech) {
          count++;
     }
     if (players[who].boggle) {
          count++;
     }
     if (players[who].manarot) {
          count++;
     }
     if (players[who].bloodmana) {
          count++;
     }
     if (players[who].flags & DISEASED) {
          count++;
     }
     if (players[who].freeze) {
          count++;
     }
     if (count >= 2) {
          players[who].secrets |= K_DISEASE;
     }
     if (count == 0) {
          strcpy(text, "None");
     }
     else {
          if (players[who].curse) {
               count--;
               strcat(text, "Curse");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].leech) {
               count--;
               strcat(text, "Leech");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].boggle) {
               count--;
               strcat(text, "Boggle");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].manarot) {
               count--;
               strcat(text, "Manarot");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].bloodmana) {
               count--;
               strcat(text, "Bloodmana");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].flags & DISEASED) {
               count--;
               strcat(text, "Disease");
               if (count) {
                    strcat(text, ", ");
               }
          }
          if (players[who].freeze) {
               count--;
               strcat(text, "Freeze");
               if (count) {
                    strcat(text, ", ");
               }
          }
     }
     return text;
}

/* The spell that somebody casts, unless it is hidden. */
char *spell_of(int who)
{
     if (players[who].stealth && usrnum != who) {
          return "?\?\?\?\?\?";
     }
     return spells[players[who].spell].name;
}

/* Name the recipient of the redirected spell, if any. */
char *redirect_of(int who)
{
     static char text[35]; /* Result retained until the next call */

     if (players[who].redirect == NO_ONE) {
          strcpy(text, "No one");
     }
     else {
          strcpy(text, you_or_name(players[who].redirect));
     }
     return text;
}

/* Name the extra recipient of the next spell, if any. */
char *fork_of(int who)
{
     static char text[30]; /* Result retained until the next call */

     if (players[who].fork == NO_ONE) {
          strcpy(text, "No one");
     }
     else {
          strcpy(text, you_or_name(players[who].fork));
     }
     return text;
}

/* Choose the verb form for a player reference. */
char *are_or_is(int who)
{
     static char text[5]; /* Result retained until the next call */

     if (usrnum == who) {
          strcpy(text, "are");
     }
     else {
          strcpy(text, "is");
     }
     return text;
}

/* Address the caller directly and name other players. */
char *you_or_name(int who)
{
     static char text[30]; /* Result retained until the next call */

     if (usrnum == who) {
          strcpy(text, "You");
     }
     else {
          strcpy(text, name_of(who));
     }
     return text;
}

/* Look up the title for a mage's level. */
char *rank_of(int who)
{
     char *rank; /* Rank label */
     char *male[NUM_RANKS] = {"Apprentice", "Acolyte", "Conjurer", "Illusionist", "Magician", "Sorcerer", /* Masculine message form */
       "Necromancer", "Enchanter", "Warlock", "Wizard", "Master Wizard", "Grand Wizard", "Maven"};
     char *female[NUM_RANKS] = {"Apprentice", "Acolyte", "Conjurer", "Illusionist", "Magician", "Sorceress", /* Feminine message form */
       "Necromancer", "Enchantress", "Witch", "Wizardress", "Master Wizardress", "Grand Wizardress", "Maven"};

     if (players[who].level == 0) {
          players[who].level = 1;
     }
     if (sex_of(who) == 'M') {
          if (players[who].level > 13) {
               rank = "God";
          }
          else {
               rank = male[players[who].level - 1];
          }
     }
     else {
          if (players[who].level > 13) {
               rank = "Goddess";
          }
          else {
               rank = female[players[who].level - 1];
          }
     }
     return rank;
}

/* Schedule the next countdown tick or the start of battle. */
void count_down(void)
{
     seconds_to_start--;
     if (seconds_to_start == 0) {
          rtkick(1, start_battle);
     }
     else {
          rtkick(1, count_down);
     }
}

/* Settle entry bets and begin the timed battle. */
void start_battle(void)
{
     int i;
     int level; /* Mage rank */
     int who; /* Player slot */
     int n;

     debug_message(spr("Starting battle..."));
     setmbk(messages);
     if (bet) {
          for (i = 0; i < nterms; i++) {
               if ((players[i].flags & PLAYING)
                 && !otstcrd(i, level_value[players[i].level - 1] * (long)bet, 1)) {
                    prfmlt(NOTENUF);
                    send(i, ONLY);
                    prfmlt(OTDPOUT, name_of(i));
                    send(i, OTHERS);
                    players[i].flags &= ~PLAYING;
               }
          }
          if (count_players() > 1) {
               for (i = 0; i < nterms; i++) {
                    if (players[i].flags & PLAYING) {
                         odedcrd(i, level_value[players[i].level - 1] * (long)bet, 1, 1);
                         pot = pot + level_value[players[i].level - 1] * (long)bet;
                    }
               }
          }
     }
     time_left = game_time;
     if (practice) {
          time_left = practice_time;
          for (i = 0; i < nterms; i++) {
               if (players[i].flags & PLAYING) {
                    opponent = i;
                    level = players[i].level;
                    i = nterms;
               }
          }
          mage_playing = 1;
          debug_message(spr("Practice CGM Enabled... Player # = %d", nterms));
          strcpy(mage_name, practice_name);
          mage_sex = practice_sex;
          difficulty = 10;
          reset_player(nterms);
          mage_focus(nterms);
          players[nterms].level = level;
          players[nterms].real_level = players[nterms].level;
          prfmlt(APHRASP, mage_name);
          players[nterms].score = difficulty;
          players[nterms].kills = 0;
          players[nterms].flags |= PLAYING;
     }
     else if (count_players() == 1 && allow_ai && !bet) {
          for (i = 0; i < nterms; i++) {
               if (players[i].flags & PLAYING) {
                    opponent = i;
                    level = players[i].level;
                    who = i;
                    i = nterms;
               }
          }
          mage_playing = 1;
          debug_message(spr("CGM Enabled... Player # = %d", nterms));
          if (allow_high_mage && players[who].kills >= high_mage_kills && level < 11
            && !(players[who].secrets & K_SUMMON)) {
               strcpy(mage_name, high_mage_name);
               mage_sex = high_mage_sex;
               difficulty = max(level, high_mage_difficulty);
               reset_player(nterms);
               mage_focus(nterms);
               players[nterms].level = high_mage_level;
               players[nterms].health = high_mage_health;
               players[nterms].mana = high_mage_mana;
               players[nterms].real_level = players[nterms].level;
               prfmlt(APHRASH, mage_name);
          }
          else {
               n = random(NUM_AI);
               strcpy(mage_name, ai_name[n]);
               mage_sex = ai_sex[n];
               if (registered()) {
                    difficulty = ai_difficulty[n];
               }
               else {
                    difficulty = 6;
               }
               reset_player(nterms);
               mage_focus(nterms);
               players[nterms].level = level;
               players[nterms].real_level = players[nterms].level;
               prfmlt(APHRAS1 + n * 4, mage_name);
          }
          players[nterms].score = difficulty;
          players[nterms].kills = 0;
          players[nterms].flags |= PLAYING;
     }
     if (count_players() > 1) {
          level = 0;
          n = 0;
          for (i = 0; i < nterms; i++) {
               if (players[i].flags & PLAYING) {
                    if (players[i].level > 10) {
                         level++;
                    }
                    if (players[i].level == 12) {
                         n++;
                    }
               }
          }
          if (level >= 2 && n >= 2 && !mage_playing) {
               prfmlt(POSTO13);
          }
          prfmlt(BEGIN);
          send(usrnum, OTHERS);
          game = GAME_RUNNING;
          game_tick();
     }
     else {
          for (i = 0; i < nterms; i++) {
               mage = &players[i];
               if (mage->flags & PLAYING) {
                    reset_player(i);
                    prfmlt(NOONE);
                    send(i, ONLY);
               }
          }
          game = NO_GAME;
     }
     rstmbk();
     bet = 0;
}

/* Count the mages participating in the game. */
int count_players(void)
{
     int i;
     int count; /* Number of entries */

     count = 0;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               count++;
          }
     }
     return count;
}

/* Show the roster of mages in play. */
void list_mages(void)
{
     int i;

     prfmlt(MGEHD);
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               prfmlt(MAGE, rank_of(i), name_of(i), health_text(players[i].health), focus_of(i, usrnum),
                 spell_of(i));
          }
     }
     prfmlt(MGETRL);
     outmlt(usrnum);
}

/* Search the conference users for a matching player. */
void scan_users(void)
{
     prfmlt(SCANHD);
     for (othusn = 0; othusn < nterms; othusn++) {
#ifdef GCWINNT
          if (usroff(othusn)->usrcls == ACTUSR && !(usroff(othusn)->flags & INVISB)) {
#else
          if (user[othusn].class == ACTUSR && !(user[othusn].flags & INVISB)) {
#endif
               prfmlt(SCAN);
          }
     }
     prfmlt(SCANTRL);
     tlcpmt();
     outmlt(usrnum);
     clrmlt();
}

/* Display the caller's spellbook. */
void list_spells(void)
{
     int i;

     prfmlt(LSTHDR);
     for (i = 1; i < NUM_SPELLS; i++) {
          if (can_cast(usrnum, i)) {
               prfmlt(LSTFRMT, spells[i].name, spells[i].description, spells[i].mana, spells[i].time);
          }
     }
     prfmlt(LSTTRL);
     outmlt(usrnum);
}

/* The target of a player, as another one is told. */
char *focus_of(int who, int viewer)
{
     char *name; /* Focus name or reflexive pronoun */

     if (players[who].focus == who) {
          if (who == viewer) {
               name = "yourself";
          }
          else if (sex_of(who) == 'M') {
               name = "himself";
          }
          else {
               name = "herself";
          }
     }
     else if (players[who].focus == viewer) {
          name = "you";
     }
     else {
          name = name_of(players[who].focus);
     }
     return name;
}

/* Warn a player who logs off during a running battle. */
int log_off(void)
{
     setmbk(messages);
     if ((player->flags & PLAYING) && game == GAME_RUNNING) {
          prfmlt(OFFWRN);
          send(usrnum, ONLY);
     }
     rstmbk();
     return 0;
}

/* Stop a battle after the inactivity limit. */
void end_inactive_game(void)
{
     int i;

     prfmlt(NOACT);
     send(NO_ONE, OTHERS);
     idle_time = 0;
     game = NO_GAME;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               reset_player(i);
          }
     }
}

/* Resolve a battle that reached its time limit. */
void end_long_game(void)
{
     int i;

     prfmlt(GOVER);
     send(NO_ONE, OTHERS);
     idle_time = 0;
     game = NO_GAME;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               reset_player(i);
          }
     }
}

/* Account for a defeat and update the remaining field. */
void player_dies(int who)
{
     int n;

     debug_message(spr("Player %d died", who));
     if (practice) {
          practice = 0;
          reset_player(who);
          return;
     }
     if (mage_playing) {
          mage_learns();
     }
     if (players[who].level == 1) {
          players[who].deaths++;
     }
     if (nterms == who && mage_playing && summoner == NO_ONE && players[nterms].health <= 0
       && players[opponent].level > 10 && allow_tagteams && !tagteam_done) {
          prfmlt(OTHDED, name_of(nterms));
          send(opponent, OTHERS);
          do {
               n = random(NUM_AI);
          } while (sameas(mage_name, ai_name[n]));
          strcpy(mage_name, ai_name[n]);
          mage_sex = ai_sex[n];
          difficulty = ai_difficulty[n];
          n = players[nterms].health;
          reset_player(nterms);
          players[nterms].health = n + FULL_HEALTH;
          mage_focus(nterms);
          players[nterms].flags |= PLAYING;
          prfmlt(TAGTEAM, mage_name);
          send(opponent, ONLY);
          tagteam_done = 1;
          return;
     }
     if (players[who].level >= high_level_from) {
          deaths_high++;
     }
     if (players[who].level > 10) {
          deaths_11++;
     }
     if (players[who].level >= 12) {
          deaths_12++;
     }
     deaths++;
     if (players[who].health <= -7) {
          prfmlt(OVRKLD);
          send(who, ONLY);
          if (players[who].level > 0 && players[who].level < 13) {
               points = points + level_value[players[who].level - 1];
               players[who].score = players[who].score - level_value[players[who].level - 1];
          }
     }
     if (players[who].level > 0 && players[who].level < 13) {
          points = points + level_value[players[who].level - 1];
          players[who].score = players[who].score - level_value[players[who].level - 1];
     }
     reset_player(who);
     if (players[who].level > 10 && players[who].level < 14) {
          players[who].level--;
     }
     find_level(who);
     players[who].max_health = start_health;
     players[who].kills = 0;
     save_player(who);
     if (sameas(name_of(who), high_player)) {
          find_high_player();
     }
}

/* The level that belongs to the score; levels from 11 on are won, not counted. */
void find_level(int who)
{
     int old_level; /* Rank before the score change */
     int level; /* Mage rank */
     int i;

     level = 1;
     old_level = players[who].level;
     if (players[who].score < 0) {
          players[who].score = 0;
     }
     if (players[who].level <= 10) {
          for (i = 0; i < NUM_LEVELS; i++) {
               if (level_points[i] <= players[who].score) {
                    level = i + 1;
               }
          }
          players[who].level = level;
          if (old_level) {
               if (level == 10) {
                    prfmlt(HINT1 + random(16), name_of(who));
               }
               if (level > old_level) {
                    if (registered() || level < 5) {
                         prfmlt(UPLVL, level);
                         send(who, ONLY);
                    }
                    else {
                         pmlt("\rUnfortunatly this is a DEMO copy of Tele-Mage! If it were registered\r");
                         pmlt("you would be level 5 right now, and on the way to even higher levels\r");
                         pmlt("with new spells and secrets! Please ask your sysop to register Tele-Mage\r");
                         pmlt("so that you may continue to advance in skill.\r");
                         players[who].level = 4;
                    }
               }
               else if (level < old_level) {
                    prfmlt(DNLVL, level);
                    send(who, ONLY);
               }
          }
     }
}

/* The computer mage casts a spell: 1 if it does, 0 if it never can, -1 if it cannot now. */
int mage_cast(char *name, int target)
{
     int spell; /* Spell number */
     int i;

     spell = 0;
     try_cast++;
     debug_message(spr("CGM trying to cast %s on player %d", name, target));
     for (i = 0; i < NUM_SPELLS; i++) {
          if (sameas(name, spells[i].name)) {
               spell = i;
               i = NUM_SPELLS;
          }
     }
     debug_message(spr("Spell # = %d", spell));
     player = &players[nterms];
     if (spell == 0) {
          debug_message(spr("Cant cast because: Spell is 'none'"));
          return 0;
     }
     /* Original: true only if no flag at all is set. */
     if (!players[target].flags & PLAYING) {
          debug_message(spr("Cant cast because: Target isnt in game"));
          return -1;
     }
     if (time_stopped > 0 && nterms != time_stopper) {
          debug_message(spr("Cant cast because: Timestop"));
          return -1;
     }
     if (player->freeze) {
          debug_message(spr("Cant cast because: Frozen"));
          return -1;
     }
     if (player->curse) {
          debug_message(spr("Cant cast because: Cursed"));
          return -1;
     }
     if (player->spell) {
          debug_message(spr("Cant cast because: Already Casting"));
          return -1;
     }
     if (player->confused) {
          debug_message(spr("Cant cast because: Cant focus"));
          return -1;
     }
     if (players[target].vanish && nterms != target) {
          debug_message(spr("Cant cast because: Target vanished"));
          return 0;
     }
     if (!can_cast(nterms, spell)) {
          debug_message(spr("Cant cast because: Not proper level"));
          return 0;
     }
     if (player->confused && player->focus != target) {
          debug_message(spr("Cant cast because: Cant refocus to target"));
          return -1;
     }
     if (player->mana < spells[spell].mana - 5) {
          debug_message(spr("Cant cast because: Mana too low - Trying boost(2)"));
          out_of_mana++;
          spell = S_BOOST;
          target = nterms;
     }
     else if (player->mana < spells[spell].mana) {
          debug_message(spr("Cant cast because: Mana too low - Waiting to gain"));
          return -1;
     }
     if (player->focus != target) {
          debug_message(spr("Autofocusing..."));
          mage_focus(target);
     }
     debug_message(spr("Starting to cast spell # %d", spell));
     mage_target = target;
     player->spell = spell;
     player->time = spells[spell].time;
     if (spells[spell].number != S_ADDLE && !player->stealth) {
          prfmlt(OTHCAST, mage_name, article(spell), spells[spell].name);
          send(nterms, OTHERS);
     }
     return 1;
}

/* Try to focus the computer mage on the requested opponent. */
void mage_focus(int target)
{
     debug_message(spr("CGM attempting to focus on %d", target));
     if (!players[nterms].confused) {
          players[nterms].focus = target;
          mage_target = target;
          prfmlt(URFCS, mage_name);
          send(players[nterms].focus, ONLY);
     }
     else {
          debug_message(spr("CGM unable to focus"));
     }
}

/* Answers the spell that the opponent casts; 1 if there is nothing else to do now. */
int mage_reacts(void)
{
     if (players[opponent].spell) {
          if (((spells[players[opponent].spell].kind == DAMAGE && !(players[opponent].flags & TWISTED)
                 && !players[opponent].invert)
                || spells[players[opponent].spell].kind == AFFLICTION)
            && players[opponent].focus == opponent && players[opponent].time >= 2 && mage_chance(O_RELEASE)
            && mage_cast("release", opponent)) {
               return 1;
          }
          if (((spells[players[opponent].spell].kind == HEALING && !(players[nterms].flags & TWISTED)
                 && !players[nterms].invert)
                || spells[players[opponent].spell].kind == DEFENSE)
            && players[opponent].focus == nterms && players[opponent].time >= 2 && mage_chance(O_RELEASE)
            && mage_cast("release", opponent)) {
               return 1;
          }
          if (!players[nterms].spell) {
               if (players[opponent].redirect == nterms) {
                    if ((players[opponent].spell == 0 || players[opponent].time > 4)
                      && mage_cast("heal", opponent)) {
                         return 1;
                    }
               }
               if (spells[players[opponent].spell].kind == DAMAGE
                 || spells[players[opponent].spell].kind == AFFLICTION) {
                    if (players[opponent].focus == nterms && players[opponent].time < 6
                      && spells[players[opponent].spell].number != S_DART && mage_cast("addle", opponent)) {
                         return 1;
                    }
                    if (players[opponent].time > 3 && players[opponent].time < 6
                      && (spells[players[opponent].spell].number != S_LIGHTNING || !random(3))
                      && mage_chance(O_CONFUSION) && mage_cast("confusion", opponent)) {
                         if (players[opponent].time == 4) {
                              abort_at = 0;
                         }
                         return 1;
                    }
                    if (spells[players[opponent].spell].kind == DAMAGE) {
                         if (spells[players[opponent].spell].number != S_DART
                           && spells[players[opponent].spell].number != S_BLAST
                           && players[opponent].time <= players[opponent].odds[O_REACTION]
                           && players[opponent].time > 0 && !players[nterms].shield
                           && !(players[opponent].flags & ABORTING) && mage_chance(O_SHIELD)
                           && mage_cast("shield", nterms)) {
                              return 1;
                         }
                    }
                    else if (spells[players[opponent].spell].kind == AFFLICTION) {
                         if ((sameas(spells[players[opponent].spell].name, "leech")
                               || sameas(spells[players[opponent].spell].name, "curse"))
                           && players[opponent].time > 4 && !players[nterms].bless
                           && mage_cast("bless", nterms)) {
                              return 1;
                         }
                    }
                    if (players[opponent].time < 10) {
                         return 1;
                    }
               }
               else if ((spells[players[opponent].spell].kind == HEALING
                          || spells[players[opponent].spell].kind == DEFENSE)
                 && players[opponent].focus == opponent) {
                    if (spells[players[opponent].spell].kind == HEALING && players[opponent].time < 5
                      && players[opponent].time > 1 && mage_chance(O_SELF_TWIST)
                      && mage_cast("twist", opponent)) {
                         self_twisted = 1;
                         try_self_twist++;
                         return 1;
                    }
                    if (players[opponent].time < 4 && mage_cast("addle", opponent)) {
                         return 1;
                    }
                    if (players[opponent].time > 3 && players[opponent].time < 6) {
                         if (mage_chance(O_CONFUSION)) {
                              if (mage_cast("confusion", opponent)) {
                                   if (players[opponent].time == 4) {
                                        abort_at = 0;
                                   }
                                   return 1;
                              }
                         }
                         else if (mage_chance(O_DART) && mage_cast("dart", opponent)) {
                              dart_to_disturb = 1;
                              return 1;
                         }
                    }
                    if (players[opponent].time < 10) {
                         return 1;
                    }
               }
          }
     }
     return 0;
}

/* Request cancellation of the computer mage's current spell. */
void mage_abort(void)
{
     debug_message(spr("CGM attempting to abort"));
     dart_to_disturb = 0;
     if (!players[nterms].confused && players[nterms].spell
       && (!abort_limit || players[nterms].aborts < abort_limit)) {
          players[nterms].flags |= ABORTING;
          players[nterms].aborts++;
     }
     else {
          debug_message(spr("Abort failed"));
     }
}

/* Is the opponent open to a damage spell?  0: yes; 1: no, but something else is cast; -1: no. */
int mage_undefends(void)
{
     int count; /* Number of entries */

     count = count_defenses(opponent);
     if (count) {
          if (((players[opponent].flags & BLOCKING) || players[opponent].armor)
            && players[opponent].mana > players[opponent].odds[O_MANA]) {
               if (!mage_cast("defenseless", opponent)) {
                    if (!mage_cast("dart", opponent)) {
                         mage_cast("lightning", opponent);
                    }
               }
               return 1;
          }
          if (count != 1 || !players[opponent].bless) {
               return -1;
          }
     }
     return 0;
}

/* Choose a defensive or restorative action for the computer mage. */
void mage_helps_itself(void)
{
     if (players[nterms].mana < 25 || players[nterms].health < 15) {
          if (mage_cast("recharge", nterms)) {
               return;
          }
          if (players[nterms].mana < players[nterms].health / 20) {
               mage_cast("boost", nterms);
          }
          else if ((players[nterms].flags & TWISTED) || players[nterms].invert >= 6) {
               if (spells[players[opponent].spell].kind == HEALING && players[opponent].time > 3
                 && players[opponent].time <= 6 && !(players[nterms].flags & BLOCKING) && !players[nterms].armor
                 && mage_cast("dart", nterms)) {
                    return;
               }
               if (mage_chance(O_BLAST) && mage_cast("blast", opponent)) {
                    return;
               }
               mage_cast("lightning", nterms);
          }
          else if (!mage_cast("restore", nterms)) {
               mage_cast("heal", nterms);
          }
     }
     else if (players[nterms].mana >= 70 && (players[nterms].secrets & K_RECHARGE)
       && players[nterms].level >= 6) {
          queue[0].number = S_BOOST;
          queue[0].target = nterms;
          queue[1].number = S_EXORBITANT;
          queue[1].target = nterms;
          queue[2].number = S_INSTANT;
          queue[2].target = nterms;
          queue[3].number = S_RECHARGE;
          queue[3].target = nterms;
     }
     else if (players[nterms].mana > 70) {
          /* Original: armor, vanish and stealth are cast on the opponent. */
          if (mage_chance(O_CURSE) && mage_cast("curse", opponent)) {
               return;
          }
          if (mage_chance(O_LEECH) && mage_cast("leech", opponent)) {
               return;
          }
          if (!random(5) && mage_cast("deathwish", opponent)) {
               return;
          }
          if (!random(5) && mage_cast("beeswarm", opponent)) {
               return;
          }
          if (!random(5) && mage_cast("armor", opponent)) {
               return;
          }
          if (!random(4) && mage_cast("freeze", opponent)) {
               return;
          }
          if (!random(6) && mage_cast("manarot", opponent)) {
               return;
          }
          if (!random(8) && mage_cast("vanish", opponent)) {
               return;
          }
          if (!random(8) && mage_cast("stealth", opponent)) {
               return;
          }
     }
     else {
          if (mage_chance(O_MAGNIFY) && mage_cast("magnify", opponent)) {
               return;
          }
          if (mage_chance(O_SYPHON) && mage_cast("syphon", opponent)) {
               return;
          }
          mage_cast("manarot", opponent);
     }
}

/* Plan an offensive move against the computer mage's opponent. */
void mage_attacks(void)
{
     if (!random(4) && mage_cast("beeswarm", opponent)) {
          return;
     }
     if (players[opponent].invert || (players[opponent].flags & TWISTED)) {
          mage_cast("heal", opponent);
          return;
     }
     if (players[nterms].mana >= 40 && players[nterms].health < 18 && can_cast(nterms, S_BLAST)
       && count_defenses(nterms) && mage_chance(O_TWIST) && mage_chance(O_BLAST)
       && (players[nterms].mana >= 70 || mage_cast("boost", nterms))) {
          queue[0].number = S_TWIST;
          queue[0].target = nterms;
          queue[1].number = S_BLAST;
          queue[1].target = opponent;
          return;
     }
     if (players[opponent].health <= 6 && players[nterms].health > 3 && mage_chance(O_BLAST)
       && mage_cast("blast", opponent)) {
          return;
     }
     if (mage_cast("discharge", opponent)) {
          return;
     }
     if (mage_cast("deathwish", opponent)) {
          return;
     }
     if (players[opponent].health == 1) {
          if (mage_cast("dart", opponent)) {
               return;
          }
          mage_cast("lightning", opponent);
          return;
     }
     if (mage_chance(O_DART) && players[opponent].time >= 4 && players[opponent].time <= 6
       && mage_cast("dart", opponent)) {
          return;
     }
     if ((players[opponent].time >= 8 || players[opponent].mana <= 15
           || (players[opponent].time <= 4
             && players[opponent].mana - spells[players[opponent].spell].mana <= 15)
           || players[opponent].curse || players[opponent].freeze)
       && mage_cast("fireball", opponent)) {
          return;
     }
     if (players[opponent].time >= 5 && players[opponent].mana <= 20 && mage_cast("lightning", opponent)) {
          return;
     }
     if (players[nterms].mana > players[opponent].odds[O_MANA]) {
          if (!mage_chance(O_FIREBALL) || !mage_cast("fireball", opponent)) {
               mage_cast("lightning", opponent);
          }
     }
}

/* Return the display name for a spell number. */
char *spell_name(int number)
{
     int i;

     for (i = 1; i < NUM_SPELLS; i++) {
          if (spells[i].number == number) {
               return spells[i].name;
          }
     }
     return "none";
}

/* What the computer mage does in this second. */
void mage_thinks(void)
{
     int i;

     if (player_cast) {
          player_cast = 0;
     }
     if (abort_at >= 0 && players[opponent].time == abort_at) {
          abort_at = -1;
          debug_message(spr("CGM aborting due to abortat variable"));
          mage_abort();
     }
     if (queue[0].number) {
          if (!players[nterms].spell && !players[nterms].confused) {
               /* Original: the second loop reads the element after the last one. */
               if (mage_cast(spell_name(queue[0].number), queue[0].target) != 1) {
                    for (i = 0; i < NUM_QUEUE; i++) {
                         queue[i].number = 0;
                         queue[i].target = 0;
                    }
               }
               else {
                    for (i = 0; i < NUM_QUEUE; i++) {
                         queue[i].number = queue[i + 1].number;
                         queue[i].target = queue[i + 1].target;
                    }
               }
          }
          return;
     }
     if (spells[players[nterms].spell].number == S_SHIELD
       && ((players[opponent].flags & ABORTING) || spells[players[opponent].spell].number == S_NONE)) {
          mage_abort();
     }
     if (players[opponent].stealth) {
          mage_helps_itself();
          return;
     }
     if (players[opponent].time <= 6 && players[nterms].focus == opponent && players[opponent].spell
       && (((spells[players[opponent].spell].kind == DAMAGE
              || spells[players[opponent].spell].kind == AFFLICTION)
             && players[opponent].focus == nterms)
         || ((spells[players[opponent].spell].kind == HEALING
               || spells[players[opponent].spell].kind == DEFENSE)
           && players[opponent].focus == opponent))
       && mage_cast("addle", opponent)) {
          return;
     }
     if (spells[players[opponent].spell].number == S_DRAIN && players[opponent].time >= 9
       && mage_cast("fireball", opponent)) {
          return;
     }
     if (spells[players[opponent].spell].number == S_CONFUSION && players[opponent].time <= 1
       && players[nterms].spell && players[opponent].time == players[nterms].time) {
          debug_message(spr("CGM aborting due to shield"));
          mage_abort();
          return;
     }
     if (spells[players[nterms].spell].number == S_BLESS
       && ((spells[players[opponent].spell].number != S_LEECH
             && spells[players[opponent].spell].number != S_CURSE)
         || players[nterms].time > players[opponent].time)) {
          debug_message(spr("CGM aborting useless bless"));
          mage_abort();
          return;
     }
     if (players[nterms].victim == nterms && players[opponent].mana <= 3
       && sameas(uacoff(opponent)->userid, high_player) && mage_cast("thieve", opponent)) {
          return;
     }
     if (spells[players[nterms].spell].number == S_FIREBALL && (players[opponent].flags & BLOCKING)
       && players[nterms].time >= 2) {
          debug_message(spr("CGM aborting a would-be blocked fireball"));
          queue[0].number = S_DART;
          queue[0].target = nterms;
          mage_abort();
     }
     if (spells[players[nterms].spell].kind == DAMAGE && players[nterms].focus == opponent && !mage_undefends()
       && (players[opponent].redirect == nterms || (players[opponent].flags & TWISTED)
         || players[opponent].invert)) {
          if ((players[nterms].flags & TWISTED) || players[nterms].invert) {
               mage_focus(nterms);
          }
          else {
               debug_message(spr("CGM abort because of twist, invert, or redirect"));
               mage_abort();
          }
          return;
     }
     if (mage_reacts()) {
          return;
     }
     if ((spells[players[opponent].spell].number == S_BLAST
           || spells[players[opponent].spell].number == S_FIREBALL)
       && players[opponent].focus == nterms && players[opponent].time > 1 && players[opponent].time < 4
       && players[opponent].time > 1 && mage_chance(O_TWIST) && mage_cast("twist", nterms)) {
          return;
     }
     if (spells[players[opponent].spell].number == S_TWIST && players[nterms].spell
       && players[nterms].time <= 2) {
          debug_message(spr("CGM aborting due to twist"));
          mage_abort();
     }
     if (players[opponent].redirect == nterms && mage_cast("heal", opponent)) {
          return;
     }
     if (spells[players[opponent].spell].number == S_REDIRECT && spells[players[nterms].spell].kind == DAMAGE
       && players[nterms].focus == opponent && players[opponent].time == players[nterms].time) {
          debug_message(spr("CGM aborting a would-be redirected damage spell"));
          mage_abort();
          return;
     }
     if (players[nterms].focus != mage_target && spells[players[nterms].spell].number != S_NONE
       && ((spells[players[opponent].spell].number != S_CONFUSION
             && spells[players[opponent].spell].number != S_WHIRLWIND)
         || players[opponent].focus != nterms)
       && !(players[opponent].flags & ABORTING) && players[opponent].time <= players[nterms].time) {
          debug_message(spr("CGM Focus off, refocusing"));
          mage_focus(mage_target);
     }
     if ((spells[players[nterms].spell].number == S_CONFUSION
           || spells[players[nterms].spell].number == S_WHIRLWIND)
       && ((players[opponent].flags & ABORTING) || !players[opponent].spell)) {
          debug_message(spr("CGM aborting useless confusion/twist"));
          mage_abort();
     }
     if ((spells[players[nterms].spell].number == S_LEECH || spells[players[nterms].spell].number == S_CURSE)
       && players[opponent].bless > players[nterms].time) {
          debug_message(spr("CGM aborting a would-be blessed leech or curse"));
          mage_abort();
     }
     if ((players[nterms].swarm || players[nterms].boggle) && !queue[0].number && players[nterms].mana >= 20
       && spells[players[nterms].spell].number != S_CLEANSE) {
          debug_message(spr("CGM aborting to cast cleanse"));
          mage_abort();
          queue[0].number = S_CLEANSE;
          queue[0].target = nterms;
     }
     if (spells[players[nterms].spell].kind == DAMAGE && players[nterms].focus == opponent
       && ((spells[players[opponent].spell].number == S_SHIELD && !players[opponent].time)
         || players[opponent].shield)) {
          debug_message(spr("CGM aborting a would-be shielded damage spell"));
          mage_abort();
     }
     if (((players[nterms].mana < 70 && spells[players[opponent].spell].kind != DAMAGE)
           || players[nterms].mana < 15)
       && (players[opponent].time >= 13 || players[opponent].mana < 15) && !random(5)) {
          mage_cast("boost", nterms);
          return;
     }
     if ((spells[players[opponent].spell].number == S_CONFUSION
           || spells[players[opponent].spell].number == S_WHIRLWIND)
       && !(players[opponent].flags & ABORTING) && players[opponent].time <= players[nterms].time) {
          if (players[nterms].focus == nterms) {
               if (random(2)) {
                    mage_focus(opponent);
                    mage_target = nterms;
               }
               else if (players[nterms].time - players[opponent].time < 4) {
                    mage_abort();
               }
          }
          else if (players[nterms].focus == opponent) {
               mage_focus(nterms);
               mage_target = opponent;
          }
          debug_message(spr("CGM attempting to foil confusion"));
          return;
     }
     if ((spells[players[nterms].spell].number == S_CONFUSION
           || spells[players[nterms].spell].number == S_WHIRLWIND)
       && players[opponent].time > 0
       && (((spells[players[opponent].spell].kind == DAMAGE
              || spells[players[opponent].spell].kind == AFFLICTION)
             && players[opponent].focus == opponent)
         || ((spells[players[opponent].spell].kind == HEALING
               || spells[players[opponent].spell].kind == DEFENSE)
           && players[opponent].focus == nterms))
       && !random(4)) {
          if (players[opponent].time == 0) {
               debug_message(spr("CGM aborting the confusion of a positive spell"));
               mage_abort();
          }
          else {
               abort_at = 0;
          }
     }
     if (sameas(spells[players[nterms].spell].name, "confusion")
       && players[nterms].time < players[opponent].time
       && (!players[opponent].spell
         || ((spells[players[opponent].spell].kind == DAMAGE
               || spells[players[opponent].spell].kind == AFFLICTION)
           && players[opponent].focus == opponent)
         || ((spells[players[opponent].spell].kind == HEALING
               || spells[players[opponent].spell].kind == DEFENSE)
           && players[opponent].focus == nterms))) {
          if (players[opponent].time == 0) {
               debug_message(spr("CGM aborting improper confusion"));
               mage_abort();
          }
          else {
               abort_at = 0;
          }
          return;
     }
     if (spells[players[nterms].spell].kind == HEALING && players[opponent].redirect != nterms
       && !(players[opponent].flags & TWISTED) && !players[opponent].invert) {
          if ((players[nterms].health < 19 && !(players[nterms].flags & TWISTED) && !players[nterms].invert)
            || players[nterms].leech) {
               mage_focus(nterms);
          }
          else {
               debug_message(spr("CGM aborting a useless heal"));
               mage_abort();
          }
          return;
     }
     if (((players[nterms].flags & TWISTED) || players[nterms].invert)
       && spells[players[nterms].spell].kind == HEALING && players[nterms].focus == nterms) {
          debug_message(spr("CGM aborting would-be twisted heal"));
          mage_abort();
     }
     if (((players[nterms].flags & TWISTED) || players[nterms].invert)
       && spells[players[opponent].spell].kind == HEALING && players[opponent].focus == nterms
       && players[opponent].time > 3 && !(players[nterms].flags & BLOCKING) && !players[nterms].armor
       && mage_cast("dart", nterms)) {
          return;
     }
     if (players[opponent].shield && spells[players[nterms].spell].kind == DAMAGE
       && players[nterms].focus == opponent && players[nterms].time <= 3) {
          debug_message(spr("CGM aborting would-be shielded damage spell"));
          mage_abort();
     }
     if (players[nterms].spell) {
          return;
     }
     if (players[nterms].leech) {
          mage_cast("heal", nterms);
          return;
     }
     if (!count_defenses(nterms)
       && (random(3) || players[nterms].mana > players[opponent].odds[O_MANA]
         || (spells[players[opponent].spell].kind == DAMAGE && spells[players[opponent].spell].number != S_BLAST
           && players[opponent].time > 6))) {
          mage_cast("block", nterms);
          return;
     }
     if (!random(15)) {
          mage_helps_itself();
     }
     if ((i = mage_undefends()) > 0) {
          return;
     }
     if (i != -1 && !practice) {
          mage_attacks();
     }
     else {
          mage_helps_itself();
     }
}

/* Clear the computer mage's plans and combat history. */
void reset_mage(void)
{
     reset_player(nterms);
     try_confusion = 0;
     hit_confusion = 0;
     try_shield = 0;
     hit_shield = 0;
     try_dart = 0;
     hit_dart = 0;
     try_twist = 0;
     hit_twist = 0;
     try_fireball = 0;
     hit_fireball = 0;
     try_blast = 0;
     hit_blast = 0;
     try_curse = 0;
     hit_curse = 0;
     try_leech = 0;
     hit_leech = 0;
     try_syphon = 0;
     hit_syphon = 0;
     try_release = 0;
     hit_release = 0;
     try_self_twist = 0;
     hit_self_twist = 0;
     released = 0;
     self_twisted = 0;
     leech_healed = 0;
     mage_target = NO_ONE;
     try_cast = 0;
     out_of_mana = 0;
     dart_to_disturb = 0;
     magnified = 0;
     points = 0;
     mage_playing = 0;
     no_adjusting = 0;
     tagteam_done = 0;
     summoned = NO_ONE;
     summoner = NO_ONE;
}

/* Does the mage try this kind of spell? */
int mage_chance(int what)
{
     int n;

     n = random(100) + 1;
     if (n != 100 && (players[opponent].odds[what] > n || n == 1)) {
          return 1;
     }
     return 0;
}

/* Keeps what worked against this player.  Original: hits / tries is an integer. */
void mage_learns(void)
{
     int i;

     if (try_confusion && hit_confusion / try_confusion * 100 < 75) {
          players[opponent].odds[O_CONFUSION] = players[opponent].odds[O_CONFUSION] - 2;
     }
     if (try_confusion && hit_confusion / try_confusion * 100 > 90) {
          players[opponent].odds[O_CONFUSION] = players[opponent].odds[O_CONFUSION] + 2;
     }
     if (try_shield && hit_shield / try_shield * 100 < 75) {
          players[opponent].odds[O_SHIELD] = players[opponent].odds[O_SHIELD] - 5;
          if (players[opponent].odds[O_REACTION] > 1) {
               players[opponent].odds[O_REACTION]--;
          }
     }
     if (try_shield && hit_shield / try_shield * 100 > 90) {
          players[opponent].odds[O_SHIELD] = players[opponent].odds[O_SHIELD] + 3;
          if (players[opponent].odds[O_REACTION] < 3 && !random(3)) {
               players[opponent].odds[O_REACTION]++;
          }
     }
     if (try_dart && hit_dart / try_dart * 100 < 25) {
          players[opponent].odds[O_DART] = players[opponent].odds[O_DART] - 1;
     }
     if (try_dart && hit_dart / try_dart * 100 > 50) {
          players[opponent].odds[O_DART] = players[opponent].odds[O_DART] + 1;
     }
     if (try_twist && hit_twist / try_twist * 100 < 75) {
          players[opponent].odds[O_TWIST] = players[opponent].odds[O_TWIST] - 4;
     }
     if (try_twist && hit_twist / try_twist * 100 > 90) {
          players[opponent].odds[O_TWIST] = players[opponent].odds[O_TWIST] + 4;
     }
     if (try_fireball && hit_fireball / try_fireball * 100 < 65) {
          players[opponent].odds[O_FIREBALL] = players[opponent].odds[O_FIREBALL] - 3;
     }
     if (try_fireball && hit_fireball / try_fireball * 100 > 80) {
          players[opponent].odds[O_FIREBALL] = players[opponent].odds[O_FIREBALL] + 2;
     }
     if (try_blast && hit_blast / try_blast * 100 < 90) {
          players[opponent].odds[O_BLAST] = players[opponent].odds[O_BLAST] - 5;
     }
     if (try_blast && hit_blast / try_blast * 100 > 80) {
          players[opponent].odds[O_BLAST] = players[opponent].odds[O_BLAST] + 3;
     }
     if (try_curse && hit_curse / try_curse * 100 < 90) {
          players[opponent].odds[O_CURSE] = players[opponent].odds[O_CURSE] - 5;
          players[opponent].odds[O_LEECH] = players[opponent].odds[O_LEECH] - 5;
     }
     if (try_curse && hit_curse / try_curse * 100 > 90) {
          players[opponent].odds[O_CURSE] = players[opponent].odds[O_CURSE] + 3;
          players[opponent].odds[O_LEECH] = players[opponent].odds[O_LEECH] + 3;
     }
     if (try_leech && hit_leech / try_leech * 100 < 90) {
          players[opponent].odds[O_CURSE] = players[opponent].odds[O_CURSE] - 5;
          players[opponent].odds[O_LEECH] = players[opponent].odds[O_LEECH] - 5;
     }
     if (try_leech && hit_leech / try_leech * 100 > 90) {
          players[opponent].odds[O_CURSE] = players[opponent].odds[O_CURSE] + 3;
          players[opponent].odds[O_LEECH] = players[opponent].odds[O_LEECH] + 3;
     }
     if (try_leech && leech_healed / try_leech * 100 > 75) {
          players[opponent].odds[O_LEECH] = players[opponent].odds[O_LEECH] - 5;
     }
     if (try_cast && out_of_mana / try_cast * 100 > 10) {
          players[opponent].odds[O_MANA] = players[opponent].odds[O_MANA] + 4;
     }
     if (try_cast && out_of_mana / try_cast * 100 < 5) {
          players[opponent].odds[O_MANA] = players[opponent].odds[O_MANA] - 2;
     }
     if (players[opponent].magnify * 5 < magnified) {
          players[opponent].odds[O_MAGNIFY] = players[opponent].odds[O_MAGNIFY] + magnified;
     }
     if (try_syphon && hit_syphon / try_syphon * 100 < 80) {
          players[opponent].odds[O_SYPHON] = players[opponent].odds[O_SYPHON] - 2;
     }
     if (try_syphon && hit_syphon / try_syphon * 100 > 90) {
          players[opponent].odds[O_SYPHON] = players[opponent].odds[O_SYPHON] + 2;
     }
     if (try_release && hit_release / try_release * 100 < 50) {
          players[opponent].odds[O_RELEASE] = players[opponent].odds[O_RELEASE] - 2;
     }
     if (try_release && hit_release / try_release * 100 > 75) {
          players[opponent].odds[O_RELEASE] = players[opponent].odds[O_RELEASE] + 3;
     }
     if (try_self_twist && hit_self_twist / try_self_twist * 100 < 55) {
          players[opponent].odds[O_SELF_TWIST] = players[opponent].odds[O_SELF_TWIST] - 5;
     }
     if (try_self_twist && hit_self_twist / try_self_twist * 100 > 75) {
          players[opponent].odds[O_SELF_TWIST] = players[opponent].odds[O_SELF_TWIST] + 2;
     }
     for (i = 0; i < NUM_ODDS; i++) {
          if (players[opponent].odds[i] > 99) {
               players[opponent].odds[i] = 99;
          }
          if (players[opponent].odds[i] < 1) {
               players[opponent].odds[i] = 1;
          }
     }
}

/* Everything that happens in a second. */
void game_tick(void)
{
     int i;
     int n;

     clrmlt();
     setmbk(messages);
     idle_time++;
     if (summoner > NO_ONE && !(players[opponent].flags & PLAYING)) {
          mage_playing = 0;
          summoner = NO_ONE;
          summoned = NO_ONE;
     }
     if (mage_playing) {
          if (adjust_difficulty && !no_adjusting) {
               n = difficulty + (players[nterms].health - players[opponent].health) / adjust_step;
               if (n < 1) {
                    n = 1;
               }
               if (n > 10) {
                    n = 10;
               }
          }
          else {
               n = difficulty;
          }
          if (!random(n) || n == 1 || players[opponent].time == abort_at || (players[opponent].flags & ABORTING)
            || (!players[nterms].time && random(2)) || (player_cast == 1 && random(3))) {
               if ((players[nterms].flags & PLAYING) && players[opponent].level != 14
                 && (players[opponent].flags & PLAYING)) {
                    mage_thinks();
               }
          }
     }
     n = count_players();
     if (time_left) {
          time_left--;
     }
     else {
          end_long_game();
     }
     if (idle_time > max_idle) {
          end_inactive_game();
     }
     if (chaos_left) {
          chaos_left--;
          if (!chaos_left) {
               prfmlt(NOCHAOS);
               send(NO_ONE, OTHERS);
          }
     }
     if (game == NO_GAME) {
          reset_mage();
          guardian = 0;
          idle_time = 0;
          deaths_high = 0;
          deaths_11 = 0;
          deaths_12 = 0;
          chaos_left = 0;
          deaths = 0;
          return;
     }
     if (n == 0) {
          prfmlt(ALLDEAD);
          send(NO_ONE, OTHERS);
          for (i = 0; i < nterms + mage_playing; i++) {
               if (players[i].flags & PLAYING) {
                    reset_player(i);
               }
          }
          return;
     }
     if (n <= 1) {
          for (i = 0; i < nterms + mage_playing; i++) {
               if (players[i].flags & PLAYING) {
                    break;
               }
          }
          if (players[i].level == 12 && deaths_12 && (!mage_playing || summoner != NO_ONE)
            && players[i].spells_cast > 10) {
               n = 2;
               prfmlt(TO13AI);
               strcpy(mage_name, "Darklord");
               tagteam_done = 1;
               mage_sex = 'M';
               guardian = 1;
               mage_playing = 1;
               difficulty = 1;
               reset_player(nterms);
               game = GAME_RUNNING;
               players[nterms].flags |= PLAYING;
               opponent = i;
               players[nterms].level = 13;
               mage_focus(opponent);
               players[nterms].real_level = players[nterms].level;
               no_adjusting = 1;
               if (use_sphere) {
                    mage_cast("sphere of restoration", opponent);
               }
               if (guardian_secrets) {
                    players[nterms].secrets = K_ALL;
               }
          }
          else {
               if (i < nterms) {
                    prfmlt(YOUWIN);
                    if (practice) {
                         practice = 0;
                         players[i].real_level = players[i].level;
                         reset_player(i);
                         reset_mage();
                         guardian = 0;
                         game = NO_GAME;
                         idle_time = 0;
                         deaths_high = 0;
                         deaths_11 = 0;
                         deaths_12 = 0;
                         chaos_left = 0;
                         deaths = 0;
                         send(i, ONLY);
                         return;
                    }
                    if (pot) {
                         prfmlt(WONBET, l2as(pot));
                         odedcrd(i, pot * -1, 0, 1);
                         pot = 0;
                    }
                    players[i].kills = players[i].kills + deaths;
                    players[i].level = players[i].real_level;
                    if (players[i].level == 10 && players[i].spells_cast >= min_spells) {
                         players[i].max_health = players[i].max_health - deaths_high;
                    }
                    if (players[i].max_health <= 0 && players[i].level == 10) {
                         players[i].level = 11;
                         prfmlt(LVL11);
                         prfmlt(UPLVL, 11);
                    }
                    if (players[i].level == 11 && (players[i].flags & LOW_SPELLS)
                      && players[i].spells_cast >= min_spells && deaths_high) {
                         prfmlt(LVL12);
                         prfmlt(UPLVL, 12);
                         players[i].level = 12;
                    }
                    if (players[i].level == 12 && guardian) {
                         prfmlt(LVL13);
                         prfmlt(UPLVL, 13);
                         shocst("Tele-Mage MAVEN Status!", "%s made it to level 13!", uacoff(i)->userid);
                         players[i].level = 13;
                    }
                    if (players[i].spells_cast >= min_spells) {
                         players[i].score = players[i].score + points;
                         prfmlt(GETPTS, l2as(points), points > 1 ? "s" : "");
                         points = 0;
                         find_level(i);
                    }
                    if (players[i].score > high_score) {
                         if (!sameas(high_player, name_of(i))) {
                              prfmlt(NEWHI);
                              send(i, ONLY);
                         }
                         strcpy(high_player, name_of(i));
                         high_level = players[i].level;
                         high_kills = players[i].kills;
                         high_score = players[i].score;
                    }
                    else if (!sameas(high_player, name_of(i))) {
                         prfmlt(TILLHI, l2as(high_score - players[i].score + 1),
                           high_score - players[i].score + 1 > 1 ? "s" : "", high_player);
                         send(i, ONLY);
                    }
                    if (mage_playing && sameas(mage_name, high_mage_name) && summoner == NO_ONE) {
                         prfmlt(GOTSUM);
                         send(i, ONLY);
                         players[i].secrets |= K_SUMMON;
                    }
                    players[i].real_level = players[i].level;
                    reset_player(i);
                    send(i, ONLY);
                    save_player(i);
               }
               reset_mage();
               guardian = 0;
               game = NO_GAME;
               idle_time = 0;
               deaths_high = 0;
               deaths_11 = 0;
               deaths_12 = 0;
               chaos_left = 0;
               deaths = 0;
               return;
          }
     }
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               if (players[i].health <= 0) {
                    prfmlt(URDEAD, players[i].health);
                    send(i, ONLY);
                    prfmlt(OTHDED, name_of(i));
                    send(i, OTHERS);
                    player_dies(i);
               }
               if (players[i].inputs) {
                    players[i].inputs--;
               }
               if (players[i].freeze) {
                    players[i].freeze--;
                    if (!players[i].freeze) {
                         prfmlt(OTHFZG, name_of(i));
                         send(i, OTHERS);
                         prfmlt(URFZGN);
                         send(i, ONLY);
                    }
               }
               if (((time_stopped > 0 && i == time_stopper) || time_stopped <= 0) && !players[i].freeze
                 && n > 1) {
                    if (time_stopped) {
                         time_stopped--;
                         if (!time_stopped) {
                              prfmlt(TMESTRT);
                              send(NO_ONE, OTHERS);
                         }
                    }
                    if (players[i].spell) {
                         players[i].idle = 0;
                    }
                    else {
                         players[i].idle++;
                         if (players[i].idle == 30) {
                              players[i].secrets |= K_FREEZE;
                              players[i].idle = 0;
                         }
                    }
                    if (players[i].confused) {
                         players[i].confused--;
                    }
                    if (players[i].flags & ABORTING) {
                         prfmlt(ABRTD, spells[players[i].spell].name);
                         send(i, ONLY);
                         prfmlt(
                           OTHAB, name_of(i), sex_of(i) == 'M' ? "his" : "her", spells[players[i].spell].name);
                         send(i, OTHERS);
                         players[i].spell = 0;
                         players[i].flags &= ~ABORTING;
                         players[i].time = 0;
                    }
                    if ((players[i].mana < FULL_MANA || players[i].exorbitant) && !players[i].spell
                      && !players[i].manarot) {
                         players[i].mana++;
                    }
                    if (players[i].absorb) {
                         players[i].absorb--;
                         if (!players[i].absorb) {
                              prfmlt(OTHABG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URABGN);
                              send(i, ONLY);
                         }
                    }
                    if ((players[i].flags & DISEASED) && !random(25)) {
                         players[i].health--;
                    }
                    if (players[i].shield) {
                         players[i].shield--;
                         if (!players[i].shield) {
                              prfmlt(OTHSHG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URSHGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].curse) {
                         players[i].curse--;
                         if (!players[i].curse) {
                              prfmlt(OTHCSG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URCSGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].manarot) {
                         if (players[i].mana) {
                              players[i].mana--;
                         }
                         players[i].manarot--;
                         if (!players[i].manarot) {
                              prfmlt(OTHMRG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URMRGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].boggle) {
                         random_focus(i, 0);
                         players[i].boggle--;
                         if (!players[i].boggle) {
                              prfmlt(OTHBOG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URBOGN);
                              send(i, ONLY);
                         }
                    }
                    if (chaos_left && !random(3)) {
                         if (!random(2)) {
                              random_focus(i, 0);
                         }
                         if (!random(4)) {
                              players[i].health = players[i].health + random(10) - 5;
                         }
                    }
                    if (players[i].leech) {
                         players[i].leech--;
                         players[i].leech_tick--;
                         if (players[i].leech_tick <= 0) {
                              players[i].leech_tick = 5;
                              players[i].health--;
                         }
                         if (!players[i].leech) {
                              players[i].leech_tick = 0;
                              prfmlt(OTHLCG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URLCGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].victim != i) {
                         players[i].steal_tick--;
                         if (players[i].mana && players[i].steal_tick <= 0
                           && players[players[i].victim].score > 0) {
                              players[i].mana--;
                              players[players[i].victim].score--;
                              points++;
                              players[i].steal_tick = 5;
                         }
                    }
                    if (players[i].swarm) {
                         players[i].swarm--;
                         players[i].swarm_tick--;
                         if (players[i].swarm_tick <= 0) {
                              players[i].swarm_tick = 5;
                              players[i].health--;
                         }
                         if (players[i].swarm_tick == 2 || players[i].swarm_tick == 4) {
                              random_focus(i, 0);
                         }
                         if (!players[i].swarm) {
                              players[i].swarm_tick = 5;
                              prfmlt(OTHBSG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URBSGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].bless) {
                         players[i].bless--;
                         if (!players[i].bless) {
                              prfmlt(OTHBLG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URBLGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].exorbitant) {
                         players[i].exorbitant--;
                         if (!players[i].exorbitant) {
                              prfmlt(UREXGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].invert) {
                         players[i].invert--;
                         if (!players[i].invert) {
                              prfmlt(OTHING, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URINGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].bloodmana) {
                         players[i].bloodmana--;
                         if (!players[i].bloodmana) {
                              prfmlt(OTHBMG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URBMGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].phase) {
                         players[i].phase--;
                         if (!players[i].phase) {
                              prfmlt(OTHPSG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URPSGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].vanish) {
                         players[i].vanish--;
                         if (!players[i].vanish) {
                              prfmlt(OTHVNG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URVNGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].stealth) {
                         players[i].stealth--;
                         if (!players[i].stealth) {
                              prfmlt(OTHSTG, name_of(i));
                              send(i, OTHERS);
                              prfmlt(URSTGN);
                              send(i, ONLY);
                         }
                    }
                    if (players[i].spell) {
                         if (players[i].flags & INSTANTLY) {
                              players[i].time = 0;
                              players[i].flags &= ~INSTANTLY;
                         }
                         if (players[i].time == 0) {
                              if (players[i].mana >= spells[players[i].spell].mana) {
                                   if ((mage_playing && released
                                         && ((spells[players[opponent].spell].kind == DAMAGE
                                               && !(players[opponent].flags & TWISTED)
                                               && !players[opponent].invert)
                                           || spells[players[opponent].spell].kind == AFFLICTION)
                                         && players[opponent].focus == opponent)
                                     || (((spells[players[opponent].spell].kind == HEALING
                                            && !(players[nterms].flags & TWISTED) && !players[nterms].invert)
                                           || spells[players[opponent].spell].kind == DEFENSE)
                                       && players[opponent].focus == nterms)) {
                                        hit_release++;
                                   }
                                   if (i == opponent) {
                                        released = 0;
                                   }
                                   players[i].mana = players[i].mana - spells[players[i].spell].mana;
                                   cast_spell(i);
                              }
                              else {
                                   prfmlt(NOMANA, spells[players[i].spell].name);
                                   send(i, ONLY);
                                   players[i].spell = 0;
                              }
                         }
                         else {
                              players[i].time--;
                         }
                    }
               }
          }
     }
     rstmbk();
     if (game == GAME_RUNNING) {
          rtkick(1, game_tick);
     }
}

/* The time of a spell has come; it may hit several players. */
void cast_spell(int who)
{
     int i;
     int spell; /* Spell number */
     int target; /* Target player slot */

     spell = players[who].spell;
     debug_message(spr("Precasting check for %s", spell_name(spell)));
     if (spells[spell].level > max_level_for_12) {
          players[who].flags &= ~LOW_SPELLS;
     }
     if ((players[players[who].focus].flags & PRISMATIC) && spells[spell].number != S_REDIRECT
       && spells[spell].number != S_BLAST && spells[spell].number != S_FIRESTORM
       && spells[spell].number != S_PRISM && spells[spell].number != S_TIMESTOP
       && spells[spell].number != S_CLEANSE && spells[spell].number != S_AMNESIA
       && spells[spell].number != S_DEFENSELESS && spells[spell].number != S_SOULFIRE
       && spells[spell].number != S_EXORBITANT && spells[spell].number != S_WHIRLWIND
       && spells[spell].number != S_QUAKE && spells[spell].number != S_CHAOS && spells[spell].number != S_THIEVE
       && spells[spell].number != S_SUMMON && spells[spell].number != S_FORK) {
          if (players[who].focus != who) {
               prfmlt(PRISMD, name_of(who), article(spell), spells[spell].name, name_of(players[who].focus));
               send(players[who].focus, OTHERS);
               prfmlt(UPRISM, name_of(who), article(spell), spells[spell].name);
               send(players[who].focus, ONLY);
          }
          else {
               prfmlt(PRSMTS, name_of(who), article(spell), spells[spell].name);
               send(players[who].focus, OTHERS);
               prfmlt(PRSMYS, article(spell), spells[spell].name);
               send(players[who].focus, ONLY);
          }
          target = players[who].focus;
          for (i = 0; i < nterms + mage_playing; i++) {
               if ((players[i].flags & PLAYING) && i != target) {
                    do_spell(players[who].focus, i, spell, 1);
               }
          }
          if (players[who].bloodmana) {
               take_health(who, 1, 0, 0);
          }
          players[who].spell = 0;
          players[who].spells_cast++;
          players[players[who].focus].flags &= ~PRISMATIC;
     }
     else if (players[who].fork > NO_ONE && spells[spell].number != S_REDIRECT
       && spells[spell].number != S_FIRESTORM && spells[spell].number != S_PRISM
       && spells[spell].number != S_TIMESTOP && spells[spell].number != S_CLEANSE
       && spells[spell].number != S_AMNESIA && spells[spell].number != S_DEFENSELESS
       && spells[spell].number != S_SOULFIRE && spells[spell].number != S_EXORBITANT
       && spells[spell].number != S_WHIRLWIND && spells[spell].number != S_QUAKE
       && spells[spell].number != S_CHAOS && spells[spell].number != S_THIEVE
       && spells[spell].number != S_SUMMON && spells[spell].number != S_FORK) {
          do_spell(who, players[who].focus, spell, 0);
          do_spell(who, players[who].fork, spell, 0);
          players[who].fork = NO_ONE;
     }
     else {
          if (spells[spell].number == S_BLAST && (players[players[who].focus].flags & PRISMATIC)) {
               prfmlt(PRSMBK);
               send(players[who].focus, ONLY);
               players[players[who].focus].flags &= ~PRISMATIC;
          }
          do_spell(who, players[who].focus, spell, 0);
     }
     if (mage_playing && who == opponent) {
          player_cast = 1;
     }
}

/* Dispatch the spell and track its outcome for the computer opponent. */
void do_spell(int caster, int target, int spell, int by_prism)
{
     if (mage_playing && caster == opponent && target == opponent && self_twisted
       && spells[spell].kind == DAMAGE) {
          hit_self_twist++;
     }
     else if (mage_playing && caster == opponent) {
          self_twisted = 0;
     }
     debug_message(spr("Casting %d, targ: %d, caster: %d, prism: %d", spell, target, caster, by_prism));
     switch (spells[spell].number) {
     case S_LIGHTNING:
          lightning(caster, target, by_prism);
          break;
     case S_BOOST:
          boost(caster, target, by_prism);
          break;
     case S_HEAL:
          heal(caster, target, by_prism);
          break;
     case S_BLOCK:
          block(caster, target, by_prism);
          break;
     case S_SHIELD:
          shield(caster, target, by_prism);
          break;
     case S_DART:
          dart(caster, target, by_prism);
          break;
     case S_DRAIN:
          drain(caster, target, by_prism);
          break;
     case S_CONFUSION:
          confusion(caster, target, by_prism);
          break;
     case S_ABSORB:
          absorb(caster, target, by_prism);
          break;
     case S_REDIRECT:
          redirect(caster);
          break;
     case S_RESTORE:
          restore(caster, target, by_prism);
          break;
     case S_FIREBALL:
          fireball(caster, target, by_prism);
          break;
     case S_BLESS:
          bless(caster, target, by_prism);
          break;
     case S_CURSE:
          curse(caster, target, by_prism);
          break;
     case S_INSTANT:
          instant(caster, target, by_prism);
          break;
     case S_BLAST:
          blast(caster);
          break;
     case S_INVERT:
          invert(caster, target, by_prism);
          break;
     case S_PHASE:
          phase(caster, target, by_prism);
          break;
     case S_LEECH:
          leech(caster, target, by_prism);
          break;
     case S_FIRESTORM:
          firestorm(caster);
          break;
     case S_PRISM:
          prism(caster);
          break;
     case S_TIMESTOP:
          timestop(caster);
          break;
     case S_FORK:
          fork(caster);
          break;
     case S_CLEANSE:
          cleanse(caster);
          break;
     case S_AMNESIA:
          amnesia(caster);
          break;
     case S_DEFENSELESS:
          defenseless(caster);
          break;
     case S_DISCHARGE:
          discharge(caster, target, by_prism);
          break;
     case S_TELEPATHY:
          telepathy(caster, target, by_prism);
          break;
     case S_SOULFIRE:
          soulfire(caster);
          break;
     case S_EXORBITANT:
          exorbitant(caster);
          break;
     case S_BOGGLE:
          boggle(caster, target, by_prism);
          break;
     case S_MANAROT:
          manarot(caster, target, by_prism);
          break;
     case S_WHIRLWIND:
          whirlwind(caster);
          break;
     case S_ADDLE:
          addle(caster, target);
          break;
     case S_TWIST:
          twist(caster, target, by_prism);
          break;
     case S_FUBAR:
          fubar(caster, target, by_prism);
          break;
     case S_SYPHON:
          syphon(caster, target, by_prism);
          break;
     case S_MAGNIFY:
          magnify(caster, target, by_prism);
          break;
     case S_BLOODMANA:
          bloodmana(caster, target, by_prism);
          break;
     case S_DISEASE:
          disease(caster, target, by_prism);
          break;
     case S_FREEZE:
          freeze(caster, target, by_prism);
          break;
     case S_QUAKE:
          quake(caster);
          break;
     case S_ENLIGHTEN:
          enlighten(caster, target, by_prism);
          break;
     case S_BEESWARM:
          beeswarm(caster, target, by_prism);
          break;
     case S_RECHARGE:
          recharge(caster, target, by_prism);
          break;
     case S_VANISH:
          vanish(caster, target, by_prism);
          break;
     case S_STEALTH:
          stealth(caster, target, by_prism);
          break;
     case S_ARMOR:
          armor(caster, target, by_prism);
          break;
     case S_DEATHWISH:
          deathwish(caster, target, by_prism);
          break;
     case S_CHAOS:
          chaos(caster);
          break;
     case S_SPHERE:
          sphere(caster, target);
          break;
     case S_THIEVE:
          thieve(caster, target);
          break;
     case S_SUMMON:
          summon(caster, target);
          break;
     case S_RELEASE:
          release(caster, target, by_prism);
          break;
     }
     if (caster >= 0) {
          if (players[caster].bloodmana && !by_prism) {
               take_health(caster, 1, 0, 0);
          }
          players[caster].spell = 0;
          players[caster].spells_cast++;
     }
     idle_time = 0;
}

/* Makes a player ready for the next game. */
void reset_player(int who)
{
     int i;

     debug_message(spr("Reseting player %d", who));
     mage = &players[who];
     if (mage->level < 1) {
          mage->level = 1;
     }
     if (mage->level < 10) {
          mage->max_health = start_health;
     }
     mage->inputs = 0;
     mage->spells_cast = 0;
     mage->spell = 0;
     mage->flags &= ~ABORTING;
     mage->mana = FULL_MANA;
     if (mage->level == 13) {
          mage->mana = 200;
     }
     mage->time = 0;
     mage->focus = who;
     mage->health = FULL_HEALTH;
     mage->aborts = 0;
     mage->focuses = 0;
     mage->flags |= LOW_SPELLS;
     mage->flags &= ~PLAYING;
     mage->flags &= ~BLOCKING;
     mage->flags &= ~INSTANTLY;
     mage->absorb = 0;
     mage->curse = 0;
     mage->leech = 0;
     mage->swarm = 0;
     mage->magnify = 0;
     mage->bloodmana = 0;
     mage->leech_tick = 5;
     mage->swarm_tick = 5;
     mage->steal_tick = 5;
     mage->bless = 0;
     mage->invert = 0;
     mage->redirect = NO_ONE;
     mage->fork = NO_ONE;
     mage->victim = who;
     mage->phase = 0;
     mage->confused = 0;
     mage->lightning_hits = 0;
     mage->shield_hits = 0;
     mage->exorbitant = 0;
     mage->boggle = 0;
     mage->stealth = 0;
     mage->vanish = 0;
     mage->armor = 0;
     mage->freeze = 0;
     mage->secrets &= ~K_DEFENSELESS;
     mage->secrets &= ~K_DISCHARGE;
     mage->secrets &= ~K_BOGGLE;
     mage->secrets &= ~K_ADDLE;
     mage->secrets &= ~K_DISEASE;
     mage->secrets &= ~K_FREEZE;
     mage->secrets &= ~K_ENLIGHTEN;
     mage->secrets &= ~K_BEESWARM;
     mage->secrets &= ~K_RECHARGE;
     mage->secrets &= ~K_VANISH;
     mage->secrets &= ~K_STEALTH;
     mage->secrets &= ~K_ARMOR;
     mage->secrets &= ~K_DEATHWISH;
     mage->flags &= ~TWISTED;
     mage->flags &= ~USED_FREEZE;
     mage->flags &= ~USED_FIRE;
     mage->flags &= ~USED_WIND;
     mage->flags &= ~DISEASED;
     mage->flags &= ~PRISMATIC;
     mage->level = mage->real_level;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].focus == who) {
               players[i].focus = i;
               if (players[i].spell) {
                    players[i].secrets |= K_BOGGLE;
               }
          }
          if (players[i].redirect == who) {
               players[i].redirect = NO_ONE;
          }
          if (players[i].fork == who) {
               players[i].fork = NO_ONE;
          }
          if (players[i].victim == who) {
               players[i].victim = i;
          }
     }
     mage->secrets &= ~K_BOGGLE;
}

/* "a" or "an" */
char *article(int spell)
{
     switch (spells[spell].name[0]) {
     case 'a':
     case 'e':
     case 'i':
     case 'o':
     case 'u':
          return "an";
     default:
          return "a";
     }
}

/* Suspend the other players' actions for one minute. */
void timestop(int caster)
{
     prfmlt(UTMESTP);
     send(caster, ONLY);
     prfmlt(OTMESTP, name_of(caster), sex_of(caster) == 'M' ? "his" : "her");
     send(caster, OTHERS);
     time_stopper = caster;
     time_stopped = 29;
}

/* Announce chaos and set its duration to 120 through 299 seconds. */
void chaos(int caster)
{
     prfmlt(UCHAOS);
     send(caster, ONLY);
     prfmlt(OCHAOS, name_of(caster), sex_of(caster) == 'M' ? "his" : "her");
     send(caster, OTHERS);
     chaos_left = random(180) + 120;
}

/* Damage every other player in the battle. */
void firestorm(int caster)
{
     int i;

     players[caster].flags |= USED_FIRE;
     prfmlt(URSTORM);
     send(caster, ONLY);
     prfmlt(OTSTORM, name_of(caster), sex_of(caster) == 'M' ? "his" : "her");
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if ((players[i].flags & PLAYING) && i != caster) {
               take_health(i, 3, 1, 0);
          }
     }
}

/* Confuse the mages in the current battle. */
void whirlwind(int caster)
{
     int i;

     players[caster].flags |= USED_WIND;
     prfmlt(URWWIND);
     send(caster, ONLY);
     prfmlt(OTWWIND, name_of(caster));
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               random_focus(i, 1);
          }
     }
}

/* Damage and confuse the players in battle. */
void quake(int caster)
{
     int i;

     prfmlt(URQUAKE);
     send(caster, ONLY);
     prfmlt(OTQUAKE, name_of(caster));
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if ((players[i].flags & PLAYING) && i != caster) {
               take_health(i, random(10) + 1, 0, 0);
               random_focus(i, 1);
          }
     }
}

/* Resolve damage based on the players in battle. */
void soulfire(int caster)
{
     int i;

     prfmlt(URSFIRE);
     send(caster, ONLY);
     prfmlt(OTSFIRE, name_of(caster));
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if ((players[i].flags & PLAYING) && i != caster) {
               take_health(i, count_players() - 1, 1, 0);
          }
     }
}

/* Clear enchantments, afflictions and defenses. */
void cleanse(int caster)
{
     int i;

     prfmlt(URCLEAN);
     send(caster, ONLY);
     prfmlt(OTCLEAN, name_of(caster), sex_of(caster) == 'M' ? "his" : "her");
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               players[i].flags &= ~INSTANTLY;
               players[i].flags &= ~PRISMATIC;
               players[i].flags &= ~BLOCKING;
               players[i].flags &= ~TWISTED;
               players[i].flags &= ~DISEASED;
               players[i].freeze = 0;
               players[i].manarot = 0;
               players[i].exorbitant = 0;
               players[i].invert = 0;
               players[i].curse = 0;
               players[i].leech = 0;
               players[i].swarm = 0;
               players[i].swarm_tick = 0;
               players[i].bloodmana = 0;
               players[i].magnify = 0;
               players[i].boggle = 0;
               players[i].leech_tick = 0;
               players[i].shield = 0;
               players[i].absorb = 0;
               players[i].phase = 0;
               players[i].bless = 0;
               players[i].armor = 0;
               players[i].vanish = 0;
               players[i].redirect = NO_ONE;
               players[i].fork = NO_ONE;
               players[i].stealth = 0;
          }
     }
}

/* Remove all players' active defenses. */
void defenseless(int caster)
{
     int i;

     prfmlt(URDEFL);
     send(caster, ONLY);
     prfmlt(OTDEFL, name_of(caster));
     send(caster, OTHERS);
     players[caster].secrets &= ~K_DEFENSELESS;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               players[i].flags &= ~BLOCKING;
               players[i].shield = 0;
               players[i].absorb = 0;
               players[i].phase = 0;
               players[i].bless = 0;
          }
     }
}

/* Cancel spells currently being cast. */
void amnesia(int caster)
{
     int i;

     prfmlt(URAMNES);
     send(caster, ONLY);
     prfmlt(OTAMNES, name_of(caster));
     send(caster, OTHERS);
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].flags & PLAYING) {
               players[i].spell = 0;
               players[i].time = 0;
          }
     }
}

/* Strike the target for five points of damage. */
void fireball(int caster, int target, int by_prism)
{
     int health; /* Current hit points */

     health = players[target].health;
     players[caster].flags |= USED_FIRE;
     if (spells[players[target].spell].number == S_DRAIN) {
          players[target].secrets |= K_DEATHWISH;
     }
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, FIREC, FIREU, FIREOT);
          }
          take_health(target, 5, 1, 0);
     }
     else {
          prfmlt(OTFIRE, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UFIREU);
          send(caster, ONLY);
          take_health(caster, 5, 0, 0);
     }
     if (nterms == caster) {
          try_fireball++;
          if (players[target].health < health) {
               hit_fireball++;
          }
     }
}

/* Deal direct damage and empty the target's mana. */
void deathwish(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, DWSHC, DWSHU, DWSHOT);
          }
     }
     else {
          prfmlt(OTDWSH, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UDWSHU);
          send(caster, ONLY);
     }
     take_health(target, 5, 1, 0);
     players[target].mana = 0;
}

/* Reveal the target's condition to the caster. */
void telepathy(int caster, int target, int by_prism)
{
     mage = &players[target];
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, TELPC, TELPU, TELPOT);
          }
     }
     else {
          prfmlt(OTTELP, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UTELPU);
          send(caster, ONLY);
          players[caster].secrets |= K_ENLIGHTEN;
     }
     prfmlt(URSTAT, spell_of(target), mage->time, name_of(mage->focus), mage->level, rank_of(target),
       mage->kills, l2as(mage->score), mage->mana, health_text(mage->health), mage->health, redirect_of(target),
       fork_of(target), defenses(target), afflictions(target), enchantments(target));
     send(caster, ONLY);
}

/* Strike the target for three points of damage. */
void lightning(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, LGTNC, LGTNU, LGTNOT);
          }
          take_health(target, 3, 1, 0);
     }
     else {
          prfmlt(OTLGTN, name_of(caster), article(players[caster].spell), spells[players[caster].spell].name,
            sex_of(caster) == 'M' ? "his" : "her");
          send(caster, OTHERS);
          prfmlt(ULGTNU, spells[players[caster].spell].name);
          send(caster, ONLY);
          take_health(caster, 3, 0, 0);
     }
     players[target].lightning_hits++;
     if (players[target].lightning_hits >= 8) {
          players[target].secrets |= K_DISCHARGE;
          players[target].lightning_hits = 0;
          prfmlt(GETDISC);
          send(target, ONLY);
     }
}

/* Strike the opponent with a bolt of energy. */
void discharge(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, DISCC, DISCU, DISCOT);
          }
          take_health(target, 5, 1, 0);
          players[caster].secrets &= ~K_DISCHARGE;
     }
     else {
          prfmlt(UDISCU, spells[players[caster].spell].name);
          send(caster, ONLY);
     }
}

/* Deal six damage to the target and three to the caster. */
void blast(int caster)
{
     int health; /* Current hit points */

     health = players[players[caster].focus].health;
     if (players[caster].focus != caster) {
          tell_spell(caster, players[caster].focus, BLSTC, BLSTU, BLSTOT);
          take_health(players[caster].focus, 6, 0, 0);
          take_health(caster, 3, 0, 0);
     }
     else {
          prfmlt(OTBLST, name_of(caster));
          send(caster, OTHERS);
          prfmlt(ULGTNU);
          send(caster, ONLY);
          take_health(caster, 9, 0, 0);
     }
     if (nterms == caster && players[caster].focus == opponent) {
          try_blast++;
          if (players[opponent].health < health) {
               hit_blast++;
          }
     }
}

/* Deal one point of damage with a dart. */
void dart(int caster, int target, int by_prism)
{
     int n;

     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, DARTC, DARTU, DARTOT);
          }
          take_health(target, 1, 1, 0);
          n = random(4);
          if (n == 0) {
               disturb(target);
          }
     }
     else {
          prfmlt(OTDART, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UDARTU);
          send(caster, ONLY);
          take_health(caster, 1, 1, 0);
     }
     if (nterms == caster && dart_to_disturb) {
          dart_to_disturb = 0;
          try_dart++;
          if (target == opponent && players[target].confused >= players[target].time
            && ((spells[players[target].spell].kind == DAMAGE && players[target].focus == opponent)
              || (spells[players[target].spell].kind == HEALING && players[target].focus == nterms)
              || (spells[players[target].spell].kind == AFFLICTION && players[target].focus == opponent)
              || (spells[players[target].spell].kind == DEFENSE && players[target].focus == nterms)
              || players[target].confused)) {
               hit_dart++;
          }
     }
}

/* Spread the next incoming spell to the other players. */
void prism(int caster)
{
     if (players[caster].focus != caster) {
          tell_spell(caster, players[caster].focus, PRSMC, PRSMU, PRSMOT);
          players[players[caster].focus].flags |= PRISMATIC;
     }
     else {
          prfmlt(OTPRSM, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UPRSMU);
          send(caster, ONLY);
          players[caster].flags |= PRISMATIC;
     }
}

/* Block the next direct damage spell. */
void block(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, BLOKC, BLOKU, BLOKOT);
          }
          players[target].flags |= BLOCKING;
     }
     else {
          prfmlt(OTBLOK, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UBLOKU);
          send(caster, ONLY);
          players[caster].flags |= BLOCKING;
     }
}

/* Add armor against direct damage. */
void armor(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, ARMRC, ARMRU, ARMROT);
          }
     }
     else {
          prfmlt(OTARMR, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UARMRU);
          send(caster, ONLY);
     }
     players[target].armor++;
}

/* Grant the target secret spell knowledge. */
void enlighten(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, ENLIC, ENLIU, ENLIOT);
          }
     }
     else {
          prfmlt(OTENLI, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UENLIU);
          send(caster, ONLY);
     }
     if (random(2)) {
          switch (random(5) + 1) {
          case 1:
               players[target].secrets |= K_BEESWARM;
               break;
          case 2:
               players[target].secrets |= K_RECHARGE;
               break;
          case 3:
               players[target].secrets |= K_VANISH;
               break;
          case 4:
               players[target].secrets |= K_STEALTH;
               break;
          case 5:
               players[target].secrets |= K_ARMOR;
               break;
          }
     }
}

/* Set the direct damage shield counter to two. */
void shield(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, SHLDC, SHLDU, SHLDOT);
          }
          players[target].shield = 2;
     }
     else {
          prfmlt(OTSHLD, name_of(caster));
          send(caster, OTHERS);
          prfmlt(USHLDU);
          send(caster, ONLY);
          players[caster].shield = 2;
     }
     if (nterms == caster) {
          try_shield++;
     }
}

/* Reverse healing and damage for a limited time. */
void invert(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, INVTC, INVTU, INVTOT);
          }
          players[target].invert = players[target].invert + 25;
     }
     else {
          prfmlt(OTINVT, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UINVTU);
          send(caster, ONLY);
          players[caster].invert = players[caster].invert + 25;
     }
}

/* Increase healing and damage for the rest of the game. */
void magnify(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, MAGNC, MAGNU, MAGNOT);
          }
          players[target].magnify = players[target].magnify + 1;
     }
     else {
          prfmlt(OTMAGN, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UMAGNU);
          send(caster, ONLY);
          players[caster].magnify = players[caster].magnify + 1;
     }
}

/* Extend the hit point cost of casting by thirty seconds. */
void bloodmana(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, BMNAC, BMNAU, BMNAOT);
          }
          players[target].bloodmana = players[target].bloodmana + 30;
     }
     else {
          prfmlt(OTBMNA, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UBMNAU);
          send(caster, ONLY);
          players[caster].bloodmana = players[caster].bloodmana + 30;
     }
}

/* Complete the target's pending spell immediately. */
void release(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, RLSEC, RLSEU, RLSEOT);
          }
          players[target].time = 0;
     }
     else {
          prfmlt(OTRLSE, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(URLSEU);
          send(caster, ONLY);
     }
     if (nterms == caster) {
          try_release++;
          released = 1;
     }
}

/* Reverse the next healing or damage effect. */
void twist(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, TWISC, TWISU, TWISOT);
          }
          players[target].flags |= TWISTED;
     }
     else {
          prfmlt(OTTWIS, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UTWISU);
          send(caster, ONLY);
          players[caster].flags |= TWISTED;
     }
}

/* Inflict disease on the target. */
void disease(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, DISEC, DISEU, DISEOT);
          }
          players[target].flags |= DISEASED;
     }
     else {
          prfmlt(OTDISE, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UDISEU);
          send(caster, ONLY);
          players[caster].flags |= DISEASED;
     }
}

/* Prevent casting for thirty seconds. */
void curse(int caster, int target, int by_prism)
{
     if (nterms == caster) {
          try_curse++;
     }
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, CURSC, CURSU, CURSOT);
          }
          if (!is_blessed(target)) {
               players[target].curse = players[target].curse + 30;
          }
          if (nterms == caster) {
               hit_curse++;
          }
     }
     else {
          prfmlt(OTCURS, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UCURSU);
          send(caster, ONLY);
          players[caster].curse = players[caster].curse + 30;
     }
}

/* Apply the periodic mana loss to the target. */
void manarot(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, MROTC, MROTU, MROTOT);
          }
          players[target].manarot = players[target].manarot + 30;
     }
     else {
          prfmlt(OTMROT, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UMROTU);
          send(caster, ONLY);
          players[caster].manarot = players[caster].manarot + 30;
     }
}

/* Apply recurring damage at five-second intervals. */
void leech(int caster, int target, int by_prism)
{
     if (nterms == caster) {
          try_leech++;
     }
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, LECHC, LECHU, LECHOT);
          }
          if (!is_blessed(target)) {
               players[target].leech = players[target].leech + 60;
               players[target].leech_tick = 5;
          }
          if (nterms == caster) {
               hit_leech++;
          }
     }
     else {
          prfmlt(OTLECH, name_of(caster));
          send(caster, OTHERS);
          prfmlt(ULECHU);
          send(caster, ONLY);
          players[caster].leech = players[caster].leech + 60;
          players[caster].leech_tick = 5;
     }
}

/* Apply periodic swarm damage and confusion. */
void beeswarm(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, SWRMC, SWRMU, SWRMOT);
          }
     }
     else {
          prfmlt(OTSWRM, name_of(caster));
          send(caster, OTHERS);
          prfmlt(USWRMU);
          send(caster, ONLY);
     }
     if (!is_blessed(target)) {
          players[target].swarm = players[target].swarm + 30;
          players[target].swarm_tick = 5;
     }
}

/* From now on the caster draws points from the target. */
void thieve(int caster, int target)
{
     if (nterms != target) {
          if (sameas(uacoff(target)->userid, high_player)) {
               players[caster].steal_tick = 5;
               players[caster].victim = target;
               tell_spell(caster, target, THVEC, THVEU, THVEOT);
          }
          else {
               prfmlt(THVWRG, uacoff(caster)->userid);
               send(caster, OTHERS);
               prfmlt(UTVWRG);
               send(caster, ONLY);
          }
     }
}

/* The strong computer mage comes to fight the target. */
void summon(int caster, int target)
{
     if (caster != target && nterms != target) {
          if (summoner != NO_ONE) {
               prfmlt(SUMMPF);
               send(NO_ONE, OTHERS);
          }
          tell_spell(caster, target, SUMMC, SUMMU, SUMMOT);
          strcpy(mage_name, high_mage_name);
          mage_sex = high_mage_sex;
          difficulty = high_mage_difficulty;
          reset_player(nterms);
          mage_focus(nterms);
          players[nterms].level = high_mage_level;
          players[nterms].health = FULL_HEALTH;
          players[nterms].mana = FULL_MANA;
          players[nterms].real_level = players[nterms].level;
          players[nterms].score = difficulty;
          players[nterms].kills = 0;
          players[nterms].flags |= PLAYING;
          summoner = caster;
          summoned = target;
          opponent = target;
          mage_playing = 1;
          players[caster].secrets &= ~K_SUMMON;
     }
     else {
          prfmlt(USMWRG);
          send(caster, ONLY);
          /* Original: the computer mage, not the caster, forgets the spell. */
          players[nterms].secrets &= ~K_SUMMON;
     }
}

/* Freeze the target for one minute. */
void freeze(int caster, int target, int by_prism)
{
     players[caster].flags |= USED_FREEZE;
     players[caster].secrets &= ~K_FREEZE;
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, FRZEC, FRZEU, FRZEOT);
          }
          players[target].freeze = 60;
     }
     else {
          prfmlt(OTFRZE, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UFRZEU);
          send(caster, ONLY);
          players[caster].freeze = 60;
     }
}

/* Reduce the target's level for the rest of the battle. */
void fubar(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, FUBAC, FUBAU, FUBAOT);
          }
          if (players[target].level > 1) {
               players[target].level--;
          }
     }
     else {
          prfmlt(OTFUBA, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UFUBAU);
          send(caster, ONLY);
          players[caster].level--;
     }
}

/* Force random focus changes for one minute. */
void boggle(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, BOGGC, BOGGU, BOGGOT);
          }
          players[target].boggle = players[target].boggle + 60;
     }
     else {
          prfmlt(OTBOGG, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UBOGGU);
          send(caster, ONLY);
          players[caster].boggle = players[caster].boggle + 60;
     }
}

/* Protect the target from direct damage for 45 seconds. */
void phase(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, PHASC, PHASU, PHASOT);
          }
          players[target].phase = players[target].phase + 45;
     }
     else {
          prfmlt(OTPHAS, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UPHASU);
          send(caster, ONLY);
          players[caster].phase = players[caster].phase + 45;
     }
}

/* Prevent other mages from focusing on the target. */
void vanish(int caster, int target, int by_prism)
{
     int i;

     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, VNSHC, VNSHU, VNSHOT);
          }
     }
     else {
          prfmlt(OTVNSH, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UVNSHU);
          send(caster, ONLY);
     }
     players[caster].vanish = players[caster].vanish + 30;
     for (i = 0; i < nterms + mage_playing; i++) {
          if (players[i].focus == target) {
               players[i].focus = i;
          }
     }
}

/* Conceal the pending spell from other players. */
void stealth(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, STLHC, STLHU, STLHOT);
          }
     }
     else {
          prfmlt(OTSTLH, name_of(caster));
          send(caster, OTHERS);
          prfmlt(USTLHU);
          send(caster, ONLY);
     }
     players[caster].stealth = players[caster].stealth + 60;
}

/* Remove the casting delay from the next spell. */
void instant(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, INSTC, INSTU, INSTOT);
          }
          players[target].flags |= INSTANTLY;
     }
     else {
          prfmlt(OTINST, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UINSTU);
          send(caster, ONLY);
          players[caster].flags |= INSTANTLY;
     }
}

/* Halve incoming damage while absorption lasts. */
void absorb(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, ABSBC, ABSBU, ABSBOT);
          }
          players[target].absorb = players[target].absorb + 40;
     }
     else {
          prfmlt(OTABSB, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UABSBU);
          send(caster, ONLY);
          players[caster].absorb = players[caster].absorb + 40;
     }
}

/* Restore two hit points to the target. */
void heal(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, HEALC, HEALU, HEALOT);
          }
          add_health(target, 2, 0, 0);
     }
     else {
          prfmlt(OTHEAL, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UHEALU);
          send(caster, ONLY);
          add_health(caster, 2, 0, 0);
     }
}

/* Refill the target's health and mana. */
void sphere(int caster, int target)
{
     tell_spell(caster, target, SPHRC, SPHRU, SPHROT);
     players[target].mana = FULL_MANA;
     players[target].health = FULL_HEALTH;
}

/* Restore thirty mana. */
void boost(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, BOSTC, BOSTU, BOSTOT);
          }
          add_mana(target, 30, 0);
     }
     else {
          prfmlt(OTBOST, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UBOSTU);
          send(caster, ONLY);
          add_mana(caster, 30, 0);
     }
}

/* Refill the mana pool. */
void recharge(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, RCRGC, RCRGU, RCRGOT);
          }
     }
     else {
          prfmlt(OTRCRG, name_of(caster));
          send(caster, OTHERS);
          prfmlt(URCRGU);
          send(caster, ONLY);
     }
     if (!players[target].exorbitant) {
          add_mana(target, 100, 0);
     }
     else {
          players[target].mana = 500;
     }
}

/* Drain thirty mana from the target. */
void drain(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, DRANC, DRANU, DRANOT);
          }
          add_mana(target, -30, 0);
     }
     else {
          prfmlt(OTDRAN, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UDRANU);
          send(caster, ONLY);
          add_mana(caster, -30, 0);
     }
}

/* Transfer fifteen mana from the target to the caster. */
void syphon(int caster, int target, int by_prism)
{
     if (nterms == caster) {
          try_syphon++;
     }
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, SYPHC, SYPHU, SYPHOT);
          }
          add_mana(target, -15, 0);
          add_mana(caster, 15, 0);
          if (players[target].mana > 0) {
               hit_syphon++;
          }
     }
     else {
          prfmlt(OTSYPH, name_of(caster));
          send(caster, OTHERS);
          prfmlt(USYPHU);
          send(caster, ONLY);
     }
}

/* Divert the next incoming spell to the designated player. */
void redirect(int caster)
{
     if (players[caster].focus != caster) {
          tell_spell(caster, players[caster].focus, REDTC, REDTU, REDTOT);
          players[caster].redirect = players[caster].focus;
     }
     else {
          prfmlt(OTREDT, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UREDTU);
          send(caster, ONLY);
          players[caster].redirect = NO_ONE;
     }
}

/* Duplicate the next spell for a second recipient. */
void fork(int caster)
{
     if (players[caster].focus != caster) {
          tell_spell(caster, players[caster].focus, SPLTC, SPLTU, SPLTOT);
          players[caster].fork = players[caster].focus;
     }
     else {
          prfmlt(OTSPLT, name_of(caster));
          send(caster, OTHERS);
          prfmlt(USPLTU);
          send(caster, ONLY);
          players[caster].fork = caster;
     }
}

/* Force the target to focus on a random player. */
void confusion(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, CONFC, CONFU, CONFOT);
               if (players[target].spell && !players[target].time) {
                    players[caster].secrets |= K_ADDLE;
               }
          }
          random_focus(target, 1);
     }
     else {
          prfmlt(OTCONF, name_of(caster), sex_of(caster) == 'M' ? "him" : "her");
          send(caster, OTHERS);
          prfmlt(UCONFU);
          send(caster, ONLY);
          random_focus(caster, 1);
     }
     if (nterms == caster) {
          try_confusion++;
          if (target == opponent && players[target].confused >= players[target].time
            && ((spells[players[target].spell].kind == DAMAGE && players[target].focus == opponent)
              || (spells[players[target].spell].kind == HEALING && players[target].focus == nterms)
              || (spells[players[target].spell].kind == AFFLICTION && players[target].focus == opponent)
              || (spells[players[target].spell].kind == DEFENSE && players[target].focus == nterms))) {
               hit_confusion++;
          }
     }
}

/* Confuse the target without revealing the source. */
void addle(int caster, int target)
{
     random_focus(target, 1);
     players[caster].secrets &= ~K_ADDLE;
     if (target != caster) {
          prfmlt(ADDLOT, name_of(target));
     }
     else {
          prfmlt(UADDLU);
     }
     send(caster, ONLY);
}

/* Protect against Curse and Leech for a limited time. */
void bless(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, BLESC, BLESU, BLESOT);
          }
          players[target].bless = 15;
     }
     else {
          prfmlt(OTBLES, name_of(caster));
          send(caster, OTHERS);
          prfmlt(UBLESU);
          send(caster, ONLY);
          players[caster].bless = 15;
     }
}

/* Temporarily lift the usual mana ceiling. */
void exorbitant(int caster)
{
     prfmlt(OTEXOB, name_of(caster));
     send(caster, OTHERS);
     prfmlt(UEXOBU);
     send(caster, ONLY);
     players[caster].exorbitant = 25;
}

/* Restore five hit points to the target. */
void restore(int caster, int target, int by_prism)
{
     if (target != caster) {
          if (!by_prism) {
               tell_spell(caster, target, RSTRC, RSTRU, RSTROT);
          }
          add_health(target, 5, 0, 0);
     }
     else {
          prfmlt(OTRSTR, name_of(caster));
          send(caster, OTHERS);
          prfmlt(URSTRU);
          send(caster, ONLY);
          add_health(caster, 5, 0, 0);
     }
}

/* A blessed player cannot be harmed by a curse, a leech or bees. */
int is_blessed(int who)
{
     if (players[who].bless) {
          prfmlt(OTBLS, name_of(who));
          send(who, OTHERS);
          prfmlt(BLESSD);
          send(who, ONLY);
          return 1;
     }
     return 0;
}

/* reversed: comes from take_health(), do not turn it round again */
void add_health(int who, int amount, int no_limit, int reversed)
{
     int from;

     while (players[who].redirect > NO_ONE) {
          prfmlt(REDIRH, name_of(players[who].redirect));
          send(who, ONLY);
          prfmlt(URECVH, name_of(who), name_of(players[who].redirect));
          send(who, OTHERS);
          from = who;
          who = players[who].redirect;
          players[from].redirect = NO_ONE;
     }
     if (players[who].invert && !reversed) {
          take_health(who, amount, 0, 1);
     }
     else if ((players[who].flags & TWISTED) && !reversed) {
          if (nterms == who) {
               try_twist++;
          }
          players[who].flags &= ~TWISTED;
          take_health(who, amount, 0, 1);
     }
     else {
          if (mage_playing && players[who].leech > 15) {
               leech_healed++;
          }
          players[who].leech_tick = 0;
          players[who].leech = 0;
          if (!no_limit && players[who].health + amount > FULL_HEALTH) {
               amount = FULL_HEALTH - players[who].health;
               if (amount < 0) {
                    amount = 0;
               }
          }
          if (amount) {
               if (players[who].magnify) {
                    amount = amount + players[who].magnify;
                    if (mage_playing && who == opponent) {
                         magnified = magnified - players[who].magnify;
                    }
               }
               players[who].health = players[who].health + amount;
               prfmlt(URHEAL, amount);
               send(who, ONLY);
               prfmlt(OHEALD, name_of(who));
               send(who, OTHERS);
          }
     }
}

/* Credit mana subject to the applicable ceiling. */
void add_mana(int who, int amount, int no_limit)
{
     if (players[who].exorbitant) {
          no_limit = 1;
     }
     if (!no_limit && players[who].mana + amount > FULL_MANA) {
          amount = FULL_MANA - players[who].mana;
          if (amount < 0) {
               amount = 0;
          }
     }
     if (!no_limit && players[who].mana + amount < 0) {
          amount = players[who].mana * -1;
     }
     if (amount) {
          players[who].mana = players[who].mana + amount;
     }
}

/* blockable: the defenses of the player help; reversed: comes from add_health() */
void take_health(int who, int amount, int blockable, int reversed)
{
     int luck; /* Random roll from 1 through 15 */
     int from;

     luck = random(15);
     luck++;
     if (blockable && !players[who].shield) {
          players[who].shield_hits = 0;
     }
     if ((blockable
           && ((players[who].flags & BLOCKING) || players[who].absorb || players[who].phase
             || players[who].shield))
       || players[who].armor) {
          if (players[who].phase) {
               amount = 0;
               prfmlt(PHASED);
               send(who, ONLY);
               prfmlt(OTHPSD, name_of(who));
               send(who, OTHERS);
          }
          else if (players[who].shield) {
               hit_shield++;
               players[who].shield = 0;
               prfmlt(SHLDD);
               send(who, ONLY);
               prfmlt(OTSHD, name_of(who));
               send(who, OTHERS);
               players[who].shield_hits++;
               if (players[who].shield_hits >= 3 && !(players[who].secrets & K_DEFENSELESS)) {
                    prfmlt(GETDFL);
                    send(who, ONLY);
                    players[who].secrets |= K_DEFENSELESS;
               }
               if (players[who].health <= amount && !(players[who].flags & BLOCKING) && !players[who].absorb
                 && !players[who].phase) {
                    prfmlt(URSAVD);
                    send(who, ONLY);
                    prfmlt(OTSAVD, name_of(who));
                    send(who, OTHERS);
                    players[who].health = players[who].health + 2;
               }
               amount = 0;
          }
          else if (players[who].flags & BLOCKING) {
               amount = 0;
               players[who].flags &= ~BLOCKING;
               prfmlt(BLCKD);
               send(who, ONLY);
               prfmlt(OTBLK, name_of(who));
               send(who, OTHERS);
          }
          else if (players[who].armor) {
               amount = 0;
               players[who].armor--;
               prfmlt(ARMRD);
               send(who, ONLY);
               prfmlt(OTARM, name_of(who));
               send(who, OTHERS);
          }
          else if (players[who].absorb) {
               amount = amount / 2;
               prfmlt(ABSBD);
               send(who, ONLY);
               prfmlt(OTHABS, name_of(who));
               send(who, OTHERS);
          }
     }
     if (amount) {
          if (players[who].magnify) {
               amount = amount + players[who].magnify;
               if (mage_playing && who == opponent) {
                    magnified = magnified + players[who].magnify;
               }
          }
          while (players[who].redirect > NO_ONE) {
               prfmlt(REDIRD, name_of(players[who].redirect));
               send(who, ONLY);
               prfmlt(URECVD, name_of(who), name_of(players[who].redirect));
               send(who, OTHERS);
               from = who;
               who = players[who].redirect;
               players[from].redirect = NO_ONE;
          }
          if (players[who].invert && !reversed) {
               add_health(who, amount, 0, 1);
          }
          else if ((players[who].flags & TWISTED) && !reversed) {
               if (nterms == who) {
                    try_twist++;
                    hit_twist++;
               }
               players[who].flags &= ~TWISTED;
               add_health(who, amount, 0, 1);
          }
          else {
               players[who].health = players[who].health - amount;
               prfmlt(DAMGE, amount);
               send(who, ONLY);
               prfmlt(OTDMG, name_of(who));
               send(who, OTHERS);
          }
     }
     if (luck <= amount && !players[who].invert) {
          disturb(who);
     }
}

/* A hit may cost the player the focus or the spell. */
void disturb(int who)
{
     int lose_focus; /* Focus disruption flag */
     int say;

     lose_focus = random(2);
     say = random(2);
     if (lose_focus) {
          if (say) {
               prfmlt(LOSTFOC);
               send(who, ONLY);
          }
          random_focus(who, 1);
     }
     else if (players[who].spell) {
          if (say) {
               prfmlt(LOSTSPL, spells[players[who].spell].name);
          }
          send(who, ONLY);
          players[who].spell = 0;
          players[who].time = 0;
     }
}

/* Choose a random player as the new focus. */
void random_focus(int who, int confuse)
{
     int n;
     int seconds; /* Duration in game ticks */

     n = random(nterms + mage_playing);
     do {
          while (!(players[n].flags & PLAYING) || players[who].focus == n) {
               n = random(nterms + mage_playing);
          }
          players[who].focus = n;
     } while (players[players[who].focus].vanish && players[who].focus != who);
     if (confuse) {
          seconds = random(3) + 2;
          players[who].confused = seconds;
     }
}

/* Tells everyone in the game that a spell was cast on somebody. */
void tell_spell(int caster, int target, int to_caster, int to_target, int to_others)
{
     int i;
     struct user *other;

#ifdef GCWINNT
     for (i = 0; i < nterms; i++) {
          other = usroff(i);
#else
     for (i = 0, other = user; i < nterms; i++, other++) {
#endif
          if (other->state == tlcstt && other->substt != CHTING
            && (players[i].view == VIEW_OK || (players[i].flags & PLAYING))) {
               if (i == caster) {
                    prfmlt(to_caster, name_of(target), sex_of(target) == 'M' ? "him" : "her");
               }
               else if (i == target) {
                    prfmlt(to_target, name_of(caster));
               }
               else {
                    prfmlt(to_others, name_of(caster), name_of(target), sex_of(target) == 'M' ? "him" : "her");
               }
               send(i, ONLY);
          }
     }
}
