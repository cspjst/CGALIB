/**
 * A playing card that hangs off the edges of the screen, or wraps round them. Written by Claude.
 */
#ifndef DEMO_BOUND_H
#define DEMO_BOUND_H

/**
 * mode 6, one masked card from CARDPACK.PBM over a dithered background, saved under and restored each frame
 * + T torus: it goes off one edge and comes on at the opposite one
 * + H hang: it goes right off, then turns round and comes back
 * + arrow keys change its speed, space stops it, ESC or ENTER quits and prints the frames a second
 * @note run from bin: the art is ..\img\CARDPACK.PBM
 */
void demo_bound();

#endif
