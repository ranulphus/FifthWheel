/* game.h - the game's state, shared by the loop (main.c) and the HUD
 * (hud.c). */
#ifndef FW_GAME_H
#define FW_GAME_H

#include "dgk/dgk.h"
#include "dgk/replay.h"
#include "autopilot.h"
#include "traffic.h"
#include "camera.h"
#include "career.h"
#include "menu.h"
#include "detail.h"
#include "fx.h"
#include "garage.h"
#include "input.h"
#include "jobpilot.h"
#include "jobs.h"
#include "lorry.h"
#include "vehicle.h"
#include "world.h"

enum { MODE_DRIVE, MODE_TOUR, MODE_JOB, MODE_CAREER };   /* keys (jobs where there are depots); -autopilot; -autojob;
                                                            -autocareer */

typedef struct game {
    const char *world_path, *record_path, *replay_path, *dbtest;
    int mode, laps_wanted, hash, trace, desync, last_laps, tourshots;
    int job_from, job_to, job_bay;  /* -job D:T:B (job_to -1: none) */
    int dockpose;                   /* -dockpose */
    int posed;                      /* -pose X:Y:H:V: the rig held there, the camera told it moves at V */
    int parked;                     /* -park X:Y:H: the game starts with the rig standing there (tests) */
    int highlights;                 /* -highlights: three pieces of the job timed (main.c, FW3) */
    int hl_phase, hl_ff, hl_town;   /* which piece or gap; fast-forwarding; the town timed */
    unsigned long steps, hl_mark, hl_coupled;   /* drive steps; the piece's first; the coupling's */
    float pose[4];
    int calibrate_only, joylog;     /* -calibrate (then quit), -joylog */
    dgk_cfg cfg;                    /* the settings file */
    const char *cfg_path;
    joymap jmap;                    /* the joystick's controls */
    calib cal;                      /* the calibration screen (cal.step CAL_OFF: closed) */
    career car;                     /* money and the garage's items, kept in CAREER.DAT */
    garage gar;                     /* the garage (gar.open) */
    fx fxs;                         /* coins, confetti, dust, the cab's springs (looks only) */
    detail presets[DETAILS];        /* from BUDGET.CFG over the built-in ones */
    int detail_chosen;              /* -detail, FWHEEL.CFG's detail, or MEDIUM */
    governor gov;                   /* steps below it while frames run slow (not in tests) */
    detail det;                     /* in force now */
    int engine;                     /* the card's transform engine does lighting, fog, buffers (detail_engine) */
    int fog_on;                     /* GL fog drawn (detail_fog), else the haze */
    int real_shadows;               /* shadow.c's volumes (the detail's shadows, a stencil buffer), else soft ones */
    const char *budget_path;
    menu men;                       /* the title, pause and options screens */
    int title_wanted;               /* -title (tests: the title even with -test) */
    uint32_t crash_at;              /* FW_CRASH=N: a deliberate fault at tick N */
    int zoom_wanted;                /* -zoom N (-1: normal) */
    int hits_seen, fxtest;          /* bumps already shaken; -fxtest */
    const char *career_path;        /* -career FILE, FW_CAREER, or the default */
    int careerful;                  /* the career is loaded and saved (play, or -career given) */
    int career_given, start_money;  /* -career; -money N (tests) */
    int soundtest;                  /* -soundtest */
    int music_on;                   /* the FM music: when playing, or -musictest (the driving tunes) in a test */
    int musictest;
    const char *music_tune;         /* -musictune: that one alone */
    int rearcam;                    /* coupling or docking in reverse: the reversing camera's look */
    world w;
    rig r, r_prev;
    camera cam, cam_prev;
    autopilot ap;
    traffic traffic;            /* the cars on the roads */
    int ncars;                  /* -cars N (0: none); TRAFFIC_CARS */
    jobs jobs;
    int has_jobs;               /* the world has depots, and this is not the tour */
    jobpilot jp;
    int autotake;               /* -autojob: the offer to take (1-3) in the first tick */
    int career_want, career_spend;  /* -autocareer N: deliveries to play to; -spender K: cosmetics bought first */
    int cp_shunts, cp_mark, cp_stuck;   /* the career's autopilot: shunts in a row; jobs done; no progress */
    int cp_rounds, cp_trips, cp_rounds_seen;   /* -rounds N: rounds wanted; depots driven to; rounds when last */
    unsigned long cp_tick;          /* when a job was last done */
    uint32_t done_tick;         /* -autojob: when the delivery was made */
    lorry_meshes lorry;
    dgk_font font;
    dgk_replay *replay;
    float steer, accel, decel;  /* keyboard, smoothed */
    int jackknifes_seen;
    const char *callout, *callout2;
    char callout_buf[24];
    uint32_t callout_rgba, callout_tick;
    uint64_t fps_t0;
    uint32_t fps_frames;
    float fps;
} game;

void hud_draw(game *g);
void hud_callout(game *g, const char *text, const char *text2, uint32_t rgba);

#endif
