/* overlay.h — what is drawn over the scene, and the textures every scene shares. Names: leads. */
#pragma once

void loading_draw(void);           /* FUN_00458cb0: "now loading" and its turning sign */
void magic_circle_draw(void);      /* FUN_0040ade0: the magic circle (five turning quads in the first stone's colour), into its render target */
void item_box_draw(void);          /* FUN_0040b0d0: the item just found: slides in, its name, its icon */
void speech_draw(void);            /* FUN_0040a800: the talk box and its up to four lines */
void staff_draw(void);             /* FUN_0041b280: the staff roll: pictures, the names, the last lines */
void shared_textures_load(void);   /* FUN_0045f650 */
