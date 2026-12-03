/* shadow.h - real shadows for the moving vehicles: stencil shadow volumes (the owner's "try stencil shadows",
 * 2026-12-03).
 *
 * Where the screen has a stencil buffer and the detail asks for it (BUDGET.CFG's `shadows`), each vehicle is
 * given a few closed boxes roughly its shape (the tractor's chassis and cab, a trailer's body or load, a car),
 * and each box throws a volume along the sun: the baked shadows' sun, 0.35 m south-east for each metre of
 * height. The volumes are counted into the stencil buffer (z-pass: their faces towards the camera up, those away
 * down; the camera, high above, is never inside one), and one dark quad over the screen shades every pixel the
 * count leaves above zero: road, kerb, wall, a parked trailer's or a car's box seen past them. All before the
 * vehicles are drawn, so none shades itself where its box stands proud of its rounded body (one vehicle's
 * shadow on another is the price). Elsewhere the soft shadows under the vehicles (lorry.c) stay. */
#ifndef SHADOW_H
#define SHADOW_H

#include "world.h"

void shadow_volumes_begin(void);
/* A box from a0 to a1 metres along heading from (x, y), half wide either side, from h0 to h1 metres above the
 * ground at its middle. */
void shadow_box(const world *w, float x, float y, float heading, float a0, float a1, float half, float h0, float h1);
void shadow_volumes_end(void);                     /* counts the volumes and shades where they fall */

#endif
