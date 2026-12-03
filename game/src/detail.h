/* detail.h - the detail presets (LOW, MEDIUM, HIGH): how far the camera may
 * pull back and see, how many flourishes play at once, how much of the
 * road network the minimap draws, how far away standing trailers are
 * drawn, how round the models are. Their numbers come from BUDGET.CFG when it is there (`low.far =
 * 110`, ...), so the bench's measurements can retune them without a new
 * build. The governor steps below the chosen preset while frames run slow
 * (off in tests). */
#ifndef FW_DETAIL_H
#define FW_DETAIL_H

#include "dgk/base.h"

enum { DETAIL_LOW, DETAIL_MEDIUM, DETAIL_HIGH, DETAILS };

typedef struct detail {
    float far;                  /* metres: the far plane, and the world's reach round the target */
    /* metres: the far plane instead where the card's transform engine does the work (0: far): the engine's gain
     * spent on distance (the Radeon 7500 and 7200, the Quadro2 MXR; the owner, 2026-11-27) */
    float far_engine;
    int zoom_max;               /* the furthest zoom allowed: 0 near, 1 normal, 2 far */
    int coins, confetti, dust;  /* flourishes at once (at most fx's pools) */
    int minimap_step;           /* road points one minimap segment spans */
    float trailers;             /* metres within which standing trailers are drawn */
    int models;                 /* how round the models are: 0 boxes, 1 rounded, 2 rounder */
    float pitch_min;            /* degrees down: how low the camera comes at speed (under 30: sky and fog) */
    /* GL fog when the camera sees that far: 1 always, 2 only where the card's transform engine fogs (DOS-GL's
     * GL_DGL_hw_tnl: the Radeon 7500 and 7200, the Quadro2 MXR); else (0, or 2 elsewhere) sky.c's haze instead. */
    int fog;
    /* seconds of travel the camera aims ahead of the rig at speed: LOW's 1.2 (its camera stays higher, the
     * owner found little road ahead, 2026-11-27), MEDIUM's and HIGH's 0.6 */
    float lookahead;
    /* 1: real shadows for the moving vehicles (shadow.c's stencil volumes) where the screen has a stencil buffer
     * (32-bit colour on DOS-GL's cards that have one); 0, or no stencil: the soft shadows under them */
    int shadows;
} detail;

extern const char *const detail_name[DETAILS];

/* The compiled-in presets, then BUDGET.CFG's numbers over them (if found). */
void detail_load(detail presets[DETAILS], const char *budget_path);
int  detail_parse(const char *name);          /* "low", "medium", "high"; -1 if neither */
/* The preset a card is meant for (the owner's targets, 2026-11-19): LOW
 * for the G200 (and the G100, the software renderer, anything unknown on
 * DOS-GL), MEDIUM for the G400, G450, the TNT2, the Radeon 7000/VE (RV100:
 * no transform engine; the owner, 2026-11-26), the Rage 128 Pro and the
 * GeForce2 MX 100/200, HIGH for the Radeon 7200 and 7500 (when DOS-GL drives
 * them), the Quadro2 MXR, the GeForce2 MX and Go (their transform engine;
 * the owner, 2026-11-27) and a desktop's own OpenGL. From
 * glGetString(GL_RENDERER): "DOS-GL on MGA-G450" and the like. */
int  detail_for_renderer(const char *renderer);
/* Whether the card's transform engine does the work (DOS-GL's GL_DGL_hw_tnl in glGetString(GL_EXTENSIONS)):
 * lighting, fog and buffer objects in its memory. */
int  detail_engine(const char *extensions);
int  detail_fog(const detail *d, int engine);  /* whether GL fog is drawn (else the haze) */
float detail_far(const detail *d, int engine); /* the far plane: far_engine on the engine (if set), else far */

/* The governor: fed each frame's milliseconds, it steps down a notch after
 * 2 s averaging slower than 36 ms (under 28 fps) and back up after 6 s
 * faster than 25 ms. Each notch is a preset lower; below LOW, the far
 * plane shrinks a fifth a notch. */
typedef struct governor {
    int on, notch;
    float avg_ms, slow_ms, fast_ms;
} governor;

int    governor_frame(governor *g, float frame_ms);   /* 1 when the notch changed */
detail detail_effective(const detail presets[DETAILS], int chosen, int notch);

#endif
