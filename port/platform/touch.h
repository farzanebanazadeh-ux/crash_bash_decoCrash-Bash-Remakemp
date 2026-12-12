/* On-screen buttons for a touch screen (touch.c): pad 1's buttons from fingers on the window, and their shapes, which the renderer
 * draws over the picture at the window's own size (gfx.c). They show from the start on Android, and anywhere once the screen is touched;
 * a controller or the keyboard hides them again, until the next touch. */
#ifndef TOUCH_H
#define TOUCH_H

#include <stdint.h>
#include <SDL3/SDL_events.h>

/* A finger down, moving or up, or any other event, as host_poll gets them. */
void touch_event(const SDL_Event *e);
void touch_set_mode(int mode);
void touch_set_menu(int on);
int touch_claims(float x,float y);
/* Another way of playing was used (a key or a controller's button): the buttons go. */
void touch_other_input(void);
/* pad 1's buttons that fingers hold (PAD_ bits). */
int touch_buttons(void);
int touch_sticks(unsigned char out[4]);
int touch_cheats_poll(int online,int *enabled,unsigned *flags);

/* The shapes, as triangles in the window's pixels, w x h: first the buttons themselves, drawn at alpha[0], then their marks at alpha[1]
 * (TOUCH_BODY_ALPHA and TOUCH_MARK_ALPHA, less once nothing's touched them for a while). Returns how many corners there are in all,
 * and *bodies how many of them are the buttons'; 0 when they're hidden. rgb is 0xBBGGRR. */
#define TOUCH_BODY_ALPHA 0.12f
#define TOUCH_MARK_ALPHA 0.45f
typedef struct TouchVert {
    float x, y;
    uint32_t rgb;
} TouchVert;
int touch_shapes(int w, int h, TouchVert *out, int max, int *bodies, float alpha[2]);

/* The part of a window of w x h pixels that's the picture's: all of it, unless the buttons are shown and set apart from the picture
 * (the settings' buttons_apart), when they have the rest. */
void touch_picture_area(int w, int h, int *x, int *y, int *area_w, int *area_h);
/* Whether the buttons have taken a part of the window, or given it back, since this was last asked: the picture's to be fitted again. */
int touch_area_changed(void);

#endif
