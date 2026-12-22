/* Text objects. Names are inferred. */
#ifndef TEXT_H
#define TEXT_H

#include "render.h"
#include "texture.h"

typedef struct {
    u_char u0, v0, u1, v1;
} Glyph;

typedef struct Font {
    struct Font *next;
    char *name;
    u_short tpage;          /* 08 */
    u_short clut;
    u_char u, v;            /* 0c where the font is in the texture page */
    u_char flags;           /* 0e 1 = fixed width, 2 = fixed line height */
    char width;             /* 0f */
    char height;            /* 10 */
    char gapX;              /* 11 */
    char spaceWidth;        /* 12 */
    char gapY;              /* 13 */
    Glyph *glyphs;          /* 14 */
} Font;

/* What Object.type points to when the object is a text. */
typedef struct {
    short used;
    short length;
    u_short first;          /* 04 index in letters */
    Font *font;             /* 08 */
} Text;

typedef struct {
    char used;
    short c;
    u_short next;           /* 04 0 = last */
} Letter;

void textInit(int texts, int letters);
void textsDraw(Scene *s, Object *camera);
void textDraw(Camera *camera, Text *text, int x, int y);
Object *textCreate(int kind, Font *font, Coord *parent);
void textSet(Object *object, char *string);
int textDelete(Object *object, int tree);
Font *fontFind(char *name);
void fontAdd(Font *font);
Font *fontLoad(char *file, Texture *tex, int x, int y);
void textExit(void);

#endif
