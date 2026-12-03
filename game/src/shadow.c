/* shadow.c - stencil shadow volumes for the moving vehicles (see shadow.h). */
#include "shadow.h"
#include "dgk/gfx.h"
#include <GL/gl.h>
#include <math.h>

#define SHADOW_MAX_BOXES 96
#define SHADOW_DARK 100                 /* of 255: the shade laid over the volumes' footprints */
#define SHADOW_DEPTH 30.0f              /* metres below a box's top the volume reaches: well into the ground */

/* The sun's way through the world (GL's axes: x east, y up, z south): down, and 0.35 m south-east a metre, as
 * the buildings' baked shadows (tools/fwgen.c's ground_shadow). */
static const float sun[3] = { 0.35f, -1.0f, 0.35f };

static float boxes[SHADOW_MAX_BOXES][8][3];      /* each box's corners, GL's axes */
static int nboxes;

/* A box's six faces by its corners (0-3 the bottom, 4-7 the top, each counter-clockwise from above), each in
 * the order that faces out. */
static const int faces[6][4] = { { 0, 3, 2, 1 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 },
                                 { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 } };

void shadow_volumes_begin(void)
{
    nboxes = 0;
}

void shadow_box(const world *w, float x, float y, float heading, float a0, float a1, float half, float h0, float h1)
{
    static const float sa[4] = { 0, 1, 1, 0 }, sc[4] = { -1, -1, 1, 1 };
    float c = cosf(heading), s = sinf(heading), ground, (*b)[3];
    int k;
    if (nboxes == SHADOW_MAX_BOXES)
        return;
    b = boxes[nboxes++];
    ground = world_height(w, x + c * (a0 + a1) * 0.5f, y + s * (a0 + a1) * 0.5f);
    for (k = 0; k < 4; k++) {
        float a = sa[k] ? a1 : a0, d = sc[k] * half;
        float px = x + c * a - s * d, py = y + s * a + c * d;
        b[k][0] = b[k + 4][0] = px;
        b[k][2] = b[k + 4][2] = -py;
        b[k][1] = ground + h0;
        b[k + 4][1] = ground + h1;
    }
}

/* One box's volume: the faces towards the sun where they are, those away from it pushed along the sun below the
 * ground, and a side across every edge between the two (the box's outline as the sun sees it). Each face is
 * wound to face out of the volume, which is convex, so the camera's side of it is the side culling keeps. */
static void volume(const float (*b)[3])
{
    float lit[6], e[3], far[8][3];
    int f, k, g;
    for (k = 0; k < 3; k++)
        e[k] = sun[k] * (SHADOW_DEPTH + (b[4][1] - b[0][1]));
    for (k = 0; k < 8; k++) {
        far[k][0] = b[k][0] + e[0];
        far[k][1] = b[k][1] + e[1];
        far[k][2] = b[k][2] + e[2];
    }
    for (f = 0; f < 6; f++) {                        /* towards the sun: its outward normal against the sun's way */
        const float *p0 = b[faces[f][0]], *p1 = b[faces[f][1]], *p2 = b[faces[f][2]];
        float u[3] = { p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2] };
        float v[3] = { p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2] };
        float n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
        lit[f] = n[0] * sun[0] + n[1] * sun[1] + n[2] * sun[2] < 0 ? 1.0f : 0.0f;
    }
    for (f = 0; f < 6; f++) {                        /* the caps: lit faces where they are, unlit ones pushed */
        const float(*src)[3] = lit[f] ? b : (const float(*)[3])far;
        for (k = 0; k < 4; k++)
            glVertex3fv(src[faces[f][k]]);
    }
    /* The sides: an edge of a lit face shared with an unlit one, walked as the lit face walks it, swept along
     * the sun (the lit face's winding makes the side face out). */
    for (f = 0; f < 6; f++) {
        if (!lit[f])
            continue;
        for (k = 0; k < 4; k++) {
            int a = faces[f][k], z = faces[f][(k + 1) & 3];
            for (g = 0; g < 6; g++) {                /* the other face on this edge: walked z to a */
                int j;
                if (g == f || lit[g])
                    continue;
                for (j = 0; j < 4; j++)
                    if (faces[g][j] == z && faces[g][(j + 1) & 3] == a)
                        break;
                if (j < 4) {
                    glVertex3fv(b[z]);
                    glVertex3fv(b[a]);
                    glVertex3fv(far[a]);
                    glVertex3fv(far[z]);
                }
            }
        }
    }
}

static void volumes(void)
{
    int i;
    glBegin(GL_QUADS);
    for (i = 0; i < nboxes; i++)
        volume((const float(*)[3])boxes[i]);
    glEnd();
    dgk_gfx_draws++;
    dgk_gfx_tris += (uint32_t)nboxes * 2 * 12;
}

void shadow_volumes_end(void)
{
    if (!nboxes)
        return;
    /* The count: no colour, no depth written; faces towards the camera up where they are in front of what was
     * drawn, faces away down (z-pass). GL_LESS: a box's lit face lying on its vehicle's own skin counts nothing. */
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LESS);
    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    volumes();
    glCullFace(GL_FRONT);
    glStencilOp(GL_KEEP, GL_KEEP, GL_DECR);
    volumes();
    glCullFace(GL_BACK);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    /* The shade: one quad over the screen where the count isn't zero. */
    glStencilFunc(GL_NOTEQUAL, 0, 0xFF);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
    dgk_gfx_overlay_begin();
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4ub(0, 0, 0, SHADOW_DARK);
    glBegin(GL_QUADS);
    glVertex2f(0, 0);
    glVertex2f(0, 480);
    glVertex2f(640, 480);
    glVertex2f(640, 0);
    glEnd();
    glDisable(GL_BLEND);
    dgk_gfx_overlay_end();
    glDisable(GL_STENCIL_TEST);
    dgk_gfx_draws++;
    dgk_gfx_tris += 2;
}
