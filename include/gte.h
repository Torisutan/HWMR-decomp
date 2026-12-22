/* Software version of the PlayStation GTE. Registers and commands carry the hardware / PsyQ names; which name belongs
   to which address is inferred from the arithmetic and from the FLAG bits. */
#ifndef GTE_H
#define GTE_H

/* As in PsyQ libgte.h */
typedef struct {
    short vx, vy, vz, pad;
} SVECTOR;

typedef struct {
    short vx, vy;
} DVECTOR;

typedef struct {
    char r, g, b, cd; /* unsigned in PsyQ; the code here reads them signed */
} CVECTOR;

extern int gteTR[3];        /* translation */
extern int gteFLAG;
extern short gteR[3][3];    /* rotation matrix */
extern int gteOFX, gteOFY;  /* screen offset */
extern int gteH;            /* distance to the screen */
extern int gteOP1[3];       /* operands of gte_op */
extern int gteOP2[3];
extern short gteLR[3][3];   /* light colour matrix, unused */
extern CVECTOR gteRGB;
extern int gteMAC0;
extern short gteOTZ;
extern short gteSZ0, gteSZ1, gteSZ2, gteSZ3;
extern CVECTOR gteRGB0, gteRGB1, gteRGB2;
extern short gteIR0;
extern int gteMAC[3];       /* MAC1-3 */
extern int gteFC[3];        /* far colour */
extern SVECTOR gteIR;       /* IR1-3 */
extern SVECTOR gteV0, gteV1, gteV2;
extern int gteBK[3];        /* back colour, unused */
extern short gteL[3][3];    /* light matrix */
extern DVECTOR gteSXY0, gteSXY1, gteSXY2;

/* Register access. The names are those of the PsyQ macros that do the same. */
#define gte_SetRotMatrix(r) \
    gteR[0][0] = (r)->m[0][0]; \
    gteR[0][1] = (r)->m[0][1]; \
    gteR[0][2] = (r)->m[0][2]; \
    gteR[1][0] = (r)->m[1][0]; \
    gteR[1][1] = (r)->m[1][1]; \
    gteR[1][2] = (r)->m[1][2]; \
    gteR[2][0] = (r)->m[2][0]; \
    gteR[2][1] = (r)->m[2][1]; \
    gteR[2][2] = (r)->m[2][2]

#define gte_SetLightMatrix(r) \
    gteL[0][0] = (r)->m[0][0]; \
    gteL[0][1] = (r)->m[0][1]; \
    gteL[0][2] = (r)->m[0][2]; \
    gteL[1][0] = (r)->m[1][0]; \
    gteL[1][1] = (r)->m[1][1]; \
    gteL[1][2] = (r)->m[1][2]; \
    gteL[2][0] = (r)->m[2][0]; \
    gteL[2][1] = (r)->m[2][1]; \
    gteL[2][2] = (r)->m[2][2]

#define gte_TransposeMatrix(r, t) \
    (t)->m[0][0] = (r)->m[0][0]; \
    (t)->m[0][1] = (r)->m[1][0]; \
    (t)->m[0][2] = (r)->m[2][0]; \
    (t)->m[1][0] = (r)->m[0][1]; \
    (t)->m[1][1] = (r)->m[1][1]; \
    (t)->m[1][2] = (r)->m[2][1]; \
    (t)->m[2][0] = (r)->m[0][2]; \
    (t)->m[2][1] = (r)->m[1][2]; \
    (t)->m[2][2] = (r)->m[2][2]

/* No rotation, no translation. */
#define gte_SetIdentity() \
    gteR[0][0] = 0x1000; \
    gteR[0][1] = 0; \
    gteR[0][2] = 0; \
    gteR[1][0] = 0; \
    gteR[1][1] = 0x1000; \
    gteR[1][2] = 0; \
    gteR[2][0] = 0; \
    gteR[2][1] = 0; \
    gteR[2][2] = 0x1000; \
    gteTR[0] = 0; \
    gteTR[1] = 0; \
    gteTR[2] = 0

/* Load and store one matrix column. */
#define gte_ldsv(v) \
    gteIR.vx = (v)->vx; \
    gteIR.vy = (v)->vy; \
    gteIR.vz = (v)->vz

#define gte_ldclmv(r, c) \
    gteIR.vx = (r)->m[0][c]; \
    gteIR.vy = (r)->m[1][c]; \
    gteIR.vz = (r)->m[2][c]

#define gte_stclmv(r, c) \
    (r)->m[0][c] = gteIR.vx; \
    (r)->m[1][c] = gteIR.vy; \
    (r)->m[2][c] = gteIR.vz

/* The product of the matrix in the GTE and another one. It should read the columns 0, 1 and 2; that is a mistake of the
   original. */
#define mulMatrix(from, to) \
    gte_ldclmv(from, 0); \
    gte_rtir(); \
    gte_stclmv(to, 0); \
    gte_ldclmv(from, 2); \
    gte_rtir(); \
    gte_stclmv(to, 1); \
    gte_ldclmv(from, 4); \
    gte_rtir(); \
    gte_stclmv(to, 2)

/* The software GTE is read in this order after gte_rtpt everywhere; the depths go into the low halves of longs. */
#define gte_stsxy3(r0, r1, r2) \
    (r0)->vx = gteSXY2.vx; \
    (r0)->vy = gteSXY2.vy; \
    (r1)->vx = gteSXY1.vx; \
    (r1)->vy = gteSXY1.vy; \
    (r2)->vx = gteSXY0.vx; \
    (r2)->vy = gteSXY0.vy

#define gte_stsz3(r0, r1, r2) \
    *(short *)(r0) = gteSZ1; \
    *(short *)(r1) = gteSZ2; \
    *(short *)(r2) = gteSZ3

void gteReset(void);
void gte_rtps(void);
void gte_rtpt(void);
void gte_rtir(void);
void gte_rtirtr(void);
void gte_llir(void);
void gte_dpcs(void);
void gte_dpct(void);
void gte_sqr0(void);
void gte_nclip(void);
void gte_avsz3(void);
void gte_op0(void);

#endif
