// Effect.cpp - CArcturusEffect and CEffectPrimitive, the numbered battle
// and field effects.
//
// An effect object runs one
// worker per id (Update), and the workers build the primitives that draw.
//
// Data: the item names and the parameter tables A, B and C,
// then the string literals.

#include "Common.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "Effect.h"
#include "ArcturusFrame.h"
#include "3dContext.h"
#include "3dView.h"
#include "TgaTexture.h"
#include "Ground.h"
#include "ResMgr.h"
#include "ActRes.h"
#include "Sprite.h"
#include "Math3d.h"
#include "RC.h"
#include "Wave.h"
#include "App.h"

// The rhw of the 2D effect sprites, right after RC.h's
// constants.
const float SPRITE_RHW = 0.1f;

// The item effect names (ids 0-101), 0x18 bytes each.
char g_itemEffectNames[110][0x18] = {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    "\xc3\xd6\xb7\xe7\xc5\xba", "\xc8\xc6\xc1\xa6\xbf\xac\xbe\xee", "\xbc\xf6\xb9\xda", "\xb0\xa8", "\xb7\xb9\xb8\xf3", "\xb7\xb9\xb8\xf0\xb3\xd7\xc0\xcc\xb5\xe5",
    "\xb8\xe1\xb7\xd0", "\xb9\xd9\xb3\xaa\xb3\xaa", "\xbb\xe7\xb0\xfa", "\xbb\xa7", "\xbd\xb4\xba\xf1\xc4\xab\xc0\xc7\xbf\xad\xb8\xc5", "\xc3\xbc\xb8\xae",
    "\xb9\xe8", "\xb1\xd7\xb7\xb9\xc0\xcc\xc7\xc1\xc8\xc4\xb8\xa3\xc3\xf7", "\xbe\xe7\xb4\xd9\xb7\xa1", "\xb8\xc1\xb0\xed", "\xc6\xc4\xc0\xce\xbe\xd6\xc7\xc3", "\xba\xb9\xbc\xfe\xbe\xc6",
    "\xb5\xfe\xb1\xe2", "\xc5\xe4\xb8\xb6\xc5\xe4", "\xc6\xf7\xb5\xb5", "\xbf\xc0\xb7\xbb\xc1\xf6", "\xb6\xa5\xc4\xe1", "\xc4\xa1\xc1\xee",
    "\xb0\xed\xbf\xec\xb4\xd9\xc4\xa1\xc1\xee", "\xc4\xab\xb8\xc1\xba\xa3\xb8\xa3", "\xc6\xc4\xb8\xb6\xbb\xea\xc4\xa1\xc1\xee", "\xb0\xc7\xc6\xf7\xb5\xb5", "\xb0\xf9\xb0\xa8", "\xb8\xb6\xb8\xa3\xb8\xe1\xb7\xce",
    "\xb9\xd9\xc4\xed\xbd\xba", "\xc8\xab\xc2\xf7", "\xb3\xec\xc2\xf7", "\xb5\xfe\xb1\xe2\xc2\xb4", "\xb8\xb6\xb8\xd6\xb7\xb9\xc0\xcc\xb5\xe5", "\xc3\xca\xc4\xda\xb7\xbf",
    "\xb0\xa8\xc0\xda\xb1\xf8", "\xb7\xb9\xc0\xcc\xbc\xc7", "\xbb\xf7\xb5\xe5\xc0\xa7\xc4\xa1", "\xc4\xbc\xb6\xf3\xb8\xe1", "\xb0\xc7\xbb\xa7", "\xb4\xba\xb6\xf5\xbd\xba",
    "\xc1\xf8\xc5\xeb\xc1\xa6", "\xc4\xae\xb7\xe7\xbe\xc6", "\xbc\xd2\xc1\xd6", "\xb8\xc6\xc1\xd6", "\xc6\xf7\xb5\xb5\xc1\xd6", "\xb7\xb3",
    "\xc8\xa3\xb9\xda\xbe\xbe", "\xc7\xd8\xb9\xd9\xb6\xf3\xb1\xe2\xbe\xbe", "\xc4\xed\xc5\xb0", "\xc1\xa9\xb8\xae", "\xbe\xd6\xc7\xc3\xc6\xc4\xc0\xcc", "\xc4\xa1\xc1\xee\xb8\xd3\xc7\xc9",
    "\xc3\xca\xc4\xda\xc4\xa8\xc4\xed\xc5\xb0", "\xbb\xfe\xba\xea\xb7\xb9", "\xbe\xc6\xc7\xc1\xb8\xae\xb2\xb2\xb4\xc0", "\xbf\xb3", "\xba\xd8\xbe\xee\xbb\xa7", "\xb8\xb7\xb4\xeb\xbb\xe7\xc5\xc1",
    "\xb9\xf6\xbc\xb8", "\xb9\xab", "\xc4\xc9\xc0\xcc\xc1\xd8\xc8\xc4\xb6\xf3\xc0\xcc\xb5\xe5", "\xb7\xce\xbd\xba\xc6\xae\xc4\xa1\xc5\xb2", "\xb5\xb9\xb8\xe6\xc0\xcc", "\xbe\xc6\xc5\xa9\xb8\xae\xbd\xba",
    "\xc3\xe0\xc1\xa6\xbf\xeb\xc6\xf8\xc1\xd7", "\xba\xce\xb8\xde\xb6\xfb", "\xb4\xd9\xc6\xae", "\xbf\xec\xc4\xa1\xb3\xd7", "\xc7\xc1\xb6\xf5\xbd\xc3\xbd\xba\xc4\xab", "\xc3\xad\xc5\xa9\xb6\xf7",
    "\xbc\xf6\xb8\xae\xb0\xcb", "\xc7\xe6\xb9\xee", "\xc5\xb0\xb6\xf3\xbc\xf6", "\xb8\xf9\xbf\xd5\xb0\xa1", "\xba\xbc\xb6\xf3\xbd\xba", "\xc3\xb6\xb1\xb8",
    "\xbc\xba\xbc\xf6", "\xb8\xf1\xc5\xb9", "\xc8\xad\xbf\xb0\xba\xb4", "\xc3\xd6\xb7\xe7\xc5\xba", "\xb5\xb6\xb9\xf6\xbc\xb8", "\xb8\xf9\xb1\xe2\xc0\xaf",
    "\xbd\xca\xc0\xda\xbc\xae", "\xb8\xe0\xb5\xf9\xc5\xf8", "\xb8\xae\xc6\xe4\xbe\xee\xc5\xb0\xc6\xae", "54\xc8\xa3\xc7\xd8\xb5\xb6\xc1\xa6", "\xb6\xa5\xc0\xc7\xba\xf1\xbe\xe0", "\xb9\xb0\xc0\xc7\xba\xf1\xbe\xe0",
    "\xb9\xd9\xb6\xf7\xc0\xc7\xba\xf1\xbe\xe0", "\xba\xd2\xc0\xc7\xba\xf1\xbe\xe0", "\xbf\xa4\xb7\xb9\xb8\xe0\xc5\xbb\xc3\xad\xc0\xfa", "\xc7\xef\xb8\xae\xbf\xc0\xc6\xae\xb7\xce\xc7\xc1", "\xc8\xfb\xc0\xc7\xbe\xbe\xbe\xd1", "\xb6\xf3\xba\xa5\xb4\xf5",
    "\xb8\xae\xb9\xd9\xc0\xcc\xba\xea\xbd\xba\xc5\xe6", "\xb8\xf0\xb7\xa1\xbd\xc3\xb0\xe8", "\xba\xf1\xc1\xb6\xbe\xee", "\xbc\xb6\xbc\xd2", "\xbc\xbc\xc0\xcc\xc1\xf6", "\xbf\xa1\xb8\xaf\xbc\xad",
#else
    "collok", "salmonlt", "subk", "gg", "lemo", "lemonadeee",
    "meln", "banana", "saga", "bb", "subikanoreme", "chry",
    "sh", "gureiipufurutz", "yndare", "mngo", "pineappl", "peach_",
    "dalg", "tomato", "podo", "orange", "pnut", "chez",
    "godacheese", "kmangber", "pamasachez", "gnpodo", "kokm", "marumero",
    "bakuss", "redt", "nokt", "dalgzm", "mamareiide", "chocol",
    "potetc", "ration", "sandwich", "carame", "gunb", "newran",
    "atpain", "kaluah", "soju", "beer", "podoju", "ru",
    "hobakc", "sunflowers", "cuki", "jely", "applepie", "chezmopn",
    "chococcuki", "sabure", "aafurikenu", "yt", "boonge", "candstik",
    "mush", "mu", "kaizun___fried", "lostchikin", "astone", "aakuriss",
    "bombofchuk", "bumrng", "dart", "wochne", "fraansiska", "chakra",
    "sriken", "hurl", "kirasu", "mongga", "bolass", "chul",
    "hlwt", "mokt", "moltve", "collok", "dokbus", "monggy",
    "crosst", "mendtl", "repair_kit", "54nutralpo", "biyaeath", "watrbiyk",
    "kajenobiyk", "firebiyk", "elementalcha", "heliorttlope", "seed_pow", "lavend",
    "revive_stone", "moresige", "bijoee", "su_m", "_sage_", "elixir",
#endif
};

// Ids 2000-2009, monster sprites (the path is used as is).
CEffectParam g_effectTableA[10] = {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc6\xe4\xc0\xce\xb7\xce\xc0\xcc\xb5\xe5_\xb7\xb9\xc0\xcc\xc1\xae", 1000, 1.25f, 10, 20.0f },   // 2000
    { "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xb8\xae\xc4\xa1_\xc6\xaf\xbc\xf6" "2", 1000, 0.8f, 1, 20.0f },   // 2001
    { "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc7\xe6\xc5\xa9_\xc6\xaf\xbc\xf6" "2", 60, 1.0f, 1, 20.0f },   // 2002
    { "\xb8\xf3\xbd\xba\xc5\xcd\\\xc0\xce\xb0\xa3\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xba\xa3\xc0\xcf\xb4\xed\xbc\xad_\xc6\xaf\xbc\xf6" "2", 1000, 0.8f, 1, 20.0f },   // 2003
    { "\xb8\xf3\xbd\xba\xc5\xcd\\\xb1\xab\xb9\xb0\xc7\xfc\\\xc0\xfc\xc5\xf5\\\xc0\xcf\xb7\xba\xc6\xae\xb8\xaf\xbe\xc6\xb8\xd3_\xb7\xb9\xc0\xcc\xc1\xae", 1000, 1.25f, 10, 20.0f },   // 2004
#else
    { "monstr\\unwtbr\\jutu\\pain_roide_reiijw", 1000, 1.25f, 10, 20.0f },   // 2000
    { "monstr\\unwtbr\\jutu\\lich_spsu2", 1000, 0.8f, 1, 20.0f },   // 2001
    { "monstr\\unwtbr\\jutu\\hulk_spsu2", 60, 1.0f, 1, 20.0f },   // 2002
    { "monstr\\ingnbr\\jutu\\veildanc_spsu2", 1000, 0.8f, 1, 20.0f },   // 2003
    { "monstr\\unwtbr\\jutu\\electriarmor_reiijw", 1000, 1.25f, 10, 20.0f },   // 2004
#endif
    { "", 0, 0.0f, 0, 0.0f },   // 2005
    { "", 0, 0.0f, 0, 0.0f },   // 2006
    { "", 0, 0.0f, 0, 0.0f },   // 2007
    { "", 0, 0.0f, 0, 0.0f },   // 2008
    { "", 0, 0.0f, 0, 0.0f },   // 2009
};

// Ids 202-301.
CEffectParam g_effectTableB[100] = {
    { "", 100, 0.0f, 0, 0.0f },   // 202
    { "", 100, 0.0f, 0, 0.0f },   // 203
    { "", 100, 0.0f, 0, 0.0f },   // 204
    { "", 100, 0.0f, 0, 0.0f },   // 205
    { "", 100, 0.0f, 0, 0.0f },   // 206
    { "", 0, 0.0f, 0, 0.0f },   // 207
    { "", 0, 0.0f, 0, 0.0f },   // 208
    { "", 0, 0.0f, 0, 0.0f },   // 209
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xc1\xa2\xbd\xc3-\xc3\xca\xb7\xcf.tga", 70, 0.0f, 0, 0.0f },   // 210
#else
    { "jpsi-cork.tga", 70, 0.0f, 0, 0.0f },   // 210
#endif
    { "", 200, 0.0f, 0, 0.0f },   // 211
    { "", 200, 0.0f, 0, 0.0f },   // 212
    { "", 100, 0.0f, 0, 0.0f },   // 213
    { "", 100, 0.0f, 0, 0.0f },   // 214
    { "", 1000, 0.0f, 0, 0.0f },   // 215
    { "", 150, 2.5f, 0, 0.0f },   // 216
    { "", 1000, 0.0f, 0, 0.0f },   // 217
    { "", 1000, 0.0f, 0, 0.0f },   // 218
    { "", 1000, 0.0f, 0, 0.0f },   // 219
    { "", 1000, 0.0f, 0, 0.0f },   // 220
    { "", 0, 0.0f, 0, 0.0f },   // 221
    { "Ef_Clay", 1000, 1.0f, 0, 20.0f },   // 222
    { "", 250, 0.0f, 0, 0.0f },   // 223
    { "", 200, 0.0f, 0, 20.0f },   // 224
    { "", 200, 0.0f, 0, 20.0f },   // 225
    { "", 200, 0.0f, 0, 0.0f },   // 226
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xc1\xa2\xbd\xc3-\xbb\xa1\xb0\xad.tga", 70, 0.0f, 0, 0.0f },   // 227
#else
    { "jpsi-red_.tga", 70, 0.0f, 0, 0.0f },   // 227
#endif
    { "", 200, 0.0f, 0, 0.0f },   // 228
    { "", 200, 0.0f, 0, 0.0f },   // 229
    { "Ef_FireBall", 1000, 1.9f, 0, 20.0f },   // 230
    { "", 1000, 0.0f, 0, 0.0f },   // 231
    { "", 20, 0.0f, 0, 0.0f },   // 232
    { "", 150, 0.0f, 0, 0.0f },   // 233
    { "Ef_FireBat", 500, 2.0f, 0, 20.0f },   // 234
    { "Ef_Phoenix", 500, 3.5f, 0, 5.0f },   // 235
    { "", 0, 0.0f, 0, 0.0f },   // 236
    { "Ef_Dragon", 500, 6.0f, 0, 5.0f },   // 237
    { "", 0, 0.0f, 0, 0.0f },   // 238
    { "", 500, 0.0f, 0, 0.0f },   // 239
    { "", 0, 0.0f, 0, 0.0f },   // 240
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xc1\xa2\xbd\xc3-\xc6\xc4\xb6\xfb.tga", 70, 0.0f, 0, 0.0f },   // 241
#else
    { "jpsi-para.tga", 70, 0.0f, 0, 0.0f },   // 241
#endif
    { "", 300, 0.0f, 0, 0.0f },   // 242
    { "", 300, 0.0f, 0, 0.0f },   // 243
    { "", 300, 0.0f, 0, 0.0f },   // 244
    { "", 200, 0.0f, 0, 0.0f },   // 245
    { "", 200, 0.0f, 0, 0.0f },   // 246
    { "", 200, 0.0f, 0, 0.0f },   // 247
    { "", 200, 0.0f, 0, 0.0f },   // 248
    { "", 200, 0.0f, 0, 0.0f },   // 249
    { "", 500, 0.0f, 0, 0.0f },   // 250
    { "", 500, 0.0f, 0, 0.0f },   // 251
    { "", 0, 0.0f, 0, 0.0f },   // 252
    { "", 150, 0.0f, 0, 0.0f },   // 253
    { "", 150, 0.0f, 0, 0.0f },   // 254
    { "", 200, 0.0f, 0, 0.0f },   // 255
    { "", 200, 0.0f, 0, 0.0f },   // 256
    { "", 200, 0.0f, 0, 0.0f },   // 257
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xc1\xa2\xbd\xc3-\xb3\xeb\xb6\xfb.tga", 70, 0.0f, 0, 0.0f },   // 258
#else
    { "jpsi-yell.tga", 70, 0.0f, 0, 0.0f },   // 258
#endif
    { "", 200, 0.0f, 0, 0.0f },   // 259
    { "", 300, 0.0f, 0, 0.0f },   // 260
    { "", 300, 0.0f, 0, 0.0f },   // 261
    { "", 200, 1.0f, 0, 0.0f },   // 262
    { "", 200, 0.0f, 0, 0.0f },   // 263
    { "", 70, 0.0f, 0, 0.0f },   // 264
    { "", 0, 0.0f, 0, 0.0f },   // 265
    { "", 200, 0.0f, 0, 0.0f },   // 266
    { "Ef_WaterBall", 500, 1.0f, 0, 20.0f },   // 267
    { "", 500, 0.0f, 0, 0.0f },   // 268
    { "", 500, 0.0f, 0, 0.0f },   // 269
    { "", 500, 0.0f, 0, 0.0f },   // 270
    { "", 0, 0.0f, 0, 0.0f },   // 271
    { "", 0, 0.0f, 0, 0.0f },   // 272
    { "", 0, 0.0f, 0, 0.0f },   // 273
    { "", 0, 0.0f, 0, 0.0f },   // 274
    { "", 0, 0.0f, 0, 0.0f },   // 275
    { "", 0, 0.0f, 0, 0.0f },   // 276
    { "", 0, 0.0f, 0, 0.0f },   // 277
    { "", 0, 0.0f, 0, 0.0f },   // 278
    { "", 0, 0.0f, 0, 0.0f },   // 279
    { "", 0, 0.0f, 0, 0.0f },   // 280
    { "", 0, 0.0f, 0, 0.0f },   // 281
    { "", 0, 0.0f, 0, 0.0f },   // 282
    { "", 0, 0.0f, 0, 0.0f },   // 283
    { "", 0, 0.0f, 0, 0.0f },   // 284
    { "", 0, 0.0f, 0, 0.0f },   // 285
    { "", 0, 0.0f, 0, 0.0f },   // 286
    { "", 0, 0.0f, 0, 0.0f },   // 287
    { "", 0, 0.0f, 0, 0.0f },   // 288
    { "", 0, 0.0f, 0, 0.0f },   // 289
    { "", 0, 0.0f, 0, 0.0f },   // 290
    { "", 0, 0.0f, 0, 0.0f },   // 291
    { "", 0, 0.0f, 0, 0.0f },   // 292
    { "", 0, 0.0f, 0, 0.0f },   // 293
    { "", 0, 0.0f, 0, 0.0f },   // 294
    { "", 0, 0.0f, 0, 0.0f },   // 295
    { "", 0, 0.0f, 0, 0.0f },   // 296
    { "", 0, 0.0f, 0, 0.0f },   // 297
    { "", 0, 0.0f, 0, 0.0f },   // 298
    { "", 0, 0.0f, 0, 0.0f },   // 299
    { "", 0, 0.0f, 0, 0.0f },   // 300
    { "", 0, 0.0f, 0, 0.0f },   // 301
};

// Ids 1000-1099.
CEffectParam g_effectTableC[100] = {
    { "", 200, 0.0f, 0, 0.0f },   // 1000
    { "", 250, 0.0f, 0, 0.0f },   // 1001
    { "", 250, 0.0f, 0, 0.0f },   // 1002
    { "DragonHead", 500, 1.0f, 1, 5.0f },   // 1003
    { "DragonBody", 500, 0.8f, 1, 5.0f },   // 1004
    { "DragonHead", 1000, 2.0f, 1, 5.0f },   // 1005
    { "DragonBody", 1000, 1.8f, 1, 5.0f },   // 1006
    { "Ef_Particle3", 200, 1.0f, 1, 0.0f },   // 1007
    { "Ef_Particle2", 200, 1.0f, 1, 0.0f },   // 1008
    { "", 100, 0.0f, 0, 0.0f },   // 1009
    { "", 100, 0.0f, 0, 0.0f },   // 1010
    { "", 50, 0.0f, 0, 0.0f },   // 1011
    { "", 120, 0.0f, 0, 0.0f },   // 1012
    { "", 1000, 0.0f, 0, 0.0f },   // 1013
    { "", 1000, 0.0f, 0, 0.0f },   // 1014
    { "", 1000, 0.0f, 0, 0.0f },   // 1015
    { "", 1000, 0.0f, 0, 0.0f },   // 1016
    { "", 50, 0.0f, 0, 0.0f },   // 1017
    { "Ef_Fire1", 100, 0.0f, 0, 0.0f },   // 1018
    { "Ef_Raiden1", 100, 0.0f, 0, 0.0f },   // 1019
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xb8\xd5\xc1\xf6", 100, 0.0f, 0, 0.0f },   // 1020
    { "\xbd\xba\xc5\xe9\xbf\xf6\xc4\xa1", 60, 2.0f, 1, 30.0f },   // 1021
    { "\xbd\xba\xc5\xcf\xbb\xf3\xc5\xc2", 80, 2.0f, 1, 30.0f },   // 1022
#else
    { "mmji", 100, 0.0f, 0, 0.0f },   // 1020
    { "stopwtch", 60, 2.0f, 1, 30.0f },   // 1021
    { "sstunned", 80, 2.0f, 1, 30.0f },   // 1022
#endif
    { "Ef_Dust1", 80, 1.0f, 1, 0.0f },   // 1023
    { "Ef_SevenStar", 60, 0.8f, 1, 30.0f },   // 1024
    { "", 100, 0.0f, 0, 0.0f },   // 1025
    { "Ef_Spell1", 45, 0.0f, 3, 0.0f },   // 1026
    { "Ef_Spell2", 45, 0.0f, 3, 0.0f },   // 1027
    { "Ef_Spell3", 45, 0.0f, 3, 0.0f },   // 1028
    { "Ef_Spell4", 45, 0.0f, 3, 0.0f },   // 1029
    { "Ef_Spell5", 45, 0.0f, 5, 0.0f },   // 1030
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xb3\xaa\xc0\xcc\xc6\xae\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1031
    { "\xb6\xf3\xbf\xee\xb5\xe5\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1032
    { "\xb6\xf3\xc1\xf6\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1033
    { "\xb7\xa3\xc5\xcf\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1034
    { "\xb7\xb9\xb4\xf5\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1035
    { "\xb9\xab\xc1\xa6\xc0\xc7\xb9\xe6\xc6\xd0", 50, 0.0f, 0, 0.0f },   // 1036
    { "\xb9\xf6\xc5\xac\xb7\xaf", 50, 0.0f, 0, 0.0f },   // 1037
    { "\xbb\xfe\xb8\xd5\xc0\xc7\xb9\xe6\xc6\xd0", 50, 0.0f, 0, 0.0f },   // 1038
    { "\xbc\xd2\xb5\xe5\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1039
    { "\xbd\xba\xc5\xa5\xc5\xd2", 50, 0.0f, 0, 0.0f },   // 1040
    { "\xbe\xc6\xc0\xcc\xb1\xe2\xbd\xba", 50, 0.0f, 0, 0.0f },   // 1041
    { "\xbe\xc6\xc0\xcc\xbe\xf0\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1042
    { "\xbf\xc0\xb4\xf5\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1043
    { "\xbf\xec\xb5\xe7\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1044
    { "\xc4\xab\xbf\xc0\xbd\xba\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1045
    { "\xc4\xab\xc0\xcc\xc6\xae\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1046
    { "\xc5\xb8\xbf\xf6\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1047
    { "\xc6\xe7\xc5\xb8\xbd\xaf\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1048
    { "\xc6\xf7\xc0\xcc\xc1\xf0\xb0\xa1\xb5\xe5", 50, 0.0f, 0, 0.0f },   // 1049
    { "\xc6\xf8\xb5\xbf\xc1\xf8\xbe\xd0\xbf\xeb\xb9\xe6\xc6\xd0", 50, 0.0f, 0, 0.0f },   // 1050
    { "\xc7\xcf\xc7\xc3\xb7\xd0", 50, 0.0f, 0, 0.0f },   // 1051
    { "\xc7\xd5\xc6\xc7", 50, 0.0f, 0, 0.0f },   // 1052
#else
    { "knightshld", 50, 0.0f, 0, 0.0f },   // 1031
    { "roundshild", 50, 0.0f, 0, 0.0f },   // 1032
    { "largshld", 50, 0.0f, 0, 0.0f },   // 1033
    { "ratnshld", 50, 0.0f, 0, 0.0f },   // 1034
    { "letrshld", 50, 0.0f, 0, 0.0f },   // 1035
    { "mujenoshld", 50, 0.0f, 0, 0.0f },   // 1036
    { "bucker", 50, 0.0f, 0, 0.0f },   // 1037
    { "shamnoshld", 50, 0.0f, 0, 0.0f },   // 1038
    { "swrdshld", 50, 0.0f, 0, 0.0f },   // 1039
    { "scutum", 50, 0.0f, 0, 0.0f },   // 1040
    { "ae_g_i_s", 50, 0.0f, 0, 0.0f },   // 1041
    { "_iron_shld", 50, 0.0f, 0, 0.0f },   // 1042
    { "odershld", 50, 0.0f, 0, 0.0f },   // 1043
    { "woodshld", 50, 0.0f, 0, 0.0f },   // 1044
    { "chaos_shld", 50, 0.0f, 0, 0.0f },   // 1045
    { "kaite_shld", 50, 0.0f, 0, 0.0f },   // 1046
    { "twershld", 50, 0.0f, 0, 0.0f },   // 1047
    { "feltshld", 50, 0.0f, 0, 0.0f },   // 1048
    { "poisongard", 50, 0.0f, 0, 0.0f },   // 1049
    { "btlpolicesshld", 50, 0.0f, 0, 0.0f },   // 1050
    { "hafron", 50, 0.0f, 0, 0.0f },   // 1051
    { "happ", 50, 0.0f, 0, 0.0f },   // 1052
#endif
    { "Ef_Spear", 100, 1.0f, 5, 20.0f },   // 1053
    { "", 20, 0.0f, 0, 0.0f },   // 1054
    { "", 20, 0.0f, 0, 0.0f },   // 1055
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
    { "\xb0\xa2\xb1\xc3", 1000, 1.0f, 5, 10.0f },   // 1056
    { "\xb0\xad\xb3\xeb", 1000, 1.0f, 5, 10.0f },   // 1057
    { "\xb0\xed\xb8\xae\xc5\xe4\xbd\xba", 1000, 1.0f, 5, 10.0f },   // 1058
    { "\xb1\xd7\xb7\xb9\xc0\xcc\xc6\xae\xba\xb8\xbf\xec", 1000, 1.0f, 5, 10.0f },   // 1059
    { "\xb4\xeb\xbf\xec\xc0\xfc", 1000, 1.0f, 5, 10.0f },   // 1060
    { "\xb7\xd5\xba\xb8\xbf\xec", 1000, 1.0f, 5, 10.0f },   // 1061
    { "\xb7\xe7\xb5\xe5\xb6\xf3\xc0\xc7\xc8\xb0", 1000, 1.0f, 5, 10.0f },   // 1062
    { "\xba\xbc\xb7\xce\xb1\xd7\xb4\xd9", 1000, 1.0f, 5, 10.0f },   // 1063
    { "\xbb\xe7\xc1\xf6\xc5\xb8", 1000, 1.0f, 5, 10.0f },   // 1064
    { "\xbc\xf4\xba\xb8\xbf\xec", 1000, 1.0f, 5, 10.0f },   // 1065
    { "\xc0\xaf\xbf\xb1\xc0\xfc", 1000, 1.0f, 5, 10.0f },   // 1066
    { "\xc4\xc4\xc6\xf7\xc1\xf6\xc6\xae\xba\xb8\xbf\xec", 1000, 1.0f, 5, 10.0f },   // 1067
    { "\xc5\xa9\xb7\xb9\xbc\xbe\xc6\xae", 1000, 1.0f, 5, 10.0f },   // 1068
#else
    { "kaku", 1000, 1.0f, 5, 10.0f },   // 1056
    { "kano", 1000, 1.0f, 5, 10.0f },   // 1057
    { "goritoss", 1000, 1.0f, 5, 10.0f },   // 1058
    { "great____bow", 1000, 1.0f, 5, 10.0f },   // 1059
    { "daewoo", 1000, 1.0f, 5, 10.0f },   // 1060
    { "longbo", 1000, 1.0f, 5, 10.0f },   // 1061
    { "ludras_bow", 1000, 1.0f, 5, 10.0f },   // 1062
    { "boroguda", 1000, 1.0f, 5, 10.0f },   // 1063
    { "sajita", 1000, 1.0f, 5, 10.0f },   // 1064
    { "shtbow", 1000, 1.0f, 5, 10.0f },   // 1065
    { "yuyupj", 1000, 1.0f, 5, 10.0f },   // 1066
    { "compozit_bow", 1000, 1.0f, 5, 10.0f },   // 1067
    { "kuresent", 1000, 1.0f, 5, 10.0f },   // 1068
#endif
    { "Ef_Phoenix", 10, 3.5f, 1, 5.0f },   // 1069
    { "DragonHead", 10, 1.0f, 1, 5.0f },   // 1070
    { "DragonBody", 10, 0.8f, 1, 5.0f },   // 1071
    { "DragonHead", 10, 2.0f, 1, 5.0f },   // 1072
    { "DragonBody", 10, 1.8f, 1, 5.0f },   // 1073
    { "", 0, 0.0f, 0, 0.0f },   // 1074
    { "", 0, 0.0f, 0, 0.0f },   // 1075
    { "", 0, 0.0f, 0, 0.0f },   // 1076
    { "", 0, 0.0f, 0, 0.0f },   // 1077
    { "", 0, 0.0f, 0, 0.0f },   // 1078
    { "", 0, 0.0f, 0, 0.0f },   // 1079
    { "", 0, 0.0f, 0, 0.0f },   // 1080
    { "", 0, 0.0f, 0, 0.0f },   // 1081
    { "", 0, 0.0f, 0, 0.0f },   // 1082
    { "", 0, 0.0f, 0, 0.0f },   // 1083
    { "", 0, 0.0f, 0, 0.0f },   // 1084
    { "", 0, 0.0f, 0, 0.0f },   // 1085
    { "", 0, 0.0f, 0, 0.0f },   // 1086
    { "", 0, 0.0f, 0, 0.0f },   // 1087
    { "", 0, 0.0f, 0, 0.0f },   // 1088
    { "", 0, 0.0f, 0, 0.0f },   // 1089
    { "", 0, 0.0f, 0, 0.0f },   // 1090
    { "", 0, 0.0f, 0, 0.0f },   // 1091
    { "", 0, 0.0f, 0, 0.0f },   // 1092
    { "", 0, 0.0f, 0, 0.0f },   // 1093
    { "", 0, 0.0f, 0, 0.0f },   // 1094
    { "", 0, 0.0f, 0, 0.0f },   // 1095
    { "", 0, 0.0f, 0, 0.0f },   // 1096
    { "", 0, 0.0f, 0, 0.0f },   // 1097
    { "", 0, 0.0f, 0, 0.0f },   // 1098
    { "", 0, 0.0f, 0, 0.0f },   // 1099
};

CArcturusEffect::CArcturusEffect()
{
    m_owner = 0;
    m_id = 0;
    m_flags = 3;
    m_tick = 0;
    m_count = 0;
    m_190 = 0;
    m_followFacing = false;
    m_shake = 0;
    m_scale = 1.0f;
    m_lifetime = 1000;
    m_targetPos.Set(0, 0, 0);
    m_relPos.Set(0, 0, 0);
    m_red = 255;
    m_green = 255;
    m_blue = 255;
    for (int i = 0; i < 10; i++)
        m_marks[i] = -1;
}

// Tell the owner the effect is gone (0x2E, 0x273D) and every primitive
// that its parent is gone (0x273C).
CArcturusEffect::~CArcturusEffect()
{
    if (m_owner) {
        m_owner->Message(this, 0x2E, 0, 0, 0);
        m_owner->Message(this, 0x273D, 0, 0, 0);
    }
    if (m_prims.size()) {
        std::list<CEffectPrimitive*>::iterator it = m_prims.begin();
        while (it != m_prims.end()) {
            (*it)->Message(0, 0x273C, 0, 0, 0);
            it++;
        }
        m_prims.erase(m_prims.begin(), m_prims.end());
    }
}

float CArcturusEffect::SnapFacing(int angle)
{
    float half = 45.0f;
    angle /= 90;
    return angle * 90 + half;
}

// Slot 10, run after the owner moves: some ids keep the owner's screen
// position, and every id takes its world position.
void CArcturusEffect::Slot10()
{
    switch (m_id) {
    case 0xCD:
    case 0xE2:
    case 0xF2:
    case 0xF3:
    case 0xF4:
    case 0xFC:
    case 0x100:
    case 0x3F2:
    case 0x3F3:
        m_pos.x = (float)m_owner->m_screenX;
        m_pos.y = (float)m_owner->m_screenY;
        break;
    }
    m_point = m_owner->m_pos;
}

// Ids 0-101: the item's sprite, 15 units up.
void CArcturusEffect::ItemSprite()
{
    m_point = m_owner->m_pos;
    if (m_followFacing)
        m_facing = m_owner->m_rot.y;
    if (m_tick == 0) {
        CEffectPrimitive* prim1;
        char name[64];
        prim1 = AddPrimitive(5);
        prim1->m_130 = 1;
        prim1->m_lifetime = m_lifetime;
        if (m_followFacing) {
            prim1->m_flags |= 0x10;
            prim1->m_yaw = m_facing;
        }
        prim1->m_relPos.Set(0, -15.0f, 0);
        prim1->m_pos = m_point - prim1->m_relPos;
        prim1->m_size = 2.0f;
        memset(name, 0, sizeof(name));
        strcpy(name, "effect\\");
        strcat(name, g_itemEffectNames[m_id]);
        strcat(name, ".spr");
        prim1->m_sprName = name;
        memset(name, 0, sizeof(name));
        strcpy(name, "effect\\");
        strcat(name, g_itemEffectNames[m_id]);
        strcat(name, ".act");
        prim1->m_resName = name;
        prim1->StampCopies();
    }
}

// Ids 2000-2009: a monster sprite from table A, fading out at the end.
void CArcturusEffect::MonsterSprite()
{

    m_point = m_owner->m_pos;
    if (m_followFacing)
        m_facing = m_owner->m_rot.y;
    if (m_tick == 0) {
        CEffectPrimitive* prim1;
        char name[64];
        prim1 = AddPrimitive(5);
        prim1->m_130 = 1;
        prim1->m_lifetime = m_lifetime;
        prim1->m_fadeStart = (int)(prim1->m_lifetime - g_effectTableA[m_id - 2000].fade);
        if (m_followFacing) {
            prim1->m_flags = 0x10;
            prim1->m_yaw = m_facing;
        }
        prim1->m_pos = m_point;
        prim1->m_size = m_scale;
        prim1->m_alpha = 0;
        prim1->m_alphaStep = prim1->m_alphaMax / g_effectTableA[m_id - 2000].fade;
        memset(name, 0, sizeof(name));
        strcat(name, g_effectTableA[m_id - 2000].name);
        strcat(name, ".spr");
        prim1->m_sprName = name;
        memset(name, 0, sizeof(name));
        strcat(name, g_effectTableA[m_id - 2000].name);
        strcat(name, ".act");
        prim1->m_resName = name;
        prim1->m_copyCount = g_effectTableA[m_id - 2000].copies;
        prim1->StampCopies();
    }
}

// Ids 202-301 with a name in table B; 0xEB and 0xED pulse.
void CArcturusEffect::NamedSpriteB()
{
    m_point = m_owner->m_pos;
    if (m_followFacing)
        m_facing = m_owner->m_rot.y;
    if (m_tick == 0) {
        CEffectPrimitive* prim;
        char fname[128];
        prim = AddPrimitive(5);
        prim->m_130 = 1;
        if (m_followFacing) {
            prim->m_flags |= 0x10;
            prim->m_yaw = m_facing;
        }
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = (int)(prim->m_lifetime - g_effectTableB[m_id - 0xCA].fade);
        prim->m_pos = m_point;
        prim->m_size = m_scale;
        prim->m_alpha = 0;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_alphaStep = prim->m_alphaMax / g_effectTableB[m_id - 0xCA].fade;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableB[m_id - 0xCA].name);
        strcat(fname, ".spr");
        prim->m_sprName = fname;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableB[m_id - 0xCA].name);
        strcat(fname, ".act");
        prim->m_resName = fname;
        prim->StampCopies();
        if (m_id == 0xEB || m_id == 0xED)
            prim->m_pulse = 1;
    }
    if (m_tick % 40 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
    if (m_tick == m_lifetime - 1)
        m_owner->Message(this, 0x3D, 0, 0, 0);
}

// Ids 1000-1099 with a name in table C; flag 1 follows the owner, flag 2
// reports the end. 0x3EB-0x3EE pulse.
void CArcturusEffect::NamedSpriteC()
{
    if (m_flags & 1) {
        m_point = m_owner->m_pos;
        if (m_followFacing)
            m_facing = m_owner->m_rot.y;
    }
    if (m_tick == 0) {
        CEffectPrimitive* prim;
        char fname[128];
        prim = AddPrimitive(5);
        prim->m_130 = 1;
        if (m_followFacing) {
            prim->m_flags |= 0x10;
            prim->m_yaw = m_facing;
        }
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = (int)(prim->m_lifetime - g_effectTableC[m_id - 1000].fade);
        prim->m_relPos = m_relPos;
        prim->m_pos = m_point;
        prim->m_size = m_scale;
        prim->m_alpha = 0;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_alphaStep = prim->m_alphaMax / g_effectTableC[m_id - 1000].fade;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableC[m_id - 1000].name);
        strcat(fname, ".spr");
        prim->m_sprName = fname;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableC[m_id - 1000].name);
        strcat(fname, ".act");
        prim->m_resName = fname;
        prim->m_copyCount = g_effectTableC[m_id - 1000].copies;
        prim->StampCopies();
        if (m_id == 0x3EB || m_id == 0x3EC || m_id == 0x3ED || m_id == 0x3EE)
            prim->m_pulse = 1;
    }
    if (m_tick % 40 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
    if ((m_flags & 2) && m_tick == m_lifetime - 1)
        m_owner->Message(this, 0x3D, 0, 0, 0);
}

// 0xCA: a burst in front of the owner (kind 12 flash, a kind 11 ring and
// two showers of 30 particles).
void CArcturusEffect::Effect0CA()
{
    CVector v;
    CEffectPrimitive* prim;
    if (m_tick == 0) {
        int i;
        int facing = (int)SnapFacing((int)m_owner->m_rot.y);

        prim = AddPrimitive(12);
        prim->m_yaw = (float)facing;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_aim.RotateX(DegToRad(prim->m_pitch));
        v.Rotate(prim->m_aim, CVector(0, 1.5f, 0));
        prim->m_relPos = CVector(0, -10.0f, 0) - v;
        prim->m_lifetime = 16;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_speed = 0.75f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_farRadius = 15.0f;
        prim->m_nearRadius = 8.0f;
        prim->m_length = 5.0f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_para.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_yaw = (float)(facing + 140 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 310);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) + v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = (Rand(90) + 60) / 100.0f;
            prim->m_lifetime = Rand(29) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_size = (Rand(100) + 30) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }

        prim = AddPrimitive(11);
        prim->m_relPos.Set(0, -10.0f, 0);
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_radius = 5.0f;
        prim->m_size = 5.0f;
        prim->m_yaw = (float)facing;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_speed = 1.25f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_radiusStep = 0.65f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime);
        prim->m_fadeStart = 0;
        prim->StampCopies();
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xb3\xeb\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_yell.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(8);
            prim->m_yaw = (float)(facing - 40 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 130);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) - v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_lifetime = Rand(29) + 6;
            prim->m_speed = (Rand(90) + 60) / 100.0f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_vspeed = -(float)(Rand(90) + 30) / 100.0f;
            prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime * 2);
            prim->m_size = (Rand(100) + 30) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }
    }
}

// 0xCB: the larger 0xCA, 45 particles a shower, at the owner's position.
void CArcturusEffect::Effect0CB()
{
    CVector v;
    CEffectPrimitive* prim;
    if (m_tick == 0) {
        int i;
        m_point = m_owner->m_pos;
        int facing = (int)SnapFacing((int)m_owner->m_rot.y);

        prim = AddPrimitive(12);
        prim->m_yaw = (float)facing;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_aim.RotateX(DegToRad(prim->m_pitch));
        v.Rotate(prim->m_aim, CVector(0, 1.5f, 0));
        prim->m_relPos = CVector(0, -10.0f, 0) - v;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_speed = 0.75f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_farRadius = 16.0f;
        prim->m_nearRadius = 9.0f;
        prim->m_length = 6.0f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_para.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 45; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_yaw = (float)(facing + 140 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 310);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) + v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = (Rand(140) + 60) / 100.0f;
            prim->m_lifetime = Rand(34) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_size = (Rand(100) + 40) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }

        prim = AddPrimitive(11);
        prim->m_relPos.Set(0, -10.0f, 0);
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_radius = 6.0f;
        prim->m_size = 6.0f;
        prim->m_yaw = (float)facing;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_speed = 1.25f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_radiusStep = 0.65f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime);
        prim->m_fadeStart = 0;
        prim->StampCopies();
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xb3\xeb\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_yell.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 45; i++) {
            prim = AddPrimitive(8);
            prim->m_yaw = (float)(facing - 40 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 130);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) - v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = (Rand(140) + 60) / 100.0f;
            prim->m_lifetime = Rand(34) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_vspeed = -(float)(Rand(170) + 40) / 100.0f;
            prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime * 2);
            prim->m_size = (Rand(100) + 40) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }
    }
}

// 0xCC: the largest of the three bursts, with a third shower on the ground.
void CArcturusEffect::Effect0CC()
{
    CVector v;
    CEffectPrimitive* prim;
    if (m_tick == 0) {
        int i;
        int facing = (int)SnapFacing((int)m_owner->m_rot.y);

        prim = AddPrimitive(12);
        prim->m_yaw = (float)facing;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_aim.RotateX(DegToRad(prim->m_pitch));
        v.Rotate(prim->m_aim, CVector(0, 1.5f, 0));
        prim->m_relPos = CVector(0, -10.0f, 0) - v;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_speed = 0.75f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_farRadius = 17.0f;
        prim->m_nearRadius = 10.0f;
        prim->m_length = 7.0f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_para.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_yaw = (float)(facing + 140 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 310);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) + v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = (Rand(190) + 60) / 100.0f;
            prim->m_lifetime = Rand(39) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_size = (Rand(100) + 50) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }

        prim = AddPrimitive(11);
        prim->m_relPos.Set(0, -10.0f, 0);
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_radius = 7.0f;
        prim->m_size = 7.0f;
        prim->m_yaw = (float)facing;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_fadeStart = 0;
        prim->m_speed = 1.25f;
        prim->m_accel = -(prim->m_speed / prim->m_lifetime);
        prim->m_radiusStep = 0.65f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime);
        prim->StampCopies();
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xb3\xeb\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_yell.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(8);
            prim->m_yaw = (float)(facing - 40 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 130);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
            prim->m_relPos = CVector(0, -10.0f, 0) - v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = (Rand(190) + 60) / 100.0f;
            prim->m_lifetime = Rand(39) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_vspeed = -(float)(Rand(250) + 50) / 100.0f;
            prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime * 2);
            prim->m_size = (Rand(100) + 50) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }

        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(8);
            prim->m_yaw = (float)Rand(360);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            v.Rotate(prim->m_aim, CVector(0, 0, 2.5f));
            prim->m_relPos = CVector(0, 0, 0) + v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_lifetime = Rand(39) + 6;
            prim->m_speed = (Rand(90) + 50) / 100.0f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime);
            prim->m_vspeed = -((Rand(190) + 60) / 100.0f);
            prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime * 4.0f);
            prim->m_size = (Rand(100) + 30) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle2.spr";
            prim->m_resName = "effect\\Ef_Particle2.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }
    }
}


// 0xCD: a flash (kind 3) on frames 0 and 15 and, on frame 5, eight blue
// streaks (kind 1) two to a quarter turn and 60 particles.
void CArcturusEffect::Effect0CD()
{
    float half2;
    float minWidth0;
    int i;
    CEffectPrimitive* prim;

    if (m_tick == 0 || m_tick == 15) {
        prim = AddPrimitive(3);
        prim->m_lifetime = 16;
        prim->m_radius = 25.0f;
        prim->m_segStep = 10.0f;
        prim->m_size = 20.0f;
        prim->m_radiusStep = 3.5f;
        prim->m_sizeStep = -(prim->m_size / prim->m_lifetime) / 1.5f;
        prim->m_red = 255;
        prim->m_green = 255;
        prim->m_blue = 128;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick == 5) {
        for (i = 0; i <= 270; i += 90) {
            prim = AddPrimitive(1);
            prim->m_lifetime = Rand(5) + 10;
            prim->m_yaw = (float)(i + 25 + Rand(40));
            prim->m_rot.y = prim->m_yaw;
            // Compound += / -=: RotP's Processor Pack compiler then loads the left
            // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
            // same code for this and for the x = x + ... form.
            prim->m_pos.x += sin(DegToRad(prim->m_yaw)) * 40.0;
            prim->m_pos.y -= cos(DegToRad(prim->m_yaw)) * 40.0;
            prim->m_width = 0;
            prim->m_length = (float)(Rand(15) + 35);
            minWidth0 = (half2 = prim->m_length / 2) / 1.4f;
            prim->m_marks[0] = prim->m_lifetime / 2;
            prim->m_widthStep = (Rand((int)(half2 - minWidth0)) + minWidth0) / prim->m_marks[0];
            prim->m_speed = (float)(Rand(5) + 15);
            prim->m_lengthStep = (float)(Rand(4) + 10);
            prim->m_red = 0x20;
            prim->m_green = 0xB0;
            prim->m_blue = 0xE8;
            prim->m_textures = new CTexture*[prim->m_texCount];
            prim->m_textures[0] = g_tgaTextures.Get("Blank.tga");
            prim->LockTextures();

            prim = AddPrimitive(1);
            prim->m_lifetime = Rand(5) + 10;
            prim->m_yaw = (float)(i - 20 + Rand(40));
            prim->m_rot.y = prim->m_yaw;
            // Compound += / -=: RotP's Processor Pack compiler then loads the left
            // value after sin/cos (no qword temp); SP5 (DVD) and RTM (China) emit the
            // same code for this and for the x = x + ... form.
            prim->m_pos.x += sin(DegToRad(prim->m_yaw)) * 40.0;
            prim->m_pos.y -= cos(DegToRad(prim->m_yaw)) * 40.0;
            prim->m_width = 0;
            prim->m_length = (float)(Rand(5) + 10);
            minWidth0 = (half2 = prim->m_length / 2) / 1.4f;
            prim->m_marks[0] = prim->m_lifetime / 2;
            prim->m_widthStep = (Rand((int)(half2 - minWidth0)) + minWidth0) / prim->m_marks[0];
            prim->m_speed = (float)(Rand(5) + 10);
            prim->m_lengthStep = (float)(Rand(4) + 5);
            prim->m_red = 0x20;
            prim->m_green = 0xB0;
            prim->m_blue = 0xE8;
            prim->m_textures = new CTexture*[prim->m_texCount];
            prim->m_textures[0] = g_tgaTextures.Get("Blank.tga");
            prim->LockTextures();
        }
        for (i = 0; i < 60; i++) {
            prim = AddPrimitive(0);
            prim->m_lifetime = Rand(40) + 20;
            prim->m_yaw = (float)Rand(360);
            prim->m_size = (Rand(100) + 30) / 100.0f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_speed = (float)(Rand(3) + 2);
            prim->m_accel = -(prim->m_speed / prim->m_lifetime);
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
        }
    }
}

// 0xCE: a ring (kind 11) behind the owner and 45 particles thrown back.
void CArcturusEffect::Effect0CE()
{
    CVector v;
    CEffectPrimitive* prim;
    if (m_tick == 0) {
        int i;
        int facing = (int)SnapFacing((int)m_owner->m_rot.y);

        prim = AddPrimitive(11);
        prim->m_relPos.Set(0, -10.0f, 0);
        prim->m_radius = 3.0f;
        prim->m_size = 5.0f;
        prim->m_yaw = (float)(facing + 180);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        v.Rotate(prim->m_aim, CVector(0, 0, 1.5f));
        prim->m_relPos += v;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_radiusStep = 0.85f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime);
        prim->m_fadeStart = 0;
        prim->StampCopies();
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xb3\xeb\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("rg_yell.tga");
#endif
        prim->LockTextures();

        for (i = 0; i < 45; i++) {
            prim = AddPrimitive(8);
            prim->m_yaw = (float)(facing + 140 + Rand(80));
            prim->m_pitch = (float)(Rand(100) + 130);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_aim.RotateX(DegToRad(prim->m_pitch));
            v.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(3) + 3)));
            prim->m_relPos = CVector(0, -5.0f, 0) - v;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = (Rand(120) + 30) / 100.0f;
            prim->m_lifetime = Rand(34) + 6;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.4f;
            prim->m_vspeed = -(float)(Rand(250) + 50) / 100.0f;
            prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime * 6.0f);
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 0;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 10;
            prim->StampCopies();
        }
    }
}

// 0xCF: a spinning band (kind 10) round the effect point, 200 frames.
void CArcturusEffect::Effect0CF()
{
    if (m_tick == 0) {
        CEffectPrimitive* primt;
        CVector a;
        CVector b;

        primt = AddPrimitive(10);
        primt->m_lifetime = 200;
        primt->m_size = 2.0f;
        primt->m_base.Set(m_point.x, m_point.y - 5.0f, m_point.z);
        primt->m_radius = (float)(Rand(10) + 10);
        primt->m_yaw = (float)Rand(360);
        primt->m_yawStep = 10.0f;
        primt->m_length = -0.25f;
        primt->m_textures = new CTexture*[primt->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        primt->m_textures[0] = g_tgaTextures.Get("\xb8\xb5_\xb3\xeb\xb6\xfb.tga");
#else
        primt->m_textures[0] = g_tgaTextures.Get("rg_yell.tga");
#endif
        primt->LockTextures();
        a.x = primt->m_base.x + primt->m_radius * sin(DegToRad(primt->m_yaw));
        a.y = primt->m_base.y;
        a.z = primt->m_base.z - primt->m_radius * cos(DegToRad(primt->m_yaw));
        b.x = primt->m_base.x + primt->m_radius * sin(DegToRad(primt->m_yaw + primt->m_yawStep));
        b.y = primt->m_base.y;
        b.z = primt->m_base.z - primt->m_radius * cos(DegToRad(primt->m_yaw + primt->m_yawStep));
        primt->m_corners[0].Set(a.x, a.y, a.z);
        primt->m_corners[1].Set(b.x, b.y + primt->m_length, b.z);
        primt->m_corners[2].Set(a.x, a.y - primt->m_size, a.z);
        primt->m_corners[3].Set(b.x, b.y + primt->m_length - primt->m_size, b.z);
        primt->m_copyCount = 40;
        primt->StampCopies();
    }
}

// 0xD0: every 10 frames a blue band (kind 9) that rolls over in an arc
// from the effect point to a spot 20 right and 60 back.
void CArcturusEffect::Effect0D0()
{
    if (m_tick % 10 == 0) {
        CEffectPrimitive* prim;
        CMatrix rot1;
        CMatrix rot2;
        CVector a1;
        CVector b1;
        CVector dst;

        prim = AddPrimitive(9);
        prim->m_pos.Set(m_point.x, m_point.y - 5.0f, m_point.z);
        prim->m_base = prim->m_pos;
        dst.Set(m_point.x + 20.0f, m_point.y - 5.0f, m_point.z - 60.0f);
        prim->m_radius = prim->Distance2d(dst.x, dst.z) / 2;
        prim->FaceTo(dst.x, dst.z);
        prim->m_size = 0.5f;
        prim->m_yaw = prim->m_rot.y;
        prim->m_pitch = 0;
        prim->m_pitchStep = 5.0f;
        prim->m_roll = (float)Rand(360);
        prim->m_lifetime = (int)(180.0f / prim->m_pitchStep);
        rot1.SetRotationY(DegToRad(prim->m_yaw));
        rot1.RotateX(DegToRad(prim->m_pitch));
        a1.Rotate(rot1, CVector(0, 0, prim->m_radius));
        prim->m_base -= a1;
        a1.Normalize();
        prim->m_axis[0] = a1.x;
        prim->m_axis[1] = a1.y;
        prim->m_axis[2] = a1.z;
        rot2.SetRotationAxis(CVector(0, 0, 0), *(CVector*)prim->m_axis, DegToRad(prim->m_roll));
        prim->m_offset.Rotate(rot2, CVector(prim->m_size, 0, 0));
        prim->m_aim.Multiply(rot2, rot1);
        prim->m_corners[2] = prim->m_pos - prim->m_offset;
        prim->m_corners[3] = prim->m_pos + prim->m_offset;

        rot1.SetRotationY(DegToRad(prim->m_yaw));
        rot1.RotateX(DegToRad(prim->m_pitch + prim->m_pitchStep));
        b1.Rotate(rot1, CVector(0, 0, prim->m_radius));
        rot2.SetRotationAxis(CVector(0, 0, 0), *(CVector*)prim->m_axis, DegToRad(prim->m_roll));
        b1.Rotate(rot2, CVector(0, b1.y / 2, 0));
        prim->m_aim.Multiply(rot2, rot1);
        a1.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_pos = prim->m_base + a1;
        prim->m_pos -= b1;
        prim->m_corners[0] = prim->m_pos - prim->m_offset;
        prim->m_corners[1] = prim->m_pos + prim->m_offset;

        prim->m_textures = new CTexture*[prim->m_texCount];
        prim->m_textures[0] = g_tgaTextures.Get("Blank.tga");
        prim->LockTextures();
        prim->m_alpha = 128.0f;
        prim->m_red = 0x50;
        prim->m_green = 0x50;
        prim->m_blue = 0xFF;
        prim->m_copyCount = 40;
        prim->StampCopies();
    }
}

// 0xD2: a glow (kind 11) that lasts the effect's lifetime, rings (kind 12)
// every 15 and 10 frames with the entry's texture, and 10 rising specks
// every 5 frames.
void CArcturusEffect::Effect0D2()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 150.0f;
        prim->m_alpha = 0;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 17.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 15 == 0) {
        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_pos = m_point;
        prim->m_yawStep = 3.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_lifetime = 40;
        prim->m_marks[0] = 20;
        prim->m_farRadius = 6.0f;
        prim->m_nearRadius = 6.0f;
        prim->m_lengthStep = 30.0f / prim->m_marks[0];
        prim->m_fadeStart = 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
        prim->m_textures[0] = g_tgaTextures.Get(g_effectTableB[m_id - 0xCA].name);
        prim->LockTextures();
    }
    if (m_tick % 10 == 0) {
        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_pos = m_point;
        prim->m_yawStep = -4.0f;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_lifetime = 20;
        prim->m_marks[0] = 10;
        prim->m_farRadius = 11.0f;
        prim->m_nearRadius = 6.0f;
        prim->m_wobble = 0.5f;
        prim->m_wobbleStep = -(prim->m_wobble / prim->m_lifetime);
        prim->m_lengthStep = 10.0f / prim->m_marks[0];
        prim->m_fadeStart = 15;
        prim->m_textures = new CTexture*[prim->m_texCount];
        prim->m_textures[0] = g_tgaTextures.Get(g_effectTableB[m_id - 0xCA].name);
        prim->LockTextures();
    }
    if (m_tick % 5 == 0) {
        for (i = 0; i < 10; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 20;
            prim->m_radius = (float)(Rand(4) + 6);
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.RotateX(DegToRad(65.0f));
            prim->m_speed = 1.0f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) / 1.5f;
            prim->m_size = (Rand(30) + 20) / 100.0f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 128.0f;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = 15;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }
    }
}

// 0xD3: a dark disc (kind 11) for 300 frames and, from frame 30, a speck
// (kind 6) every 5 frames that spirals up and in.
void CArcturusEffect::Effect0D3()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_lifetime = 300;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_marks[0] = 50;
        prim->m_fadeStart = 200;
        prim->m_red = 0;
        prim->m_green = 0;
        prim->m_blue = 0;
        prim->m_radiusStep = 10.0f / prim->m_marks[0];
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 5 == 0 && m_tick >= 30) {
        prim = AddPrimitive(6);
        prim->m_flags = 1;
        prim->m_lifetime = 80;
        prim->m_radius = 15.0f;
        prim->m_radiusStep = -(prim->m_radius / prim->m_lifetime) / 2;
        prim->m_1E8 = prim->m_radiusStep / prim->m_lifetime;
        prim->m_yaw = (float)Rand(360);
        prim->m_yawStep = 6.0f;
        prim->m_2C8 = -(prim->m_yawStep / prim->m_lifetime);
        prim->m_relPos.Set(0, -15.0f, 0);
        prim->m_vspeed = fabs(prim->m_relPos.y) / prim->m_lifetime * 2;
        prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
        prim->m_size = 0.85f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 200.0f;
        prim->m_alphaStep = prim->m_alphaMax / 15.0f;
        prim->m_fadeStart = 40;
        prim->m_sprName = "effect\\Ef_Particle1.spr";
        prim->m_resName = "effect\\Ef_Particle1.act";
        prim->m_copyCount = 10;
        prim->StampCopies();
    }
}

// 0xD4: 0xD3 with the specks spiralling outward from the centre.
void CArcturusEffect::Effect0D4()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_lifetime = 300;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_marks[0] = 50;
        prim->m_fadeStart = 200;
        prim->m_red = 0;
        prim->m_green = 0;
        prim->m_blue = 0;
        prim->m_radiusStep = 10.0f / prim->m_marks[0];
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 5 == 0 && m_tick >= 30) {
        prim = AddPrimitive(6);
        prim->m_flags = 1;
        prim->m_lifetime = 80;
        prim->m_radius = 15.0f / prim->m_lifetime / 2 * prim->m_lifetime;
        prim->m_radiusStep = 15.0f / prim->m_lifetime;
        prim->m_1E8 = prim->m_radiusStep / prim->m_lifetime;
        prim->m_radiusStep = 0;
        prim->m_yaw = (float)Rand(360);
        prim->m_2C8 = -(6.0f / prim->m_lifetime);
        prim->m_vspeed = 15.0f / prim->m_lifetime * 2;
        prim->m_gravity = -(prim->m_vspeed / prim->m_lifetime);
        prim->m_vspeed = 0;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
        prim->m_size = 0.85f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 200.0f;
        prim->m_alphaStep = prim->m_alphaMax / 15.0f;
        prim->m_fadeStart = 40;
        prim->m_sprName = "effect\\Ef_Particle1.spr";
        prim->m_resName = "effect\\Ef_Particle1.act";
        prim->m_copyCount = 10;
        prim->StampCopies();
    }
}

// Shake the view by m_shake on every second frame, flipping its
// sign each time. axis 0 = x, 1 = y, 2 = z, 3 = y and z.
void CArcturusEffect::Shake(int axis)
{
    C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
    if (m_tick % 2 == 0) {
        m_shake = m_shake * -1;
        switch (axis) {
        case 0:
            view->SetShake((float)m_shake, 0, 0);
            break;
        case 1:
            view->SetShake(0, (float)m_shake, 0);
            break;
        case 2:
            view->SetShake(0, 0, (float)m_shake);
            break;
        case 3:
            view->SetShake(0, (float)m_shake, 0);
            view->SetShake(0, 0, (float)m_shake);
            break;
        }
    }
}

// An aura in the effect's tint. A speck circles the owner for
// 100 frames, at frame 80 two discs (kind 11) appear for the rest of the
// effect, and from then on every 25 frames six sparks swirl out. The owner
// gets message 0x3C each burst and 0x3D on the last frame.
void CArcturusEffect::Aura()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(6);
        prim->m_flags = 1;
        prim->m_lifetime = 100;
        prim->m_radius = 10.0f;
        prim->m_yaw = 0;
        prim->m_yawStep = 360.0f / prim->m_lifetime;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_pos = m_point + prim->m_orbit;
        prim->m_size = 0.5f;
        prim->m_alpha = 128.0f;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_sprName = "effect\\Ef_Particle1.spr";
        prim->m_resName = "effect\\Ef_Particle1.act";
        prim->m_copyCount = 50;
        prim->StampCopies();
    }
    if (m_tick == 80) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_lifetime = m_lifetime - 50;
        prim->m_fadeStart = prim->m_lifetime - 100;
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_radius = 18.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(11);
        prim->m_flags = 0x20000;
        prim->m_130 = 1;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_lifetime = m_lifetime - 50;
        prim->m_fadeStart = prim->m_lifetime - 100;
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_radius = 9.5f;
        prim->m_size = 1.5f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 25 == 0 && m_tick >= 80) {
        m_owner->Message(this, 0x3C, 0, 0, 0);
        for (i = 0; i <= 180; i += 180) {
            prim = AddPrimitive(5);
            prim->m_flags = 0x20001;
            prim->m_lifetime = 65;
            prim->m_radius = 10.0f;
            prim->m_yaw = (float)i;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_yaw = (float)i + 157.5f;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = 0.3f;
            prim->m_size = 0.5f;
            prim->m_alpha = 64.0f;
            prim->m_red = m_red;
            prim->m_green = m_green;
            prim->m_blue = m_blue;
            prim->m_fadeStart = 45;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 18;
            prim->StampCopies();

            prim = AddPrimitive(5);
            prim->m_flags = 0x20001;
            prim->m_lifetime = 55;
            prim->m_radius = 10.0f;
            prim->m_yaw = (float)(i + 135);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_yaw = (float)(i + 270);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = 0.3f;
            prim->m_size = 0.5f;
            prim->m_alpha = 64.0f;
            prim->m_red = m_red;
            prim->m_green = m_green;
            prim->m_blue = m_blue;
            prim->m_fadeStart = 35;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 18;
            prim->StampCopies();

            prim = AddPrimitive(5);
            prim->m_flags = 0x20001;
            prim->m_lifetime = 65;
            prim->m_radius = 10.0f;
            prim->m_yaw = (float)(i + 225);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_yaw = (float)i + 382.5f;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_speed = 0.3f;
            prim->m_size = 0.5f;
            prim->m_alpha = 64.0f;
            prim->m_red = m_red;
            prim->m_green = m_green;
            prim->m_blue = m_blue;
            prim->m_fadeStart = 45;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 18;
            prim->StampCopies();
        }
    }
    if (m_tick == m_lifetime - 1)
        m_owner->Message(this, 0x3D, 0, 0, 0);
}

// 0xDA: message 0x3C to the owner and a yellow disc (kind 11) that
// shrinks away over 30 frames.
void CArcturusEffect::Effect0DA()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        m_owner->Message(this, 0x3C, 0, 0, 0);
        prim = AddPrimitive(11);
        prim->m_flags = 0x20000;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_lifetime = 30;
        prim->m_fadeStart = 10;
        prim->m_radius = 9.0f;
        prim->m_radiusStep = -(prim->m_radius / prim->m_lifetime);
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime) / 1.5f;
        prim->m_size = 1.85f;
        prim->m_red = 245;
        prim->m_green = 245;
        prim->m_blue = 50;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
    }
}

// 0x3F7: every 20 frames one rising, growing "mmji" sprite in the tint.
void CArcturusEffect::Effect3F7()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick % 20 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_lifetime = 50;
        prim->m_relPos.Set(0, -5.0f, 0);
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_aim.SetRotationX(DegToRad(-90.0f));
        prim->m_speed = 0.5f;
        prim->m_size = 3.5f;
        prim->m_sizeStep = 1.0f / prim->m_lifetime;
        prim->m_alpha = 0;
        prim->m_alphaMax = 128.0f;
        prim->m_alphaStep = prim->m_alphaMax / 15.0f;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_fadeStart = 20;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_sprName = "effect\\\xb8\xd5\xc1\xf6.spr";
        prim->m_resName = "effect\\\xb8\xd5\xc1\xf6.act";
#else
        prim->m_sprName = "effect\\mmji.spr";
        prim->m_resName = "effect\\mmji.act";
#endif
        prim->StampCopies();
    }
}

// 0x3FA: eight sprites from table C scattered round the owner, each
// starting on a random frame of its action.
void CArcturusEffect::Effect3FA()
{
    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        char fname[128];
        CEffectPrimitive* prim;
        int i;
        CActRes* ar;
        for (i = 0; i < 8; i++) {
            prim = AddPrimitive(5);
            prim->m_lifetime = 40;
            prim->m_relPos.Set((float)(Rand(12) - 6), (float)(Rand(12) - 16), (float)(Rand(12) - 6));
            prim->m_pos = m_point - prim->m_relPos;
            prim->m_size = (Rand(90) + 60) / 100.0f;
            prim->m_fadeStart = 20;
            prim->m_red = m_red;
            prim->m_green = m_green;
            prim->m_blue = m_blue;
            memset(fname, 0, sizeof(fname));
            strcpy(fname, "effect\\");
            strcat(fname, g_effectTableC[m_id - 1000].name);
            strcat(fname, ".spr");
            prim->m_sprName = fname;
            memset(fname, 0, sizeof(fname));
            strcpy(fname, "effect\\");
            strcat(fname, g_effectTableC[m_id - 1000].name);
            strcat(fname, ".act");
            prim->m_resName = fname;
            prim->StampCopies();
            ar = (CActRes*)GetResMgr()->Get(prim->m_resName.c_str());
            prim->m_frame = Rand(ar->GetFrameCount(prim->m_action));
        }
    }
}

// An explosion: a pale yellow flash disc (kind 11) growing to the
// effect's scale, the Ef_Explo sprite, and a screen shake for the first
// 20 frames.
void CArcturusEffect::Explosion()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_lifetime = 20;
        prim->m_fadeStart = 2;
        prim->m_radiusStep = m_scale - 1.0f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime) / 1.25f;
        prim->m_size = 5.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_copyCount = 5;
        prim->StampCopies();

        prim = AddPrimitive(5);
        prim->m_lifetime = 30;
        prim->m_relPos.Set(0, -8.0f, 0);
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_size = m_scale;
        prim->m_fadeStart = 15;
        prim->m_sprName = "effect\\Ef_Explo.spr";
        prim->m_resName = "effect\\Ef_Explo.act";
        prim->StampCopies();
        m_shake = 1;
    }
    if (m_tick % 2 == 0 && m_tick <= 20)
        Shake(0);
}

// 0xDF: a gathering charge. For 100 frames, five specks every 5 frames
// spiral in on the owner; at frame 200 a sound, message 0x3C to the
// owner, a flash disc and a strong shake from then on.
void CArcturusEffect::Effect0DF()
{
    int i;
    CVector orbit0;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick % 5 == 0 && m_tick < 100) {
        for (i = 0; i < 5; i++) {
            prim = AddPrimitive(6);
            prim->m_flags = 1;
            prim->m_lifetime = 100;
            prim->m_relPos.Set(0, -5.0f, 0);
            prim->m_radius = 60.0f;
            prim->m_minRadius = 5.0f;
            prim->m_radiusStep = -(prim->m_radius / (prim->m_lifetime - 50));
            prim->m_yaw = (float)Rand(360);
            prim->m_yawStep = 4.0f;
            prim->m_2C8 = -(prim->m_yawStep / (prim->m_lifetime - 50));
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            orbit0.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos + orbit0;
            prim->m_size = 1.2f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 30.0f;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 5;
            prim->StampCopies();
        }
    }
    if (m_tick == 200) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb6\xa5\xbf\xa1\xbc\xad \xb9\xba\xb0\xa1 \xc6\xf8\xc6\xc8\xc7\xcf\xb4\xc2 \xbc\xd2\xb8\xae" "2.wav");
#else
        PlayWave("eteese moga pkardooo cwri2.wav");
#endif
        m_owner->Message(this, 0x3C, 0, 0, 0);
        prim = AddPrimitive(11);
        prim->m_lifetime = 50;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_fadeStart = 5;
        prim->m_radiusStep = 2.0f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime) / 1.5f;
        prim->m_size = 7.5f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
        prim->m_copyCount = 5;
        prim->StampCopies();
    }
    if (m_tick % 2 == 0 && m_tick >= 200)
        Shake(3);
}

// A comet sprite (one of two actions) turning slowly for 200 frames.
void CArcturusEffect::Comet()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_pos = m_point;
        prim->m_size = m_scale;
        prim->m_yawStep = -4.5f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_action = Rand(2);
        prim->m_sprName = "effect\\Ef_Comet.spr";
        prim->m_resName = "effect\\Ef_Comet.act";
        prim->StampCopies();
    }
}

// 0xE2: two quick flash rings (kind 3) on frames 0 and 2.
void CArcturusEffect::Effect0E2()
{
    CEffectPrimitive* prim;

    if (m_tick == 0 || m_tick == 2) {
        prim = AddPrimitive(3);
        prim->m_lifetime = 20;
        prim->m_radius = 25.0f;
        prim->m_segStep = 10.0f;
        prim->m_size = 20.0f;
        prim->m_radiusStep = 3.5f;
        prim->m_sizeStep = -(prim->m_size / prim->m_lifetime) / 2.0f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
    }
}

// Fire: m_count fireballs, one every 10 frames. Each is a kind-16 streak
// started at the target spot (slightly jittered in yaw and pitch) and
// flying back to the owner; m_marks[] keeps the frame it arrives on,
// when a flame sprite bursts on the owner and it gets message 0x3C.
void CArcturusEffect::Fire()
{
    float distv;
    int i;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick % 10 == 0 && m_tick < m_count * 10) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xd2\xb6\xb3\xbe\xee\xc1\xf6\xb4\xc2\xbc\xd2\xb8\xae" "4.wav");
#else
        PlayWave("frtleejinncwri4.wav");
#endif
        prim = AddPrimitive(16);
        prim->m_flags = 0x20002;
        prim->m_relPos = m_targetPos - m_point;
        prim->m_pos = prim->m_relPos;
        prim->FaceTo((float)(Rand(10) - 5), (float)(Rand(10) - 5));
        prim->m_yaw = prim->m_rot.y;
        distv = sqrt(fabs(prim->m_pos.x) * fabs(prim->m_pos.x)
                   + fabs(prim->m_pos.z) * fabs(prim->m_pos.z));
        prim->m_pos.x = -fabs(prim->m_pos.y);
        prim->m_pos.z = distv;
        prim->FaceTo((float)(Rand(10) - 5), (float)(Rand(10) - 5));
        prim->m_pitch = prim->m_rot.y;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_aim.RotateX(DegToRad(prim->m_pitch));
        prim->m_speed = -3.5f;
        prim->m_width = 12.0f;
        prim->m_length = 4.5f;
        prim->m_marks[0] = (int)(prim->Distance3d(m_owner->m_pos.x, m_owner->m_pos.y - 2.0f, m_owner->m_pos.z)
                                 / fabs(prim->m_speed)) - 2;
        m_marks[m_tick / 10] = m_tick + prim->m_marks[0];
        prim->m_lifetime = prim->m_marks[0] + 20;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_texCount = 8;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "1.tga");
        prim->m_textures[1] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "2.tga");
        prim->m_textures[2] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "3.tga");
        prim->m_textures[3] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "4.tga");
        prim->m_textures[4] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "5.tga");
        prim->m_textures[5] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "6.tga");
        prim->m_textures[6] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "7.tga");
        prim->m_textures[7] = g_tgaTextures.Get("\xba\xd2\xc8\xad\xbb\xec" "8.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("frhali1.tga");
        prim->m_textures[1] = g_tgaTextures.Get("frhali2.tga");
        prim->m_textures[2] = g_tgaTextures.Get("frhali3.tga");
        prim->m_textures[3] = g_tgaTextures.Get("frhali4.tga");
        prim->m_textures[4] = g_tgaTextures.Get("frhali5.tga");
        prim->m_textures[5] = g_tgaTextures.Get("frhali6.tga");
        prim->m_textures[6] = g_tgaTextures.Get("frhali7.tga");
        prim->m_textures[7] = g_tgaTextures.Get("frhali8.tga");
#endif
        prim->LockTextures();
    }
    for (i = 0; i < 10; i++) {
        if (m_tick == m_marks[i]) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xc8\xad\xbf\xb0\xb0\xe8\xb7\xce\xb8\xc2\xbe\xd2\xc0\xbb\xb6\xa7" "1.wav");
#else
            PlayWave("hawmkeromtatulde1.wav");
#endif
            m_owner->Message(this, 0x3C, 0, 0, 0);
            prim = AddPrimitive(5);
            prim->m_flags = 0x20000;
            prim->m_lifetime = 40;
            prim->m_fadeStart = prim->m_lifetime - 10;
            prim->m_relPos.Set(0, -10.0f, 0);
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_size = 1.8f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_sprName = "effect\\Ef_Fire1.spr";
            prim->m_resName = "effect\\Ef_Fire1.act";
            prim->StampCopies();
        }
    }
}

// 0xE7: a pale disc under the owner for the whole effect, three spinning
// kind-12 swirls every 10 frames, and message 0x3C every 40 frames.
void CArcturusEffect::Effect0E7()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 200.0f;
        prim->m_alpha = 0;
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 11.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 10 == 0) {
        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_lifetime = 40;
        prim->m_pos = m_point;
        prim->m_yawStep = 2.0f;
        prim->m_farRadius = 4.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 60.0f / prim->m_lifetime;
        prim->m_fadeStart = 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_lifetime = 40;
        prim->m_pos = m_point;
        prim->m_yawStep = 2.5f;
        prim->m_farRadius = 6.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 55.0f / prim->m_lifetime;
        prim->m_fadeStart = 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_lifetime = 40;
        prim->m_pos = m_point;
        prim->m_yawStep = 3.0f;
        prim->m_farRadius = 8.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 50.0f / prim->m_lifetime;
        prim->m_fadeStart = 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 40 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0xE8: the 0xE7 look, faster: a smaller disc, three short swirls and
// message 0x3C every 10 frames.
void CArcturusEffect::Effect0E8()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = prim->m_lifetime - 8;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 200.0f;
        prim->m_alpha = 0;
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_alphaStep = prim->m_alphaMax / 8.0f;
        prim->m_radius = 8.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 10 == 0) {
        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 20;
        prim->m_fadeStart = 10;
        prim->m_pos = m_point;
        prim->m_yawStep = 2.0f;
        prim->m_farRadius = 3.0f;
        prim->m_nearRadius = 3.0f;
        prim->m_lengthStep = 60.0f / prim->m_lifetime;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 20;
        prim->m_fadeStart = 10;
        prim->m_pos = m_point;
        prim->m_yawStep = 2.5f;
        prim->m_farRadius = 5.0f;
        prim->m_nearRadius = 3.0f;
        prim->m_lengthStep = 55.0f / prim->m_lifetime;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 20;
        prim->m_fadeStart = 10;
        prim->m_pos = m_point;
        prim->m_yawStep = 3.0f;
        prim->m_farRadius = 7.0f;
        prim->m_nearRadius = 3.0f;
        prim->m_lengthStep = 50.0f / prim->m_lifetime;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 10 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0xE9: eight sparks fly out on frame 0 and m_points[] / m_points2[]
// remember eight rays; from frame 60 every 5 frames a ring of eight
// explosions walks outward along them, with a sound, message 0x3C and a
// shake.
void CArcturusEffect::Effect0E9()
{
    float a0;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        for (a0 = 0; a0 < 360.0f; a0 += 45.0f) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_aim.SetRotationY(DegToRad(a0));
            m_points[(int)(a0 / 45.0f)].Rotate(prim->m_aim, CVector(0, 0, 8.0f));
            m_points2[(int)(a0 / 45.0f)].Rotate(prim->m_aim, CVector(0, 0, 8.0f));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, 5.0f));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = 1.2f;
            prim->m_lifetime = 80;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime);
            prim->m_size = 1.5f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
            prim->m_fadeStart = 5;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 80;
            prim->StampCopies();
        }
        m_shake = 1;
    }
    if (m_tick % 5 == 0 && m_tick > 55) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc8\xad\xbf\xb0\xb0\xe8\xb7\xce\xb8\xc2\xbe\xd2\xc0\xbb\xb6\xa7" "3.wav");
#else
        PlayWave("hawmkeromtatulde3.wav");
#endif
        m_owner->Message(this, 0x3C, 0, 0, 0);
        for (a0 = 0; a0 < 8.0f; a0 += 1.0f) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_130 = 1;
            prim->m_relPos = m_points[(int)a0];
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_lifetime = 35;
            prim->m_size = 1.5f;
            prim->m_sizeStep = -(prim->m_size / prim->m_lifetime) / 2.8f;
            prim->m_sprName = "effect\\Ef_Explo.spr";
            prim->m_resName = "effect\\Ef_Explo.act";
            prim->StampCopies();
            m_points[(int)a0] += m_points2[(int)a0];
        }
    }
    if (m_tick > 55)
        Shake(0);
}

// 0xEF: the pale disc for the whole effect and every 8 frames a swirl
// (kind 12) that grows for 10 frames and wobbles less as it goes.
void CArcturusEffect::Effect0EF()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 200.0f;
        prim->m_alpha = 0;
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 14.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 8 == 0) {
        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_pos = m_point;
        prim->m_yawStep = -4.0f;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_lifetime = 20;
        prim->m_marks[0] = 10;
        prim->m_farRadius = 8.0f;
        prim->m_nearRadius = 3.0f;
        prim->m_wobble = 0.5f;
        prim->m_wobbleStep = -(prim->m_wobble / prim->m_lifetime);
        prim->m_lengthStep = 20.0f / prim->m_marks[0];
        prim->m_fadeStart = 15;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc8\xad\xbf\xb0.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-hawm.tga");
#endif
        prim->LockTextures();
    }
}

// 0xF2: the effect keeps the owner's screen position in m_pos.x/y. A wide
// faint ring (kind 3) hangs 60 above the owner, and for the first 30
// frames every 5 frames a ring of eleven specks (kind 7) spirals up on a
// flattened orbit.
void CArcturusEffect::Effect0F2()
{
    CEffectPrimitive* prim;
    int i;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -60.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 100;
        prim->m_130 = 1;
        prim->m_radius = 120.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 150.0f;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 5 == 0 && m_tick <= 30) {
        for (i = 0; i < 360; i += 35) {
            prim = AddPrimitive(7);
            prim->m_pulse = 1;
            prim->m_lifetime = 150;
            prim->m_base = m_point;
            prim->m_radius = 15.0f;
            prim->m_yaw = (float)i;
            prim->m_pitch = 0;
            prim->m_yawStep = 2.0f;
            prim->m_pitchStep = 1.75f;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_orbit.x /= 1.6f;
            prim->m_orbit.z /= 1.6f;
            prim->m_pos = prim->m_base + prim->m_orbit;
            prim->m_size = 1.0f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = prim->m_lifetime - 20;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->StampCopies();
        }
    }
}

// 0xF3: the 0xF2 ring, with the specks (kind 6) spiralling in from
// radius 50 to the owner over 70 frames instead.
void CArcturusEffect::Effect0F3()
{
    CEffectPrimitive* prim;
    int i;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -60.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 100;
        prim->m_130 = 1;
        prim->m_radius = 120.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 150.0f;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 5 == 0 && m_tick <= 30) {
        for (i = 0; i < 360; i += 35) {
            prim = AddPrimitive(6);
            prim->m_pulse = 1;
            prim->m_lifetime = 150;
            prim->m_marks[0] = 70;
            prim->m_relPos.Set(0, -20.0f, 0);
            prim->m_radius = 50.0f;
            prim->m_radiusStep = -prim->m_radius / prim->m_marks[0];
            prim->m_yaw = (float)i;
            prim->m_yawStep = 2.0f;
            prim->m_vspeed = 13.0f / prim->m_marks[0];
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
            prim->m_size = 1.2f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = prim->m_lifetime - 20;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->StampCopies();
        }
    }
}

// 0xF4: the 0xF2 ring; for the first 50 frames every 10 frames six
// specks at heights 0-20 spiral in from radius 60, drifting toward
// height 7.
void CArcturusEffect::Effect0F4()
{
    CEffectPrimitive* prim;
    int i;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -60.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 100;
        prim->m_130 = 1;
        prim->m_radius = 120.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 150.0f;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 10 == 0 && m_tick < 50) {
        for (i = 0; i <= 20; i += 4) {
            prim = AddPrimitive(6);
            prim->m_pulse = 1;
            prim->m_lifetime = 250;
            prim->m_marks[0] = 100;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_relPos.Set(0, (float)-i, 0);
            prim->m_radius = 60.0f;
            prim->m_radiusStep = -(prim->m_radius / prim->m_marks[0]);
            prim->m_yaw = (float)Rand(360);
            prim->m_yawStep = 4.0f;
            prim->m_vspeed = -(fabs(7.0f - i) / prim->m_lifetime);
            if (i > 7)
                prim->m_vspeed *= -1.0f;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
            prim->m_size = 1.4f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 10;
            prim->StampCopies();
        }
    }
}

// 0xF5: a light blue disc for 200 frames and every 6 frames a rising
// blue speck at a random spot on a flattened circle of radius 2-9.
void CArcturusEffect::Effect0F5()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 9.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 6 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 0x20001;
        prim->m_pulse = 1;
        prim->m_lifetime = 60;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_base = m_point;
        prim->m_yaw = (float)Rand(360);
        prim->m_radius = (float)(Rand(8) + 2);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_orbit.x /= 1.6f;
        prim->m_orbit.z /= 1.6f;
        prim->m_pos = prim->m_base + prim->m_orbit;
        prim->m_aim.SetRotationX(DegToRad(-90.0f));
        prim->m_speed = (Rand(10) + 10) / 100.0f;
        prim->m_size = 0.5f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 10.0f;
        prim->m_sprName = "effect\\Ef_Particle6.spr";
        prim->m_resName = "effect\\Ef_Particle6.act";
        prim->StampCopies();
    }
}

// 0xF6: the 0xF5 look, bigger: a radius-12 disc and every 4 frames a
// faster speck from radius 2-11.
void CArcturusEffect::Effect0F6()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 12.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 4 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 0x20001;
        prim->m_pulse = 1;
        prim->m_lifetime = 60;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_base = m_point;
        prim->m_yaw = (float)Rand(360);
        prim->m_radius = (float)(Rand(10) + 2);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_orbit.x /= 1.6f;
        prim->m_orbit.z /= 1.6f;
        prim->m_pos = prim->m_base + prim->m_orbit;
        prim->m_aim.SetRotationX(DegToRad(-90.0f));
        prim->m_speed = (Rand(20) + 15) / 100.0f;
        prim->m_size = 0.6f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 10.0f;
        prim->m_sprName = "effect\\Ef_Particle6.spr";
        prim->m_resName = "effect\\Ef_Particle6.act";
        prim->StampCopies();
    }
}

// 0xF7: the biggest of the three: a radius-15 disc and every other
// frame a speck from radius 2-13.
void CArcturusEffect::Effect0F7()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 15.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 2 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 0x20001;
        prim->m_pulse = 1;
        prim->m_lifetime = 60;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_base = m_point;
        prim->m_yaw = (float)Rand(360);
        prim->m_radius = (float)(Rand(12) + 2);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_orbit.x /= 1.6f;
        prim->m_orbit.z /= 1.6f;
        prim->m_pos = prim->m_base + prim->m_orbit;
        prim->m_aim.SetRotationX(DegToRad(-90.0f));
        prim->m_speed = (Rand(30) + 20) / 100.0f;
        prim->m_size = 0.7f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 10.0f;
        prim->m_sprName = "effect\\Ef_Particle6.spr";
        prim->m_resName = "effect\\Ef_Particle6.act";
        prim->StampCopies();
    }
}

// 0xF8: the Fire scheme with "ulumhali" streaks coming down from a fixed
// spot up and to the side (40, -120); each arrival plays a sound, sends
// message 0x3C and puts two tilted "mmji" sprites on the owner.
void CArcturusEffect::Effect0F8()
{
    float distv;
    int i;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick % 10 == 0 && m_tick < m_count * 10) {
        prim = AddPrimitive(16);
        prim->m_flags = 0x20002;
        prim->m_relPos.Set(40.0f, -120.0f, 0);
        prim->m_pos = prim->m_relPos;
        prim->FaceTo((float)(Rand(10) - 5), (float)(Rand(10) - 5));
        prim->m_yaw = prim->m_rot.y;
        distv = sqrt(fabs(prim->m_pos.x) * fabs(prim->m_pos.x)
                   + fabs(prim->m_pos.z) * fabs(prim->m_pos.z));
        prim->m_pos.x = -fabs(prim->m_pos.y);
        prim->m_pos.z = distv;
        prim->FaceTo((float)(Rand(10) - 5), (float)(Rand(10) - 5));
        prim->m_pitch = prim->m_rot.y;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_aim.RotateX(DegToRad(prim->m_pitch));
        prim->m_speed = -3.5f;
        prim->m_width = 12.0f;
        prim->m_length = 4.5f;
        prim->m_marks[0] = (int)(prim->Distance3d(m_owner->m_pos.x, m_owner->m_pos.y - 2.0f, m_owner->m_pos.z)
                                 / fabs(prim->m_speed)) - 2;
        m_marks[m_tick / 10] = m_tick + prim->m_marks[0];
        prim->m_lifetime = prim->m_marks[0] + 20;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xf3\xc0\xbd\xc8\xad\xbb\xec.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("ulumhali.tga");
#endif
        prim->LockTextures();
    }
    for (i = 0; i < 10; i++) {
        if (m_tick == m_marks[i]) {
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xbe\xf3\xc0\xbd\xc8\xad\xbb\xec.wav");
#else
            PlayWave("ulumhali.wav");
#endif
            m_owner->Message(this, 0x3C, 0, 0, 0);
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 25;
            prim->m_relPos.Set(0, -5.0f, 0);
            prim->m_pos = m_point - prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(-90.0f));
            prim->m_aim.RotateX(DegToRad(75.0f));
            prim->m_speed = 0.5f;
            prim->m_size = 3.5f;
            prim->m_sizeStep = 1.0f / prim->m_lifetime;
            prim->m_alpha = 128.0f;
            prim->m_fadeStart = 10;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_sprName = "effect\\\xb8\xd5\xc1\xf6.spr";
            prim->m_resName = "effect\\\xb8\xd5\xc1\xf6.act";
#else
            prim->m_sprName = "effect\\mmji.spr";
            prim->m_resName = "effect\\mmji.act";
#endif
            prim->StampCopies();

            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 25;
            prim->m_relPos.Set(0, -5.0f, 0);
            prim->m_pos = m_point - prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(90.0f));
            prim->m_aim.RotateX(DegToRad(60.0f));
            prim->m_speed = 0.25f;
            prim->m_size = 3.5f;
            prim->m_sizeStep = 1.0f / prim->m_lifetime;
            prim->m_alpha = 128.0f;
            prim->m_fadeStart = 10;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_sprName = "effect\\\xb8\xd5\xc1\xf6.spr";
            prim->m_resName = "effect\\\xb8\xd5\xc1\xf6.act";
#else
            prim->m_sprName = "effect\\mmji.spr";
            prim->m_resName = "effect\\mmji.act";
#endif
            prim->StampCopies();
        }
    }
}

// 0xFA: rain. Every other frame eight grey streaks (kind 16) fall at a
// slant from random spots 100 above the camera target; message 0x3C to
// the owner every 40 frames after frame 20.
void CArcturusEffect::Effect0FA()
{
    CEffectPrimitive* prim;
    C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
    int i;

    m_point = view->GetTarget();
    if (m_tick % 2 == 0) {
        for (i = 0; i < 8; i++) {
            prim = AddPrimitive(16);
            prim->m_flags = 4;
            prim->m_lifetime = 200;
            prim->m_relPos.x = (float)(Rand(300) - 150);
            prim->m_relPos.y = -100.0f;
            prim->m_relPos.z = (float)(Rand(300) - 150);
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(90.0f));
            prim->m_aim.RotateX(DegToRad(-60.0f));
            prim->m_speed = 3.0f;
            prim->m_width = 5.0f;
            prim->m_length = 0.25f;
            prim->m_alpha = 128.0f;
            prim->m_red = 200;
            prim->m_green = 200;
            prim->m_blue = 200;
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "2.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("alpa2.tga");
#endif
            prim->LockTextures();
        }
        if (m_tick % 40 == 0 && m_tick > 20)
            m_owner->Message(this, 0x3C, 0, 0, 0);
    }
}

// Snow: every other frame five drifting snowflake sprites from random
// spots 100 above the camera target; message 0x3C to the owner at half
// of m_lifetime.
void CArcturusEffect::Snow()
{
    CEffectPrimitive* prim;
    C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
    int i;

    m_point = view->GetTarget();
    if (m_tick % 2 == 0) {
        for (i = 0; i < 5; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 0xD;
            prim->m_1C4 = 1;
            prim->m_lifetime = 200;
            prim->m_relPos.x = (float)(Rand(300) - 100);
            prim->m_relPos.y = -100.0f;
            prim->m_relPos.z = (float)(Rand(200) - 100);
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(90.0f));
            prim->m_aim.RotateX(DegToRad(-50.0f));
            prim->m_speed = (Rand(150) + 50) / 100.0f;
            prim->m_size = 0.5f;
            prim->m_sprName = "effect\\Ef_Snow.spr";
            prim->m_resName = "effect\\Ef_Snow.act";
            prim->StampCopies();
        }
    }
    if (m_tick == m_lifetime / 2)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0xFC: at the owner's screen spot a slow-fading 100-wide disc and fifty
// spinning rays of random length (100-189) around it.
void CArcturusEffect::Effect0FC()
{
    CEffectPrimitive* prim;
    int i;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -20.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 150;
        prim->m_fadeStart = prim->m_lifetime - 50;
        prim->m_130 = 1;
        prim->m_radius = 100.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 150.0f;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
        for (i = 0; i < 50; i++) {
            prim = AddPrimitive(2);
            prim->m_relPos.Set(0, -20.0f, 0);
            prim->m_lifetime = 150;
            prim->m_fadeStart = prim->m_lifetime - 50;
            prim->m_130 = 1;
            prim->m_segStep = Rand(4) + 2.0f;
            prim->m_length = (float)(Rand(90) + 100);
            prim->m_yaw = (float)Rand(360);
            prim->m_yawStep = 0.2f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 150.0f;
            prim->m_alphaStep = prim->m_alphaMax / 50.0f;
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "2.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("alpa2.tga");
#endif
            prim->LockTextures();
        }
    }
}

// 0xFD: every 4 frames three glowing specks appear on a random shell of
// radius 24-39 just above the owner and fall inwards, slowing to a stop
// over their 30 frames.
void CArcturusEffect::Effect0FD()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    m_point.y -= 5.0f;
    if (m_tick % 4 == 0) {
        for (i = 0; i < 3; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 30;
            prim->m_radius = (float)(Rand(16) + 24);
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_aim.RotateX(DegToRad((float)(Rand(60) + 15)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = -0.85f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime);
            prim->m_size = (Rand(40) + 40) / 100.0f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 130.0f;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = 15;
            prim->m_fadeRate = 2.0f;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 10;
            prim->StampCopies();
        }
    }
}

// 0xFE: the reverse of 0xFD: specks start on a shell of radius 14-29
// and fly outwards, slowing to a stop over their 30 frames.
void CArcturusEffect::Effect0FE()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    m_point.y -= 5.0f;
    if (m_tick % 4 == 0) {
        for (i = 0; i < 3; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 30;
            prim->m_radius = (float)(Rand(16) + 14);
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_aim.RotateX(DegToRad((float)(Rand(60) + 15)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = 0.85f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime);
            prim->m_size = (Rand(40) + 40) / 100.0f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 130.0f;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = 15;
            prim->m_fadeRate = 2.0f;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 10;
            prim->StampCopies();
        }
    }
}

// 0xFF: the 0xF7 disc plus a growing kind-12 ring on the owner, and
// every other frame a rising "Particle2" speck from radius 2-9.
void CArcturusEffect::Effect0FF()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 128.0f;
        prim->m_alpha = 0;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 15.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_pos = m_point;
        prim->m_lifetime = 200;
        prim->m_marks[0] = 60;
        prim->m_segStep = 10.0f;
        prim->m_farRadius = 6.0f;
        prim->m_nearRadius = 6.0f;
        prim->m_lengthStep = 20.0f / prim->m_marks[0];
        prim->m_alpha = 150.0f;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "2.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa2.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 2 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 0x20001;
        prim->m_pulse = 1;
        prim->m_lifetime = 60;
        prim->m_fadeStart = prim->m_lifetime - 15;
        prim->m_base = m_point;
        prim->m_yaw = (float)Rand(360);
        prim->m_radius = (float)(Rand(8) + 2);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_orbit.x /= 1.6f;
        prim->m_orbit.z /= 1.6f;
        prim->m_pos = prim->m_base + prim->m_orbit;
        prim->m_aim.SetRotationX(DegToRad(-90.0f));
        prim->m_speed = (Rand(20) + 15) / 100.0f;
        prim->m_size = 0.5f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 10.0f;
        prim->m_sprName = "effect\\Ef_Particle2.spr";
        prim->m_resName = "effect\\Ef_Particle2.act";
        prim->StampCopies();
    }
}

// Cross: at the owner's screen spot a blue 100-wide disc 40 above it and
// a big cross sprite 10 above it that shrinks to nothing over 200 frames,
// fading in over m_delay (100) frames and out from frame 120.
void CArcturusEffect::Cross()
{
    CEffectPrimitive* prim;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -40.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 50;
        prim->m_130 = 1;
        prim->m_radius = 100.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_alphaMax = 128.0f;
        prim->m_alphaStep = prim->m_alphaMax / 50.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_size = 2.0f;
        prim->m_relPos.Set(0, -10.0f, 0);
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
        prim->m_alpha = 0;
        prim->m_alphaMax = 128.0f;
        prim->m_delay = 100;
        prim->m_fadeStart = 120;
        prim->m_alphaStep = prim->m_alphaMax / prim->m_delay;
        prim->m_sprName = "effect\\Ef_Cross.spr";
        prim->m_resName = "effect\\Ef_Cross.act";
        prim->StampCopies();
    }
}

// 0x101: a disc on the owner and a kind-12 ring 50 above it that sinks
// over 200 frames, with every other frame a rising speck from a flattened
// circle (radius 2-13) around the ring's start.
void CArcturusEffect::Effect101()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = 200;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_radius = 15.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_relPos.Set(0, -50.0f, 0);
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 200;
        prim->m_marks[0] = 60;
        prim->m_farRadius = 6.0f;
        prim->m_nearRadius = 6.0f;
        prim->m_lengthStep = -(45.0f / prim->m_marks[0]);
        prim->m_alpha = 150.0f;
        prim->m_red = 125;
        prim->m_green = 219;
        prim->m_blue = 255;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "2.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa2.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 2 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_pulse = 1;
        prim->m_lifetime = 100;
        prim->m_base.Set(m_point.x, m_point.y - 50.0f, m_point.z);
        prim->m_relPos.Set(0, -50.0f, 0);
        prim->m_yaw = (float)Rand(360);
        prim->m_radius = (float)(Rand(12) + 2);
        prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
        prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
        prim->m_orbit.x /= 2.0f;
        prim->m_orbit.z /= 2.0f;
        prim->m_pos = prim->m_base + prim->m_orbit;
        prim->m_aim.SetRotationX(DegToRad(90.0f));
        prim->m_speed = (Rand(30) + 20) / 100.0f;
        prim->m_size = 0.4f;
        prim->m_alpha = 0;
        prim->m_alphaStep = 17.0f;
        prim->m_sprName = "effect\\Ef_Particle6.spr";
        prim->m_resName = "effect\\Ef_Particle6.act";
        prim->StampCopies();
    }
}

// Lightning: on frame 0 a bolt of ten 6-long steps is laid out in
// m_trail[] from the owner up and away in a random direction, each step
// pitched up to 30 degrees off the first. From the top down one step is
// drawn every other frame as a flickering streak; when the bolt reaches
// the owner it gets message 0x3C and a "Raiden1" flash.
void CArcturusEffect::Lightning()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        m_trail[0].pos.Set(0, 0, 0);
        m_trail[0].yaw = (float)Rand(360);
        m_trail[0].pitch = (float)(Rand(20) + 70);
        m_trail[0].aim.SetRotationY(DegToRad(m_trail[0].yaw));
        m_trail[0].aim.RotateX(DegToRad(m_trail[0].pitch));
        m_trail[0].dir.Rotate(m_trail[0].aim, CVector(0, 0, 6.0f));
        for (i = 1; i < 10; i++) {
            m_trail[i].pos = m_trail[i - 1].pos + m_trail[i - 1].dir;
            m_trail[i].pitch = (Rand(60) - 30) + m_trail[0].pitch;
            m_trail[i].aim.SetRotationY(DegToRad(m_trail[0].yaw));
            m_trail[i].aim.RotateX(DegToRad(m_trail[i].pitch));
            m_trail[i].dir.Rotate(m_trail[i].aim, CVector(0, 0, 6.0f));
        }
        m_count = 9;
    }
    if (m_tick % 2 == 0 && m_count >= 0) {
        prim = AddPrimitive(16);
        prim->m_aim = m_trail[m_count].aim;
        prim->m_relPos = m_trail[m_count].pos;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_width = 6.0f;
        prim->m_length = 6.0f;
        prim->m_fadeStart = prim->m_lifetime - 4;
        prim->m_texCount = 4;
        prim->m_frame = Rand(prim->m_texCount);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "01.tga");
        prim->m_textures[1] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "02.tga");
        prim->m_textures[2] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "03.tga");
        prim->m_textures[3] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "04.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("buge01.tga");
        prim->m_textures[1] = g_tgaTextures.Get("buge02.tga");
        prim->m_textures[2] = g_tgaTextures.Get("buge03.tga");
        prim->m_textures[3] = g_tgaTextures.Get("buge04.tga");
#endif
        prim->LockTextures();
        m_count--;
    }
    if (m_count == 0) {
        m_count--;
        m_owner->Message(this, 0x3C, 0, 0, 0);
        prim = AddPrimitive(5);
        prim->m_lifetime = 25;
        prim->m_relPos.Set(0, -5.0f, 0);
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_size = 2.0f;
        prim->m_fadeStart = 20;
        prim->m_sprName = "effect\\Ef_Raiden1.spr";
        prim->m_resName = "effect\\Ef_Raiden1.act";
        prim->StampCopies();
    }
}

// WindCut: every 5 frames for m_count rounds, three wind blades (eight
// for 0x106, which also spin) swing over in a half circle from the owner
// to the target, each tilted another 90 (45) degrees around the line
// between them; m_marks[] keeps the frame each round lands, when the
// owner gets message 0x3C.
void CArcturusEffect::WindCut()
{
    int iv;

    m_point = m_owner->m_pos;
    if (m_tick % 5 == 0 && m_tick < m_count * 5) {
        CMatrix mat;
        CEffectPrimitive* prim;
        int n = 3;
        float rollm = -90.0f;
        float rollAdd = 90.0f;
        float rollStept = 0;
        CVector axis2;
        int j;

        if (m_id == 0x106) {
            n = 8;
            rollAdd = 45.0f;
            rollStept = 8.0f;
        }
        for (j = 0; j < n; j++) {
            prim = AddPrimitive(15);
            prim->m_pos = CVector(m_point.x, m_point.y - 5.0f, m_point.z);
            prim->m_base = prim->m_pos;
            prim->m_radius = prim->Distance2d(m_targetPos.x, m_targetPos.z) / 2.0f;
            prim->FaceTo(m_targetPos.x, m_targetPos.z);
            prim->m_yaw = prim->m_rot.y;
            prim->m_pitch = 0;
            prim->m_pitchStep = 5.0f;
            prim->m_roll = rollm;
            prim->m_rollStep = rollStept;
            prim->m_lifetime = (int)(180.0f / prim->m_pitchStep);
            m_marks[m_tick / 5] = m_tick + prim->m_lifetime;
            mat.SetRotationY(DegToRad(prim->m_yaw));
            mat.RotateX(DegToRad(prim->m_pitch));
            axis2.Rotate(mat, CVector(0, 0, prim->m_radius));
            prim->m_base -= axis2;
            prim->m_matrix = mat;
            axis2.Normalize();
            prim->m_axis[0] = axis2.x;
            prim->m_axis[1] = axis2.y;
            prim->m_axis[2] = axis2.z;
            prim->m_width = 5.0f;
            prim->m_length = 5.0f;
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xc0\xa9\xb5\xe5\xc4\xbf\xc5\xcd.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("wndecute.tga");
#endif
            prim->LockTextures();
            rollm += rollAdd;
        }
    }
    for (iv = 0; iv < 10; iv++) {
        if (m_tick == m_marks[iv])
            m_owner->Message(this, 0x3C, 0, 0, 0);
    }
}

// 0x108: Lightning with a forked end. The trunk is laid out and drawn
// like Lightning (step count in m_190); when it reaches the owner, who
// gets message 0x3C, eight forks of ten steps are laid out flat from it,
// two per quarter turn (40-80 degrees either side), and drawn one step
// every other frame, all eight together, m_count counting the steps.
void CArcturusEffect::Effect108()
{
    int k;
    int j;
    int i;
    CVector unused;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        m_trail[0].pos.Set(0, 0, 0);
        m_trail[0].yaw = (float)Rand(360);
        m_trail[0].pitch = (float)(Rand(20) + 70);
        m_trail[0].aim.SetRotationY(DegToRad(m_trail[0].yaw));
        m_trail[0].aim.RotateX(DegToRad(m_trail[0].pitch));
        m_trail[0].dir.Rotate(m_trail[0].aim, CVector(0, 0, 6.0f));
        for (i = 1; i < 10; i++) {
            m_trail[i].pos = m_trail[i - 1].pos + m_trail[i - 1].dir;
            m_trail[i].pitch = (Rand(60) - 30) + m_trail[0].pitch;
            m_trail[i].aim.SetRotationY(DegToRad(m_trail[0].yaw));
            m_trail[i].aim.RotateX(DegToRad(m_trail[i].pitch));
            m_trail[i].dir.Rotate(m_trail[i].aim, CVector(0, 0, 6.0f));
        }
        m_190 = 9;
    }
    if (m_tick % 2 == 0 && m_190 >= 0) {
        prim = AddPrimitive(16);
        prim->m_aim = m_trail[m_190].aim;
        prim->m_relPos = m_trail[m_190].pos;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_lifetime = 16;
        prim->m_width = 6.0f;
        prim->m_length = 6.0f;
        prim->m_fadeStart = prim->m_lifetime - 4;
        prim->m_texCount = 4;
        prim->m_frame = Rand(prim->m_texCount);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "01.tga");
        prim->m_textures[1] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "02.tga");
        prim->m_textures[2] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "03.tga");
        prim->m_textures[3] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "04.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("buge01.tga");
        prim->m_textures[1] = g_tgaTextures.Get("buge02.tga");
        prim->m_textures[2] = g_tgaTextures.Get("buge03.tga");
        prim->m_textures[3] = g_tgaTextures.Get("buge04.tga");
#endif
        prim->LockTextures();
        m_190--;
    }
    if (m_190 == 0) {
        m_190--;
        m_owner->Message(this, 0x3C, 0, 0, 0);
        j = 0;
        for (i = 0; i < 360; i += 90) {
            m_parts[j][0].pos.Set(0, 0, 0);
            m_parts[j][0].yaw = (float)(i + Rand(40) + 40);
            m_parts[j][0].aim.SetRotationY(DegToRad(m_parts[j][0].yaw));
            m_parts[j][0].dir.Rotate(m_parts[j][0].aim, CVector(0, 0, 6.0f));
            for (k = 1; k < 10; k++) {
                m_parts[j][k].pos = m_parts[j][k - 1].pos + m_parts[j][k - 1].dir;
                m_parts[j][k].yaw = m_parts[j][0].yaw + (Rand(60) - 30);
                m_parts[j][k].aim.SetRotationY(DegToRad(m_parts[j][k].yaw));
                m_parts[j][k].dir.Rotate(m_parts[j][k].aim, CVector(0, 0, 6.0f));
            }
            m_parts[j + 1][0].pos.Set(0, 0, 0);
            m_parts[j + 1][0].yaw = (float)(i + Rand(40) - 40);
            m_parts[j + 1][0].aim.SetRotationY(DegToRad(m_parts[j + 1][0].yaw));
            m_parts[j + 1][0].dir.Rotate(m_parts[j + 1][0].aim, CVector(0, 0, 6.0f));
            for (k = 1; k < 10; k++) {
                m_parts[j + 1][k].pos = m_parts[j + 1][k - 1].pos + m_parts[j + 1][k - 1].dir;
                m_parts[j + 1][k].yaw = m_parts[j + 1][0].yaw + (Rand(60) - 30);
                m_parts[j + 1][k].aim.SetRotationY(DegToRad(m_parts[j + 1][k].yaw));
                m_parts[j + 1][k].dir.Rotate(m_parts[j + 1][k].aim, CVector(0, 0, 6.0f));
            }
            j += 2;
        }
        m_count = 0;
    }
    if (m_tick % 2 == 0 && m_count <= 9) {
        for (i = 0; i < 8; i++) {
            prim = AddPrimitive(14);
            prim->m_matrix = m_parts[i][m_count].aim;
            prim->m_matrix.RotateZ(DegToRad(90.0f));
            prim->m_relPos = m_parts[i][m_count].pos;
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_lifetime = 16;
            prim->m_width = 6.0f;
            prim->m_length = 6.0f;
            prim->m_fadeStart = prim->m_lifetime - 4;
            prim->m_texCount = 4;
            prim->m_frame = Rand(prim->m_texCount);
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "01.tga");
            prim->m_textures[1] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "02.tga");
            prim->m_textures[2] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "03.tga");
            prim->m_textures[3] = g_tgaTextures.Get("\xb9\xf8\xb0\xb3" "04.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("buge01.tga");
            prim->m_textures[1] = g_tgaTextures.Get("buge02.tga");
            prim->m_textures[2] = g_tgaTextures.Get("buge03.tga");
            prim->m_textures[3] = g_tgaTextures.Get("buge04.tga");
#endif
            prim->LockTextures();
        }
        m_count++;
    }
}

// 0x10A: a pale yellow disc on the owner for the effect's lifetime and
// every other frame a "Particle7" speck 40 above it, 4-7 off centre,
// drifting downwards.
void CArcturusEffect::Effect10A()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(11);
        prim->m_flags = 0x20001;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_alphaMax = 200.0f;
        prim->m_alpha = 0;
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_alphaStep = prim->m_alphaMax / 10.0f;
        prim->m_radius = 10.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
    if (m_tick % 2 == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 0x20009;
        prim->m_pulse = 1;
        prim->m_1C4 = 1;
        prim->m_lifetime = 90;
        prim->m_fadeStart = prim->m_lifetime - 30;
        prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
        prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 4)));
        prim->m_relPos.y -= 40.0f;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_aim.SetRotationX(DegToRad(90.0f));
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 25.0f;
        prim->m_size = 0.8f;
        prim->m_speed = (Rand(25) + 25) / 100.0f;
        prim->m_sprName = "effect\\Ef_Particle7.spr";
        prim->m_resName = "effect\\Ef_Particle7.act";
        prim->StampCopies();
    }
}

// SnowBall: every other frame until 100 frames before the end, eight
// spinning snowballs fall at a steep slant from random spots 100 above
// the camera target; message 0x3C to the owner every 10 frames.
void CArcturusEffect::SnowBall()
{
    CEffectPrimitive* prim;
    C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
    int i;

    m_point = view->GetTarget();
    if (m_tick % 2 == 0 && m_tick < m_lifetime - 100) {
        for (i = 0; i < 8; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 5;
            prim->m_lifetime = 200;
            prim->m_relPos.x = (float)(Rand(300) - 100);
            prim->m_relPos.y = -100.0f;
            prim->m_relPos.z = (float)(Rand(200) - 100);
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationY(DegToRad(90.0f));
            prim->m_aim.RotateX(DegToRad(-65.0f));
            prim->m_yawStep = -10.0f;
            prim->m_speed = (Rand(150) + 100) / 100.0f;
            prim->m_sprName = "effect\\Ef_SnowBall.spr";
            prim->m_resName = "effect\\Ef_SnowBall.act";
            prim->StampCopies();
        }
    }
    if (m_tick % 10 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0x10D: at the start a column of thirty kind-12 rings up the owner,
// 2 apart from 60 below to the owner's feet, widest (about 20) at the
// bottom; message 0x3C to the owner every 10 frames.
void CArcturusEffect::Effect10D()
{
    float r0;
    int i;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        r0 = 0;
        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(12);
            prim->m_flags = 0x20008;
            prim->m_130 = 1;
            prim->m_lifetime = m_lifetime;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_1C4 = 1;
            prim->m_yawStep = 7.0f;
            prim->m_relPos = CVector(0, (float)(i * 2 - 60), 0);
            prim->m_pos = m_point + prim->m_relPos;
            r0 = 20.0f - i * 0.5f;
            r0 += (Rand(100) + 10.0f) / 100.0f;
            prim->m_farRadius = r0;
            prim->m_nearRadius = r0;
            prim->m_length = 4.0f;
            prim->m_wobble = -0.25f;
            prim->m_marks[0] = Rand(10) + 10;
            prim->m_alpha = 64.0f;
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
            prim->LockTextures();
        }
    }
    if (m_tick % 10 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0x10E: 0x10D's column of rings, a little wider (about 30 at the
// bottom) and less wobbly, plus thirty "Snow" flakes circling the owner
// 20-24 out at up to 60 high; message 0x3C to the owner every 40 frames.
void CArcturusEffect::Effect10E()
{
    CEffectPrimitive* prim;
    C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
    int i;
    float r0;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        r0 = 0;
        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(12);
            prim->m_flags = 0x20008;
            prim->m_130 = 1;
            prim->m_lifetime = m_lifetime;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_1C4 = 1;
            prim->m_yawStep = 7.0f;
            prim->m_relPos = CVector(0, (float)(i * 2 - 60), 0);
            prim->m_pos = m_point + prim->m_relPos;
            r0 = 30.0f - i * 0.5f;
            r0 += (Rand(100) + 10.0f) / 100.0f;
            prim->m_farRadius = r0;
            prim->m_nearRadius = r0;
            prim->m_length = 4.0f;
            prim->m_wobble = -0.15f;
            prim->m_marks[0] = Rand(10) + 10;
            prim->m_alpha = 64.0f;
            prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
            prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
            prim->LockTextures();
        }
        for (i = 0; i < 30; i++) {
            prim = AddPrimitive(6);
            prim->m_flags = 0x20001;
            prim->m_130 = 1;
            prim->m_lifetime = m_lifetime;
            prim->m_radius = (float)(Rand(5) + 20);
            prim->m_yaw = (float)Rand(360);
            prim->m_yawStep = 7.0f;
            prim->m_relPos.Set(0, (float)-Rand(60), 0);
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
            prim->m_size = 0.7f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 200.0f;
            prim->m_alphaStep = prim->m_alphaMax / 30.0f;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_sprName = "effect\\Ef_Snow.spr";
            prim->m_resName = "effect\\Ef_Snow.act";
            prim->StampCopies();
        }
    }
    if (m_tick % 40 == 0)
        m_owner->Message(this, 0x3C, 0, 0, 0);
}

// 0x3E8: five times, 10 frames apart, six rings of "Particle1" copies
// at 0-20 up the owner, each shrinking from 50 to nothing as it spins,
// the rings drifting towards height 7 (lower ones up, higher ones down).
void CArcturusEffect::Effect3E8()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick % 10 == 0 && m_tick < 50) {
        for (i = 0; i <= 20; i += 4) {
            prim = AddPrimitive(6);
            prim->m_flags = 1;
            prim->m_lifetime = 60;
            prim->m_fadeStart = prim->m_lifetime - 30;
            prim->m_relPos.Set(0, (float)-i, 0);
            prim->m_radius = 50.0f;
            prim->m_radiusStep = -(prim->m_radius / prim->m_lifetime);
            prim->m_yaw = (float)Rand(360);
            prim->m_yawStep = 4.5f;
            prim->m_vspeed = -(fabs(7.0f - i) / prim->m_lifetime);
            if (i > 7)
                prim->m_vspeed *= -1.0f;
            prim->m_aim.SetRotationY(DegToRad(prim->m_yaw));
            prim->m_orbit.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos + prim->m_orbit;
            prim->m_size = 1.4f;
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 30.0f;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 10;
            prim->StampCopies();
        }
    }
}

// 0x3E9: at the start four "Particle2" specks 6-9 from the owner,
// rising.
void CArcturusEffect::Effect3E9()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        for (i = 0; i < 4; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 0x20009;
            prim->m_1C4 = 1;
            prim->m_lifetime = 50;
            prim->m_fadeStart = 30;
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 6)));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationX(DegToRad(-90.0f));
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 25.0f;
            prim->m_speed = (Rand(25) + 25) / 100.0f;
            prim->m_sprName = "effect\\Ef_Particle2.spr";
            prim->m_resName = "effect\\Ef_Particle2.act";
            prim->StampCopies();
        }
    }
}

// 0x3EA: 0x3E9 with eight specks rising faster.
void CArcturusEffect::Effect3EA()
{
    CEffectPrimitive* prim;
    int i;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        for (i = 0; i < 8; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 0x20009;
            prim->m_1C4 = 1;
            prim->m_lifetime = 50;
            prim->m_fadeStart = 30;
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, (float)(Rand(4) + 6)));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_aim.SetRotationX(DegToRad(-90.0f));
            prim->m_alpha = 0;
            prim->m_alphaStep = prim->m_alphaMax / 25.0f;
            prim->m_speed = (Rand(50) + 50) / 100.0f;
            prim->m_sprName = "effect\\Ef_Particle2.spr";
            prim->m_resName = "effect\\Ef_Particle2.act";
            prim->StampCopies();
        }
    }
}

// 0x3F1: two puffs of action 0x22 of "system\Battle.spr" on the owner,
// one flying off at 90 degrees left and 75 up, the other right and 60
// up, both growing.
void CArcturusEffect::Effect3F1()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_lifetime = 25;
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_aim.SetRotationY(DegToRad(-90.0f));
        prim->m_aim.RotateX(DegToRad(75.0f));
        prim->m_speed = 0.15f;
        prim->m_size = 0.8f;
        prim->m_sizeStep = 0.5f / prim->m_lifetime;
        prim->m_alpha = 128.0f;
        prim->m_fadeStart = 10;
        prim->m_action = 0x22;
        prim->m_sprName = "system\\Battle.spr";
        prim->m_resName = "system\\Battle.act";
        prim->StampCopies();

        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_lifetime = 25;
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_aim.SetRotationY(DegToRad(90.0f));
        prim->m_aim.RotateX(DegToRad(60.0f));
        prim->m_speed = 0.15f;
        prim->m_size = 0.8f;
        prim->m_sizeStep = 0.5f / prim->m_lifetime;
        prim->m_alpha = 128.0f;
        prim->m_fadeStart = 10;
        prim->m_action = 0x22;
        prim->m_sprName = "system\\Battle.spr";
        prim->m_resName = "system\\Battle.act";
        prim->StampCopies();
    }
}

// HitFlash: for 25 frames, every fourth frame, three "Particle1" sparks
// 24-29 from the owner (5 above its origin) shooting back in towards it
// and slowing; on frame 25 an expanding, fading ring.
void CArcturusEffect::HitFlash()
{
    CEffectPrimitive* prim;
    int i;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    m_point = m_owner->m_pos;
    m_point.y -= 5.0f;
    if (m_tick % 4 == 0 && m_tick < 25) {
        for (i = 0; i < 3; i++) {
            prim = AddPrimitive(5);
            prim->m_flags = 1;
            prim->m_lifetime = 30;
            prim->m_radius = (float)(Rand(6) + 24);
            prim->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            prim->m_aim.RotateX(DegToRad((float)(Rand(60) + 15)));
            prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, prim->m_radius));
            prim->m_pos = m_point + prim->m_relPos;
            prim->m_speed = -0.85f;
            prim->m_accel = -(prim->m_speed / prim->m_lifetime) * 1.1f;
            prim->m_size = (Rand(30) + 30) / 100.0f;
            prim->m_alpha = 0;
            prim->m_alphaMax = 150.0f;
            prim->m_alphaStep = prim->m_alphaMax / 10.0f;
            prim->m_fadeStart = 15;
            prim->m_fadeRate = 2.0f;
            prim->m_sprName = "effect\\Ef_Particle1.spr";
            prim->m_resName = "effect\\Ef_Particle1.act";
            prim->m_copyCount = 20;
            prim->StampCopies();
        }
    }
    if (m_tick == 25) {
        prim = AddPrimitive(3);
        prim->m_lifetime = 25;
        prim->m_radius = 20.0f;
        prim->m_segStep = 10.0f;
        prim->m_size = 20.0f;
        prim->m_radiusStep = 7.0f;
        prim->m_sizeStep = -(prim->m_size / prim->m_lifetime);
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
    }
}

// 0x3F9: message 0x3C to the owner, then a pale yellow disc spreading on
// the ground under it, slowing, fading over 50 frames; the screen shakes
// on every other frame.
void CArcturusEffect::Effect3F9()
{
    CVector unused;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        m_owner->Message(this, 0x3C, 0, 0, 0);
        prim = AddPrimitive(11);
        prim->m_lifetime = 50;
        prim->m_pos = m_point;
        prim->m_pitch = 90.0f;
        prim->m_aim.SetRotationX(DegToRad(prim->m_pitch));
        prim->m_radiusStep = 3.0f;
        prim->m_1E8 = -(prim->m_radiusStep / prim->m_lifetime) / 1.5f;
        prim->m_size = 7.5f;
        prim->m_alphaStep = -(prim->m_alpha / prim->m_lifetime);
        prim->m_red = 236;
        prim->m_green = 233;
        prim->m_blue = 174;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "1.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa1.tga");
#endif
        prim->LockTextures();
        prim->m_copyCount = 5;
        prim->StampCopies();
    }
    if (m_tick % 2 == 0)
        Shake(3);
}

// 0x3F4: three "jpsi-para" rings round the owner for 120 frames, of
// growing width and spin.
void CArcturusEffect::Effect3F4()
{
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        prim = AddPrimitive(12);
        prim->m_130 = 1;
        prim->m_flags = 0x20005;
        prim->m_lifetime = 120;
        prim->m_fadeStart = 100;
        prim->m_marks[0] = 20;
        prim->m_marks[1] = 60;
        prim->m_pos = m_point;
        prim->m_yawStep = 3.0f;
        prim->m_farRadius = 4.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 120.0f / prim->m_marks[0];
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-para.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_130 = 1;
        prim->m_flags = 0x20005;
        prim->m_lifetime = 120;
        prim->m_fadeStart = 100;
        prim->m_marks[0] = 20;
        prim->m_marks[1] = 60;
        prim->m_pos = m_point;
        prim->m_yawStep = 3.5f;
        prim->m_farRadius = 6.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 20.0f / prim->m_marks[0];
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-para.tga");
#endif
        prim->LockTextures();

        prim = AddPrimitive(12);
        prim->m_130 = 1;
        prim->m_flags = 0x20005;
        prim->m_lifetime = 120;
        prim->m_fadeStart = 100;
        prim->m_marks[0] = 20;
        prim->m_marks[1] = 60;
        prim->m_pos = m_point;
        prim->m_yawStep = 4.0f;
        prim->m_farRadius = 8.0f;
        prim->m_nearRadius = 4.0f;
        prim->m_lengthStep = 10.0f / prim->m_marks[0];
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xc1\xa2\xbd\xc3-\xc6\xc4\xb6\xfb.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("jpsi-para.tga");
#endif
        prim->LockTextures();
    }
}

// 0x3F2: a screen-space effect at the owner: one ring of radius 50, 20
// up, fading in over 15 frames and out over the last 15.
void CArcturusEffect::Effect3F2()
{
    CEffectPrimitive* prim;

    m_pos.x = (float)m_owner->m_screenX;
    m_pos.y = (float)m_owner->m_screenY;
    if (m_tick == 0) {
        prim = AddPrimitive(3);
        prim->m_relPos.Set(0, -20.0f, 0);
        prim->m_flags = 1;
        prim->m_lifetime = 30;
        prim->m_fadeStart = prim->m_lifetime - 15;
        prim->m_130 = 1;
        prim->m_radius = 50.0f;
        prim->m_segStep = 10.0f;
        prim->m_alpha = 0;
        prim->m_alphaMax = 128.0f;
        prim->m_alphaStep = prim->m_alphaMax / 15.0f;
        prim->m_textures = new CTexture*[prim->m_texCount];
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        prim->m_textures[0] = g_tgaTextures.Get("\xbe\xcb\xc6\xc4" "3.tga");
#else
        prim->m_textures[0] = g_tgaTextures.Get("alpa3.tga");
#endif
        prim->LockTextures();
    }
}

// 0x3FF (shared by 0x400-0x406 through the table): the sprite named in
// table C, 5 above the owner for the effect's lifetime, at the effect's
// scale and tint. It grows to four times its size over its life; 0x402-
// 0x406 instead start growing by 0.25 a frame and slow to a stop.
void CArcturusEffect::Effect3FF()
{
    CEffectPrimitive* prim;
    char fname[128];

    if (m_tick == 0) {
        prim = AddPrimitive(5);
        prim->m_flags = 1;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_relPos.Set(0, -5.0f, 0);
        prim->m_pos = m_point - prim->m_relPos;
        prim->m_size = m_scale;
        if (m_id == 0x402 || m_id == 0x403 || m_id == 0x404 || m_id == 0x405 || m_id == 0x406) {
            prim->m_sizeStep = 0.25f;
            prim->m_20C = -(prim->m_sizeStep / prim->m_lifetime);
        } else {
            prim->m_sizeStep = prim->m_size * 3.0f / prim->m_lifetime;
        }
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 30.0f;
        prim->m_red = m_red;
        prim->m_green = m_green;
        prim->m_blue = m_blue;
        prim->m_fadeStart = prim->m_lifetime - 30;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableC[m_id - 1000].name);
        strcat(fname, ".spr");
        prim->m_sprName = fname;
        memset(fname, 0, sizeof(fname));
        strcpy(fname, "effect\\");
        strcat(fname, g_effectTableC[m_id - 1000].name);
        strcat(fname, ".act");
        prim->m_resName = fname;
        prim->m_copyCount = g_effectTableC[m_id - 1000].copies;
        prim->StampCopies();
    }
}

// ShieldFlash: the sprite named in table C, just in front of the owner
// (5 forward, 5 up) for the effect's lifetime; the action is the owner's
// facing relative to the camera, snapped to a quarter turn (0-3).
void CArcturusEffect::ShieldFlash()
{
    char name[64];
    int dir;
    CEffectPrimitive* prim;

    m_point = m_owner->m_pos;
    if (m_tick == 0) {
        C3dView* view0 = (C3dView*)g_gameFrame->CFrame::GetView();
        dir = (int)SnapFacing((int)(360.0f - view0->GetYaw() + m_owner->m_rot.y));
        if (dir > 360)
            dir -= 360;
        prim = AddPrimitive(5);
        prim->m_flags = 0x20020;
        prim->m_130 = 1;
        prim->m_lifetime = m_lifetime;
        prim->m_aim.SetRotationY(DegToRad(m_owner->m_rot.y));
        prim->m_relPos.Rotate(prim->m_aim, CVector(0, 0, -5.0f));
        prim->m_relPos.y -= 5.0f;
        prim->m_pos = m_point + prim->m_relPos;
        prim->m_size = 1.5f;
        prim->m_alpha = 0;
        prim->m_alphaStep = prim->m_alphaMax / 15.0f;
        prim->m_fadeStart = prim->m_lifetime - 15;
        memset(name, 0, sizeof(name));
        strcpy(name, "effect\\");
        strcat(name, g_effectTableC[m_id - 1000].name);
        strcat(name, ".spr");
        prim->m_sprName = name;
        memset(name, 0, sizeof(name));
        strcpy(name, "effect\\");
        strcat(name, g_effectTableC[m_id - 1000].name);
        strcat(name, ".act");
        prim->m_resName = name;
        prim->m_action = dir / 90;
        prim->StampCopies();
    }
}

// 0x401: at the start five of the eight "gideon_pieces" sprites burst
// from the owner, flying out and up, slowing and falling back.
void CArcturusEffect::Effect401()
{
    char spr[64];
    char act[64];
    CEffectPrimitive* part;
    int i;
    int n;

    if (m_tick == 0) {
        for (i = 0; i < 5; i++) {
            part = AddPrimitive(8);
            part->m_aim.SetRotationY(DegToRad((float)Rand(360)));
            part->m_relPos.Rotate(part->m_aim, CVector(0, 0, 2.5f));
            part->m_pos = m_point + part->m_relPos;
            part->m_lifetime = Rand(39) + 6;
            part->m_speed = (Rand(90) + 50) / 100.0f;
            part->m_accel = -(part->m_speed / part->m_lifetime);
            part->m_vspeed = -((Rand(190) + 60) / 100.0f);
            part->m_gravity = -(part->m_vspeed / part->m_lifetime * 4.0f);
            part->m_size = (Rand(100) + 30) / 100.0f;
            n = Rand(8) + 1;
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            sprintf(spr, "effect\\\xb1\xe2\xb5\xa5\xbf\xc2_\xc2\xc9\xb0\xa1\xb8\xae%d.spr", n);
            sprintf(act, "effect\\\xb1\xe2\xb5\xa5\xbf\xc2_\xc2\xc9\xb0\xa1\xb8\xae%d.act", n);
#else
            sprintf(spr, "effect\\gideon_pieces%d.spr", n);
            sprintf(act, "effect\\gideon_pieces%d.act", n);
#endif
            part->m_sprName = spr;
            part->m_resName = act;
            part->StampCopies();
        }
    }
}

// One frame. Run the worker for the id
// (0xD1 does nothing, an unknown id is reported), then count
// the frame; false (remove the effect) at the end of its lifetime or
// when it has no owner.
bool CArcturusEffect::Update()
{
    if (m_owner == 0)
        return false;
    switch (m_id) {
    case 0xD1:
        break;
    case 0x0:
    case 0x1:
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x5:
    case 0x6:
    case 0x7:
    case 0x8:
    case 0x9:
    case 0xA:
    case 0xB:
    case 0xC:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x16:
    case 0x17:
    case 0x18:
    case 0x19:
    case 0x1A:
    case 0x1B:
    case 0x1C:
    case 0x1D:
    case 0x1E:
    case 0x1F:
    case 0x20:
    case 0x21:
    case 0x22:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x34:
    case 0x35:
    case 0x36:
    case 0x37:
    case 0x38:
    case 0x39:
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x3F:
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
    case 0x44:
    case 0x45:
    case 0x46:
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4A:
    case 0x4B:
    case 0x4C:
    case 0x4D:
    case 0x4E:
    case 0x4F:
    case 0x50:
    case 0x51:
    case 0x52:
    case 0x53:
    case 0x54:
    case 0x55:
    case 0x56:
    case 0x57:
    case 0x58:
    case 0x59:
    case 0x5A:
    case 0x5B:
    case 0x5C:
    case 0x5D:
    case 0x5E:
    case 0x5F:
    case 0x60:
    case 0x61:
    case 0x62:
    case 0x63:
    case 0x64:
    case 0x65:
        ItemSprite();
        break;
    case 0x7D0:
    case 0x7D1:
    case 0x7D2:
    case 0x7D3:
    case 0x7D4:
        MonsterSprite();
        break;
    case 0xD2:
    case 0xE3:
    case 0xF1:
    case 0x102:
        Effect0D2();
        break;
    case 0xDE:
    case 0xE6:
    case 0xEA:
    case 0xEB:
    case 0xED:
    case 0x10B:
        NamedSpriteB();
        break;
    case 0x3EB:
    case 0x3EC:
    case 0x3ED:
    case 0x3EE:
    case 0x3EF:
    case 0x3F0:
    case 0x3FD:
    case 0x3FE:
    case 0x400:
    case 0x41D:
    case 0x420:
    case 0x421:
    case 0x422:
    case 0x423:
    case 0x424:
    case 0x425:
    case 0x426:
    case 0x427:
    case 0x428:
    case 0x429:
    case 0x42A:
    case 0x42B:
    case 0x42C:
    case 0x42D:
    case 0x42E:
    case 0x42F:
    case 0x430:
    case 0x431:
        NamedSpriteC();
        break;
    case 0xD7:
    case 0xD9:
    case 0xDB:
    case 0xDC:
    case 0x3F5:
    case 0x3F6:
        Aura();
        break;
    case 0x3F7:
    case 0x3F8:
        Effect3F7();
        break;
    case 0xCA:
        Effect0CA();
        break;
    case 0xCB:
        Effect0CB();
        break;
    case 0xCC:
        Effect0CC();
        break;
    case 0xCD:
        Effect0CD();
        break;
    case 0xCE:
        Effect0CE();
        break;
    case 0xCF:
        Effect0CF();
        break;
    case 0xD0:
        Effect0D0();
        break;
    case 0xD3:
        Effect0D3();
        break;
    case 0xD4:
        Effect0D4();
        break;
    case 0xD5:
    case 0x41E:
        Shake(0);
        break;
    case 0xD6:
    case 0x41F:
        Shake(3);
        break;
    case 0xD8:
        Explosion();
        break;
    case 0xDA:
        Effect0DA();
        break;
    case 0xDF:
        Effect0DF();
        break;
    case 0xE0:
    case 0xE1:
        Comet();
        break;
    case 0xE2:
        Effect0E2();
        break;
    case 0xE4:
    case 0xE5:
        Fire();
        break;
    case 0xE7:
        Effect0E7();
        break;
    case 0xE8:
        Effect0E8();
        break;
    case 0xE9:
        Effect0E9();
        break;
    case 0xEF:
        Effect0EF();
        break;
    case 0xF2:
        Effect0F2();
        break;
    case 0xF3:
        Effect0F3();
        break;
    case 0xF4:
        Effect0F4();
        break;
    case 0xF5:
        Effect0F5();
        break;
    case 0xF6:
        Effect0F6();
        break;
    case 0xF7:
        Effect0F7();
        break;
    case 0xF8:
    case 0xF9:
        Effect0F8();
        break;
    case 0xFA:
        Effect0FA();
        break;
    case 0xFB:
        Snow();
        break;
    case 0xFC:
        Effect0FC();
        break;
    case 0xFD:
        Effect0FD();
        break;
    case 0xFE:
        Effect0FE();
        break;
    case 0xFF:
        Effect0FF();
        break;
    case 0x100:
        Cross();
        break;
    case 0x101:
        Effect101();
        break;
    case 0x103:
    case 0x107:
        Lightning();
        break;
    case 0x104:
    case 0x105:
    case 0x106:
        WindCut();
        break;
    case 0x108:
        Effect108();
        break;
    case 0x10A:
        Effect10A();
        break;
    case 0x10C:
        SnowBall();
        break;
    case 0x10D:
        Effect10D();
        break;
    case 0x10E:
        Effect10E();
        break;
    case 0x3E8:
        Effect3E8();
        break;
    case 0x3E9:
        Effect3E9();
        break;
    case 0x3EA:
        Effect3EA();
        break;
    case 0x3F1:
        Effect3F1();
        break;
    case 0x3F3:
        HitFlash();
        break;
    case 0x3F9:
        Effect3F9();
        break;
    case 0x3F4:
        Effect3F4();
        break;
    case 0x3F2:
        Effect3F2();
        break;
    case 0x407:
    case 0x408:
    case 0x409:
    case 0x40A:
    case 0x40B:
    case 0x40C:
    case 0x40D:
    case 0x40E:
    case 0x40F:
    case 0x410:
    case 0x411:
    case 0x412:
    case 0x413:
    case 0x414:
    case 0x415:
    case 0x416:
    case 0x417:
    case 0x418:
    case 0x419:
    case 0x41A:
    case 0x41B:
    case 0x41C:
        ShieldFlash();
        break;
    case 0x401:
        Effect401();
        break;
    case 0x3FF:
    case 0x402:
    case 0x403:
    case 0x404:
    case 0x405:
    case 0x406:
        Effect3FF();
        break;
    case 0x3FA:
    case 0x3FB:
    case 0x3FC:
        Effect3FA();
        break;
    default:
        ShowError("Invalid Effect Id");
        Trace(m_id);
        break;
    }
    m_tick++;
    if (m_tick >= m_lifetime)
        return false;
    return true;
}

// 0x273B, a child primitive is going away: drop it from the
// list; 0x273C, the owner is going away: forget it.
void CArcturusEffect::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x273B:
        {
            std::list<CEffectPrimitive*>::iterator it = m_prims.begin();
            while (it != m_prims.end())
            {
                if (*it == (CEffectPrimitive*)sender)
                {
                    m_prims.erase(it);
                    break;
                }
                it++;
            }
        }
        break;
    case 0x273C:
        m_owner = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

// A new child primitive of `kind`, attached and listed.
CEffectPrimitive* CArcturusEffect::AddPrimitive(int kind)
{
    CEffectPrimitive* prim = new CEffectPrimitive;
    prim->Attach(this, kind);
    m_prims.push_back(prim);
    return prim;
}

// Start effect `id` on `owner`: the owner's screen and world
// position, its facing, the lifetime and scale from the id's table
// record, the per-id set-up, then the id's sound.
void CArcturusEffect::Init(CArcturusActor* owner, int id)
{
    m_id = id;
    m_owner = owner;
    m_pos.x = (float)owner->m_screenX;
    m_pos.y = (float)owner->m_screenY;
    m_point = owner->m_pos;
    m_facing = m_owner->m_rot.y;
    if (m_id >= 202 && m_id < 1000) {
        m_lifetime = g_effectTableB[m_id - 202].lifetime;
        m_scale = g_effectTableB[m_id - 202].scale;
    } else if (m_id >= 1000 && m_id < 2000) {
        m_lifetime = g_effectTableC[m_id - 1000].lifetime;
        m_scale = g_effectTableC[m_id - 1000].scale;
    } else if (m_id >= 2000) {
        m_lifetime = g_effectTableA[m_id - 2000].lifetime;
        m_scale = g_effectTableA[m_id - 2000].scale;
    }
    switch (m_id) {
    case 0x44:
    case 0xEA:
    case 0xEB:
    case 0xED:
    case 0x3EB:
    case 0x3EC:
    case 0x3ED:
    case 0x3EE:
    case 0x420:
    case 0x421:
    case 0x422:
    case 0x423:
    case 0x424:
    case 0x425:
    case 0x426:
    case 0x427:
    case 0x428:
    case 0x429:
    case 0x42A:
    case 0x42B:
    case 0x42C:
    case 0x7D0:
    case 0x7D4:
        m_followFacing = true;
        break;
    case 0x42D:
    case 0x42E:
    case 0x42F:
    case 0x430:
    case 0x431:
        m_followFacing = true;
        m_flags = 0;
        break;
    case 0xD5:
    case 0x41E:
        m_shake = 1;
        break;
    case 0xD6:
    case 0x41F:
        m_shake = 10;
        break;
    case 0xDF:
    case 0x3F9:
        m_shake = 10;
        break;
    case 0xE0:
        m_scale = (float)(Rand(100) + 30) / 100.0f;
        break;
    case 0xE1:
        m_scale = (float)(Rand(200) + 130) / 100.0f;
        break;
    case 0xE4:
        m_targetPos = m_owner->m_pos + CVector(40.0f, -120.0f, 0.0f);
        m_count = 1;
        break;
    case 0xE5:
        m_targetPos = m_owner->m_pos + CVector(40.0f, -120.0f, 0.0f);
        m_count = 5;
        break;
    case 0xF8:
        m_count = 1;
        break;
    case 0xF9:
    case 0x105:
    case 0x107:
        m_count = 5;
        break;
    case 0x103:
    case 0x104:
    case 0x106:
        m_count = 1;
        break;
    case 0x108:
        m_count = 10;
        break;
    case 0xD7:
        m_red = 255;
        m_green = 30;
        m_blue = 30;
        break;
    case 0xD9:
        m_red = 30;
        m_green = 255;
        m_blue = 30;
        break;
    case 0xDC:
        m_red = 30;
        m_green = 30;
        m_blue = 30;
        break;
    case 0x3F5:
        m_red = 140;
        m_green = 52;
        m_blue = 158;
        break;
    case 0x3F6:
        m_red = 90;
        m_green = 90;
        m_blue = 90;
        break;
    case 0xD2:
        m_red = 30;
        m_green = 255;
        m_blue = 30;
        break;
    case 0xE3:
        m_red = 255;
        m_green = 30;
        m_blue = 30;
        break;
    case 0xF1:
        m_red = 125;
        m_green = 219;
        m_blue = 255;
        break;
    case 0x102:
        m_red = 236;
        m_green = 233;
        m_blue = 174;
        break;
    case 0x3F7:
        m_red = 140;
        m_green = 52;
        m_blue = 158;
        break;
    case 0x3FC:
        m_red = 140;
        m_green = 52;
        m_blue = 158;
        break;
    }
    switch (m_id) {
    case 0xCA:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc5\xb8\xb0\xdd" "1.wav");
#else
        PlayWave("takk1.wav");
#endif
        break;
    case 0xCB:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc5\xb8\xb0\xdd" "2.wav");
#else
        PlayWave("takk2.wav");
#endif
        break;
    case 0xCC:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc1\xb9\xb6\xf3\xbd\xea\xb0\xd4\xb8\xc2\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("zorasegemtnncwri.wav");
#endif
        break;
    case 0xCD:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb0\xf8\xb0\xdd_\xc4\xae_\xb4\xdc\xb5\xb5\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("attk_sw_sodocwri.wav");
#endif
        break;
    case 0xCE:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xbe\xee.wav");
#else
        PlayWave("rmee.wav");
#endif
        break;
    case 0xD5:
    case 0xD6:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc1\xf6\xc1\xf8\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("jijncwri.wav");
#endif
        break;
    case 0xD3:
    case 0xD4:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb1\xe2\xb8\xf0\xc0\xbd.wav");
#else
        PlayWave("gimoum.wav");
#endif
        break;
    case 0xD8:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb6\xa5\xbf\xa1\xbc\xad \xb9\xba\xb0\xa1 \xc6\xf8\xc6\xc8\xc7\xcf\xb4\xc2 \xbc\xd2\xb8\xae" "1.wav");
#else
        PlayWave("eteese moga pkardooo cwri1.wav");
#endif
        break;
    case 0xE7:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xd2\xb0\xf8\xbf\xc3\xb6\xf3\xbf\xc8.wav");
#else
        PlayWave("frkoolraom.wav");
#endif
        break;
    case 0xE8:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xd2\xb6\xb3\xbe\xee\xc1\xf6\xb4\xc2\xbc\xd2\xb8\xae" "4.wav");
#else
        PlayWave("frtleejinncwri4.wav");
#endif
        break;
    case 0xEF:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xd2\xb6\xb3\xbe\xee\xc1\xf6\xb4\xc2\xbc\xd2\xb8\xae" "5.wav");
#else
        PlayWave("frtleejinncwri5.wav");
#endif
        break;
    case 0xFC:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb9\xe6\xbe\xee\xb7\xc2\xbf\xc3\xb6\xf3\xb0\xa1\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("rmeerkolraganncwri.wav");
#endif
        break;
    case 0xFA:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xf1.wav");
#else
        PlayWave("bi.wav");
#endif
        break;
    case 0xFD:
    case 0xFE:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb1\xe2\xb8\xf0\xc0\xbd.wav");
#else
        PlayWave("gimoum.wav");
#endif
        break;
    case 0xFB:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb4\xab\xba\xb8\xb6\xf3" "2.wav");
#else
        PlayWave("nubora2.wav");
#endif
        break;
    case 0x10D:
    case 0x10E:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xbd\xc9\xc7\xd1\xb9\xd9\xb6\xf7.wav");
#else
        PlayWave("smhabarr.wav");
#endif
        break;
    case 0xD2:
    case 0xE3:
    case 0xF1:
    case 0x102:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xbd\xc3\xb5\xbf" "1.wav");
#else
        PlayWave("mabpsido1.wav");
#endif
        break;
    case 0x103:
    case 0x107:
    case 0x108:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc7\xc3\xb6\xf3\xc1\xee\xb8\xb6" "3.wav");
#else
        PlayWave("flrazzma3.wav");
#endif
        break;
    case 0x3F3:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xba\xfb\xc0\xcc\xb8\xf0\xc0\xcc\xb4\xc2\xbc\xd2\xb8\xae.wav");
#else
        PlayWave("btiimoiinncwri.wav");
#endif
        break;
    case 0x3F4:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xb8\xb6\xb9\xfd\xbd\xc3\xb5\xbf" "2.wav");
#else
        PlayWave("mabpsido2.wav");
#endif
        break;
    case 0x407:
    case 0x408:
    case 0x409:
    case 0x40A:
    case 0x40B:
    case 0x40C:
    case 0x40D:
    case 0x40E:
    case 0x40F:
    case 0x410:
    case 0x411:
    case 0x412:
    case 0x413:
    case 0x414:
    case 0x415:
    case 0x416:
    case 0x417:
    case 0x418:
    case 0x419:
    case 0x41A:
    case 0x41B:
    case 0x41C:
        if (Rand(2) == 0)
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb9\xe6\xbe\xee_\xb4\xdc\xb4\xdc\xc7\xd1\xb9\xb0\xb0\xc7" "2.wav");
#else
            PlayWave("rmee_dadahawtgn2.wav");
#endif
        else
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
            PlayWave("\xb9\xe6\xbe\xee_\xb5\xd0\xc5\xb9\xc7\xd1\xb9\xb0\xb0\xc7.wav");
#else
            PlayWave("rmee_dntkhawtgn.wav");
#endif
        break;
    case 0x3FA:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc8\xad\xbf\xb0\xb0\xe8\xb7\xce\xb8\xc2\xbe\xd2\xc0\xbb\xb6\xa7" "2.wav");
#else
        PlayWave("hawmkeromtatulde2.wav");
#endif
        break;
    case 0x3FB:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc7\xc3\xb6\xf3\xc1\xee\xb8\xb6" "3.wav");
#else
        PlayWave("flrazzma3.wav");
#endif
        break;
    case 0x401:
#if defined(ARC_RELEASE_CHINA) || defined(ARC_FAMILY_2001)
        PlayWave("\xc0\xcc\xb5\xbf_\xb3\xa2\xbf\xa1\xbf\xa2.wav");
#else
        PlayWave("move_kieexx.wav");
#endif
        break;
    }
}

// A blank primitive: everything zero, opaque white, 100 frames
// of life, one texture, one copy, 4 ticks a frame, no marks.
CEffectPrimitive::CEffectPrimitive()
{
    m_kind = 0;
    m_flags = 0;
    m_130 = 0;
    m_pulse = 0;
    m_parent = 0;
    m_1C4 = 0;
    m_tick = 0;
    m_radius = 0;
    m_minRadius = 0;
    m_segStep = 30.0f;
    m_rot.y = 0;
    m_size = 1.0f;
    m_nearRadius = 0;
    m_farRadius = 0;
    m_length = 0;
    m_speed = 0;
    m_sizeStep = 0;
    m_radiusStep = 0;
    m_wobble = 0;
    m_yawStep = 0;
    m_pitchStep = 0;
    m_rollStep = 0;
    m_widthStep = 0;
    m_lengthStep = 0;
    m_alphaStep = 0;
    m_vspeed = 0;
    m_accel = 0;
    m_20C = 0;
    m_1E8 = 0;
    m_gravity = 0;
    m_2C8 = 0;
    m_2CC = 0;
    m_wobbleStep = 0;
    m_1F4 = 0;
    m_200 = 0;
    m_orbit.Set(0, 0, 0);
    m_relPos.Set(0, 0, 0);
    m_268.Set(0, 0, 0);
    m_yaw = 0;
    m_pitch = 0;
    m_roll = 0;
    m_lifetime = 100;
    m_delay = -1;
    m_fadeStart = -1;
    m_colour = 0xFFFFFFFF;
    m_alpha = 255.0f;
    m_red = 255;
    m_green = 255;
    m_blue = 255;
    m_fadeRate = 1.0f;
    m_alphaMax = 255.0f;
    m_alphaMin = 0;
    m_1D4 = 1;
    m_copyCount = 1;
    m_frameTicks = 4;
    m_action = 0;
    m_frame = 0;
    m_texCount = 1;
    m_textures = 0;
    for (int i = 0; i < 10; i++)
        m_marks[i] = -1;
    m_aim.SetIdentity();
    m_matrix.SetIdentity();
}

// Give the textures back and tell the parent this primitive
// is gone (0x273B).
CEffectPrimitive::~CEffectPrimitive()
{
    if (m_textures) {
        for (int i = 0; i < m_texCount; i++)
            g_tgaTextures.Unlock(m_textures[i]);
        delete[] m_textures;
#if !defined(ARC_FAMILY_2001)
        // The 2001 family does not store NULL after the delete.
        m_textures = 0;
#endif
    }
    if (m_parent)
        m_parent->Message(this, 0x273B, 0, 0, 0);
}

// Slot 10: follow the parent (kinds 0-1 by the orbit offset,
// 2-3 directly), face the camera (flag 0x10) and pick the sprite
// direction from the owner's facing (flag 0x20).
void CEffectPrimitive::Slot10()
{
    switch (m_kind) {
    case 0:
    case 1:
        m_base = m_parent->m_pos;
        m_pos.x = m_base.x + m_orbit.x;
        m_pos.y = m_base.y + m_orbit.y;
        break;
    case 2:
    case 3:
        m_pos = m_parent->m_pos;
        break;
    }
    if (m_flags & 0x10) {
        C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
        m_rot.y = view->GetYaw() - m_parent->m_facing;
    }
    if (m_flags & 0x20) {
        int angle;
        C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
        angle = (int)m_parent->SnapFacing((int)(360.0f - view->GetYaw() + m_parent->m_owner->m_rot.y));
        if (angle > 360)
            angle -= 360;
        m_action = angle / 90;
    }
}

// The next sprite frame every m_frameTicks ticks, wrapping at
// the action's frame count.
void CEffectPrimitive::AdvanceFrame()
{
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    if (m_tick % m_frameTicks == 0)
        m_frame++;
    m_frame %= act->GetFrameCount(m_action);
}

// The alpha: bounce between 64 and the maximum while pulsing,
// fade out over what is left of the parent's life (once) or from
// m_fadeStart, clamp, and rebuild the ARGB colour.
void CEffectPrimitive::UpdateAlpha()
{
    if (m_pulse) {
        if (m_alphaStep < 0) {
            if (m_alpha <= 64.0f)
                m_alphaStep *= -1.0f;
        } else {
            if (m_alpha >= m_alphaMax)
                m_alphaStep *= -1.0f;
        }
    }
    if (m_130 == 0 && m_lifetime - m_tick > m_parent->m_lifetime - m_parent->m_tick) {
        m_130 = 1;
        m_pulse = 0;
        m_alphaStep = -(m_alpha / (m_parent->m_lifetime - m_parent->m_tick));
    }
    if (m_tick == m_fadeStart) {
        m_pulse = 0;
        m_alphaStep = -(m_alpha / (m_lifetime - m_tick)) * m_fadeRate;
    }
    m_alpha += m_alphaStep;
    m_alpha = m_alpha < m_alphaMin ? m_alphaMin : m_alpha;
    m_alpha = m_alpha > m_alphaMax ? m_alphaMax : m_alpha;
    m_colour = ((int)m_alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
}

// Shift the copies one place down the trail (each fainter and
// smaller by its place) and put the primitive's current state in copy 0.
void CEffectPrimitive::Trail()
{
    int it;
    float step;
    for (it = m_copyCount - 1; it > 0; it--) {
        m_copies[it].pos = m_copies[it - 1].pos;
        m_copies[it].corners[0] = m_copies[it - 1].corners[0];
        m_copies[it].corners[1] = m_copies[it - 1].corners[1];
        m_copies[it].corners[2] = m_copies[it - 1].corners[2];
        m_copies[it].corners[3] = m_copies[it - 1].corners[3];
        m_copies[it].radius = m_copies[it - 1].radius;
        m_copies[it].angle = m_copies[it - 1].angle;
        m_copies[it].aim = m_copies[it - 1].aim;
        step = m_alpha / m_copyCount;
        m_copies[it].alpha = (int)(m_alpha - it * step);
        m_copies[it].colour = (m_copies[it].alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
        step = m_size / m_copyCount;
        m_copies[it].size = m_size - it * step / 2.0f;
    }
    m_copies[0].pos = m_pos;
    m_copies[0].corners[0] = m_corners[0];
    m_copies[0].corners[1] = m_corners[1];
    m_copies[0].corners[2] = m_corners[2];
    m_copies[0].corners[3] = m_corners[3];
    m_copies[0].radius = m_radius;
    m_copies[0].size = m_size;
    m_copies[0].angle = m_yaw;
    m_copies[0].aim = m_aim;
    m_copies[0].alpha = (int)m_alpha;
    m_copies[0].colour = (m_copies[0].alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
}

// Kind 0, a mote flying out along the yaw: speed and size
// grow, the orbit moves along the yaw in the x/y plane.
void CEffectPrimitive::Update0()
{
    m_speed += m_accel;
    m_size += m_sizeStep;
    m_orbit.x += m_speed * cos(DegToRad(m_yaw));  // compound form: RotP 0x490E7D (PP compiler); DVD/China code is the same either way
    m_orbit.y -= m_speed * sin(DegToRad(m_yaw));
    m_pos.x = m_base.x + m_orbit.x;
    m_pos.y = m_base.y + m_orbit.y;
    UpdateAlpha();
    AdvanceFrame();
}

// Kind 1, a streak: width and length grow, the width step
// turns round at the first mark, and the orbit moves along the yaw
// (sine for x here, cosine for y).
void CEffectPrimitive::Update1()
{
    m_width += m_widthStep;
    m_length += m_lengthStep;
    if (m_tick == m_marks[0])
        m_widthStep *= -1.0f;
    m_orbit.x += m_speed * sin(DegToRad(m_yaw));  // compound form: RotP 0x490F7C (PP compiler); DVD/China code is the same either way
    m_orbit.y -= m_speed * cos(DegToRad(m_yaw));
    m_pos.x = m_base.x + m_orbit.x;
    m_pos.y = m_base.y + m_orbit.y;
}

// Kind 5, a sprite following the parent's point: once the
// delay has run (flag 1) it flies along the aim, flag 8 adds a random
// drift, flag 4 kills it under the ground, flags 0x10 and 0x20 face
// the camera as in Slot10, and the relative point is turned by the
// owner's yaw and lowered.
bool CEffectPrimitive::Update5()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    if ((m_flags & 1) && m_tick > m_delay) {
        m_speed += m_accel;
        m_offset.Rotate(m_aim, CVector(0, 0, m_speed));
        m_sizeStep += m_20C;
        m_orbit += m_offset;
        m_rot.y += m_yawStep;
        m_size += m_sizeStep;
    }
    if (m_flags & 8) {
        if (m_tick % m_1C4 == 0) {
            m_1C4 = Rand(8) + 12;
            m_268.x = (Rand(5) + 5) / 100.0f;
            m_268.z = (Rand(5) + 5) / 100.0f;
            if (Rand(2) == 0)
                m_268.x *= -1.0f;
            if (Rand(2) == 0)
                m_268.z *= -1.0f;
        }
        m_orbit.x += m_268.x;
        m_orbit.z += m_268.z;
    }
    m_pos = m_base + m_orbit;
    if (m_flags & 4) {
        CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
        if (ctx->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
            return false;
    }
    if (m_flags & 0x10) {
        C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
        m_rot.y = view->GetYaw() - m_parent->m_facing;
    }
    if (m_flags & 0x20) {
        int angle;
        C3dView* view = (C3dView*)g_gameFrame->CFrame::GetView();
        angle = (int)m_parent->SnapFacing((int)(360.0f - view->GetYaw() + m_parent->m_owner->m_rot.y));
        if (angle > 360)
            angle -= 360;
        m_action = angle / 90;
        m_aim.SetRotationY(DegToRad(m_parent->m_owner->m_rot.y));
        m_relPos.Rotate(m_aim, CVector(0, 0, -5.0f));
        m_relPos.y -= 5.0f;
    }
    UpdateAlpha();
    Trail();
    AdvanceFrame();
    return true;
}

// Kind 17, the ring sprite of the Init set-up rolling on:
// the pitch steps, the point on the circle is turned about the roll
// axis and the sprite is placed on it, minus the half-height lift.
void CEffectPrimitive::Update17()
{
    CMatrix spin;
    CVector b;
    CMatrix rotn;

    m_pitch += m_pitchStep;
    rotn.SetRotationY(DegToRad(m_yaw));
    rotn.RotateX(DegToRad(m_pitch));
    b.Rotate(rotn, CVector(0, 0, m_radius));
    spin.SetRotationAxis(CVector(0, 0, 0), *(CVector*)m_axis, DegToRad(m_roll));
    b.Rotate(spin, CVector(0, b.y / 2, 0));
    m_aim.Multiply(spin, rotn);
    m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
    m_pos = m_base + m_orbit;
    m_pos -= b;
    Trail();
    AdvanceFrame();
}

// Kind 6, the spiralling sprites. Effects 0xF3 and 0xF4 have
// their own motion: at the first mark the circle stops growing, the
// spin is doubled (0xF3) or stopped (0xF4) and a hop starts; the
// sprite then spirals out, rises before the mark and drops after it,
// bouncing off the ground. With flag 1 (any effect) it then also
// spirals with the radius kept above m_minRadius.
void CEffectPrimitive::Update6()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    if (m_parent->m_id == 0xF3) {
        if (m_tick == m_marks[0]) {
            m_radiusStep = 0;
            m_yawStep *= 2.0f;
            m_2C8 = -(m_yawStep / (m_lifetime - m_tick)) / 2.0f;
            m_radiusStep = 0.4f;
            m_1E8 = -(m_radiusStep / (m_lifetime - m_tick));
            m_vspeed = -1.5f;
            m_gravity = -(m_vspeed / (m_lifetime - m_tick)) * 4.0f;
        }
        m_radiusStep += m_1E8;
        m_vspeed += m_gravity;
        m_yawStep += m_2C8;
        m_radius += m_radiusStep;
        m_yaw += m_yawStep;
        if (m_tick < m_marks[0])
            m_relPos.y += m_vspeed;
        else
            m_268.y += m_vspeed;
        m_aim.SetRotationY(DegToRad(m_yaw));
        m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
        m_pos = m_base + m_relPos + m_orbit + m_268;
        if (m_tick > m_marks[0]) {
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            if (m_vspeed > 0 && ctx->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
                m_vspeed /= -1.5f;
        }
    } else if (m_parent->m_id == 0xF4) {
        if (m_tick == m_marks[0]) {
            m_radiusStep = 0;
            m_yawStep *= 0.0f;
            m_radiusStep = 0.6f;
            m_1E8 = -(m_radiusStep / (m_lifetime - m_tick));
            m_vspeed = -1.8f;
            m_gravity = -(m_vspeed / (m_lifetime - m_tick)) * 4.0f;
        }
        m_radiusStep += m_1E8;
        m_vspeed += m_gravity;
        m_yawStep += m_2C8;
        m_radius += m_radiusStep;
        m_yaw += m_yawStep;
        if (m_tick < m_marks[0])
            m_relPos.y += m_vspeed;
        else
            m_268.y += m_vspeed;
        m_aim.SetRotationY(DegToRad(m_yaw));
        m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
        m_pos = m_base + m_relPos + m_orbit + m_268;
        if (m_tick > m_marks[0]) {
            CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
            if (m_vspeed > 0 && ctx->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
                m_vspeed /= -1.5f;
        }
    }
    if (m_flags & 1) {
        m_radiusStep += m_1E8;
        m_vspeed += m_gravity;
        m_yawStep += m_2C8;
        m_radius += m_radiusStep;
        m_yaw += m_yawStep;
        m_relPos.y += m_vspeed;
        if (m_radius < m_minRadius)
            m_radius = m_minRadius;
        m_aim.SetRotationY(DegToRad(m_yaw));
        m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
        m_pos = m_base + m_relPos + m_orbit;
    }
    m_size += m_sizeStep;
    UpdateAlpha();
    Trail();
    AdvanceFrame();
}

// Kind 7, sparks that climb along a spiral for 65 ticks
// (the pitch stops between 89 and 90 degrees) and then burst: a random
// heading, the climb point kept as the relative point, and a slowing
// sideways speed with a hop. From then on they are kind 8.
void CEffectPrimitive::Update7()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    if (m_pitch > 89.0f && m_pitch <= 90.0f)
        m_pitchStep = 0;
    if (m_tick < 65) {
        m_yaw += m_yawStep;
        m_pitch += m_pitchStep;
        m_aim.SetRotationY(DegToRad(m_yaw));
        m_aim.RotateX(DegToRad(m_pitch));
        m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
        m_orbit.x /= 1.6f;
        m_orbit.z /= 1.6f;
        m_pos = m_base + m_orbit;
    } else {
        m_aim.SetRotationY(DegToRad((float)Rand(360)));
        m_relPos = m_orbit;
        m_orbit.Set(0, 0, 0);
        m_speed = (Rand(40) + 10) / 100.0f;
        m_accel = -(m_speed / (m_lifetime - m_tick)) / 1.4f;
        m_vspeed = -((Rand(30) + 30) / 100.0f);
        m_gravity = -m_vspeed / (m_lifetime - m_tick) * 8.0f;
        m_kind = 8;
    }
    m_size += m_sizeStep;
    UpdateAlpha();
    Trail();
    AdvanceFrame();
}

// Kind 8, the burst sparks: a slowing speed along the aim
// (never below 0), the hop with gravity, and a bounce off the ground.
void CEffectPrimitive::Update8()
{
    CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();

    m_base = m_parent->m_point;
    m_base += m_relPos;
    m_speed += m_accel;
    m_vspeed += m_gravity;
    m_speed = m_speed < 0 ? 0 : m_speed;
    m_offset.Rotate(m_aim, CVector(0, 0, m_speed));
    m_orbit.x += m_offset.x;
    m_orbit.y += m_vspeed;
    m_orbit.z += m_offset.z;
    m_pos = m_base + m_orbit;
    m_size += m_sizeStep;
    if (m_vspeed > 0 && ctx->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
        m_vspeed /= -1.5f;
    UpdateAlpha();
    Trail();
    AdvanceFrame();
}

// Kinds 14 and 16, the strips: width and length grow with a
// growing step, the strip flies along the aim (stopped at the first
// mark with flag 2), dies under the ground with flag 4, and steps
// through its textures.
bool CEffectPrimitive::UpdateStrip()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    m_widthStep += m_1F4;
    m_lengthStep += m_200;
    m_speed += m_accel;
    m_offset.Rotate(m_aim, CVector(0, 0, m_speed));
    m_orbit += m_offset;
    m_pos = m_base + m_orbit;
    m_width += m_widthStep;
    m_length += m_lengthStep;
    if ((m_flags & 2) && m_tick == m_marks[0])
        m_speed = 0;
    if (m_flags & 4) {
        CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
        if (ctx->m_ground->GetHeight(m_pos.x, m_pos.z) < m_pos.y)
            return false;
    }
    UpdateAlpha();
    if (m_tick % m_frameTicks == 0)
        m_frame++;
    m_frame %= m_texCount;
    return true;
}

// Kind 15, a strip on the rolling ring of kind 17 (same
// placement), whose matrix is the aim, stepping through its textures.
void CEffectPrimitive::Update15()
{
    CMatrix spin;
    CVector b;
    CMatrix rotn;

    m_widthStep += m_1F4;
    m_lengthStep += m_200;
    m_pitch += m_pitchStep;
    m_roll += m_rollStep;
    m_width += m_widthStep;
    m_length += m_lengthStep;
    rotn.SetRotationY(DegToRad(m_yaw));
    rotn.RotateX(DegToRad(m_pitch));
    b.Rotate(rotn, CVector(0, 0, m_radius));
    spin.SetRotationAxis(CVector(0, 0, 0), *(CVector*)m_axis, DegToRad(m_roll));
    b.Rotate(spin, CVector(0, b.y / 2, 0));
    m_aim.Multiply(spin, rotn);
    m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
    m_pos = m_base + m_orbit;
    m_pos -= b;
    m_matrix = m_aim;
    UpdateAlpha();
    if (m_tick % m_frameTicks == 0)
        m_frame++;
    m_frame %= m_texCount;
}

// Kind 9, a quad on the rolling ring: the near edge is the
// ring point now, the far edge the point one pitch step on, each edge
// m_offset wide.
void CEffectPrimitive::Update9()
{
    CMatrix spinm;
    CMatrix rot;
    CVector b;

    m_pitch += m_pitchStep;
    rot.SetRotationY(DegToRad(m_yaw));
    rot.RotateX(DegToRad(m_pitch));
    b.Rotate(rot, CVector(0, 0, m_radius));
    spinm.SetRotationAxis(CVector(0, 0, 0), *(CVector*)m_axis, DegToRad(m_roll));
    b.Rotate(spinm, CVector(0, b.y / 2, 0));
    m_aim.Multiply(spinm, rot);
    m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
    m_pos = m_base + m_orbit;
    m_pos -= b;
    m_corners[2] = m_pos - m_offset;
    m_corners[3] = m_pos + m_offset;

    rot.SetRotationY(DegToRad(m_yaw));
    rot.RotateX(DegToRad(m_pitch + m_pitchStep));
    b.Rotate(rot, CVector(0, 0, m_radius));
    spinm.SetRotationAxis(CVector(0, 0, 0), *(CVector*)m_axis, DegToRad(m_roll));
    b.Rotate(spinm, CVector(0, b.y / 2, 0));
    m_aim.Multiply(spinm, rot);
    m_orbit.Rotate(m_aim, CVector(0, 0, m_radius));
    m_pos = m_base + m_orbit;
    m_pos -= b;
    m_corners[0] = m_pos - m_offset;
    m_corners[1] = m_pos + m_offset;
    UpdateAlpha();
    Trail();
}

// Kind 10, one segment of a rising wall round the base: the
// yaw steps, the base climbs by m_length, and the quad spans the
// circle points at the yaw and one step on, m_size high.
void CEffectPrimitive::Update10()
{
    CVector a;
    CVector c;

    m_yaw += m_yawStep;
    m_base.y += m_length;
    a.x = m_base.x + m_radius * sin(DegToRad(m_yaw));
    a.y = m_base.y;
    a.z = m_base.z - m_radius * cos(DegToRad(m_yaw));
    c.x = m_base.x + m_radius * sin(DegToRad(m_yaw + m_yawStep));
    c.y = m_base.y;
    c.z = m_base.z - m_radius * cos(DegToRad(m_yaw + m_yawStep));
    m_corners[0].Set(a.x, a.y, a.z);
    m_corners[1].Set(c.x, c.y + m_length, c.z);
    m_corners[2].Set(a.x, a.y - m_size, a.z);
    m_corners[3].Set(c.x, c.y + m_length - m_size, c.z);
    UpdateAlpha();
    Trail();
}

// Kind 11, a ring flying along the aim with a growing
// radius; with flag 1 its size follows the radius (negated) and the
// growth stops at the first mark.
void CEffectPrimitive::Update11()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    m_speed += m_accel;
    m_radiusStep += m_1E8;
    m_yaw += m_yawStep;
    m_radius += m_radiusStep;
    m_aim.SetRotationY(DegToRad(m_yaw));
    m_aim.RotateX(DegToRad(m_pitch));
    m_offset.Rotate(m_aim, CVector(0, 0, m_speed));
    m_orbit += m_offset;
    m_pos = m_base + m_orbit;
    if (m_flags & 1) {
        m_size = -m_radius;
        if (m_tick == m_marks[0])
            m_radiusStep = 0;
    }
    UpdateAlpha();
    Trail();
}

// Kind 12, a rising column: it climbs along the aim's up
// axis, flag 8 adds a wobble that turns round every m_marks[0] ticks
// and a random drift, and flags 1, 2 and 4 stop the growth at the
// first mark and shrink the wobble and the length to nothing from the
// second.
void CEffectPrimitive::Update12()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    m_speed += m_accel;
    m_wobble += m_wobbleStep;
    m_lengthStep += m_200;
    m_aim.SetRotationY(DegToRad(m_yaw));
    m_aim.RotateX(DegToRad(m_pitch));
    m_offset.Rotate(m_aim, CVector(0, m_speed, 0));
    m_orbit -= m_offset;
    if (m_flags & 8) {
        if (m_tick % m_marks[0] == 0)
            m_wobble *= -1.0f;
        if (m_tick % m_1C4 == 0) {
            m_1C4 = Rand(4) + 4;
            m_268.x = (Rand(2) + 1) / 100.0f;
            m_268.z = (Rand(2) + 1) / 100.0f;
            if (Rand(2) == 0)
                m_268.x *= -1.0f;
            if (Rand(2) == 0)
                m_268.z *= -1.0f;
        }
        m_orbit.x += m_268.x;
        m_orbit.z += m_268.z;
    }
    m_pos = m_base + m_orbit;
    m_yaw += m_yawStep;
    m_farRadius += m_wobble;
    m_nearRadius += m_wobble;
    m_length += m_lengthStep;
    if ((m_flags & 1) && m_tick == m_marks[0])
        m_lengthStep = 0;
    if ((m_flags & 2) && m_tick == m_marks[1])
        m_wobble = -(m_farRadius / (m_lifetime - m_tick + 1));
    if ((m_flags & 4) && m_tick == m_marks[1])
        m_lengthStep = -(m_length / (m_lifetime - m_tick + 1));
    UpdateAlpha();
    if (m_tick % m_frameTicks == 0)
        m_frame++;
    m_frame %= m_texCount;
}

// Kind 13, a ring sitting on the parent's point with a
// growing radius.
void CEffectPrimitive::Update13()
{
    m_base = m_parent->m_point;
    m_base += m_relPos;
    m_pos = m_base;
    m_radius += m_radiusStep;
    UpdateAlpha();
}

// Kind 2, a sprite on the parent's position (plus the
// relative point), spinning.
void CEffectPrimitive::Update2()
{
    m_pos = m_parent->m_pos;
    m_pos += m_relPos;
    m_yaw += m_yawStep;
    UpdateAlpha();
}

// Kind 3, a ring on the parent's position, growing; with
// flag 1 its size follows the radius.
void CEffectPrimitive::Update3()
{
    m_pos = m_parent->m_pos;
    m_pos += m_relPos;
    m_radius += m_radiusStep;
    m_size += m_sizeStep;
    if (m_flags & 1)
        m_size = m_radius;
    UpdateAlpha();
}

// The per-kind update, then the tick; false (remove me) when
// the parent is gone, the kind's update says so, or the life is over.
// Kind 4 has no update and reports an illegal primitive.
bool CEffectPrimitive::Update()
{
    if (m_parent == 0)
        return false;
    switch (m_kind) {
    case 0:
        Update0();
        break;
    case 1:
        Update1();
        break;
    case 2:
        Update2();
        break;
    case 3:
        Update3();
        break;
    case 17:
        Update17();
        break;
    case 5:
        if (!Update5())
            return false;
        break;
    case 6:
        Update6();
        break;
    case 7:
        Update7();
        break;
    case 8:
        Update8();
        break;
    case 9:
        Update9();
        break;
    case 10:
        Update10();
        break;
    case 11:
        Update11();
        break;
    case 12:
        Update12();
        break;
    case 13:
        Update13();
        break;
    case 14:
    case 16:
        if (!UpdateStrip())
            return false;
        break;
    case 15:
        Update15();
        break;
    default:
        ShowError("Illegal Effect Primitive");
        break;
    }
    m_tick++;
    if (m_tick > m_lifetime)
        return false;
    return true;
}

// Copy the primitive's state into every drawn copy.
void CEffectPrimitive::StampCopies()
{
    for (int i = 0; i < m_copyCount; i++) {
        m_copies[i].pos = m_pos;
        m_copies[i].corners[0] = m_corners[0];
        m_copies[i].corners[1] = m_corners[1];
        m_copies[i].corners[2] = m_corners[2];
        m_copies[i].corners[3] = m_corners[3];
        m_copies[i].radius = m_radius;
        m_copies[i].size = m_size;
        m_copies[i].angle = m_yaw;
        m_copies[i].aim = m_aim;
        m_copies[i].alpha = (int)m_alpha;
        m_copies[i].red = m_red;
        m_copies[i].green = m_green;
        m_copies[i].blue = m_blue;
        m_copies[i].colour = ((int)m_alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
    }
}

// Hang the primitive on its effect: kind, parent, the
// context's effect list, and the start position.
void CEffectPrimitive::Attach(CArcturusEffect* parent, int kind)
{
    m_parent = parent;
    m_kind = kind;
    CArcturusContext* ctx = (CArcturusContext*)g_gameFrame->GetContext();
    ctx->m_effects.push_back(this);
    m_base = m_pos = parent->m_pos;
}

// 0x273C (the effect is gone) drops the parent.
void CEffectPrimitive::Message(CActor* sender, int msg, intptr_t a, intptr_t b, intptr_t c)
{
    switch (msg) {
    case 0x273C:
        m_parent = 0;
        break;
    default:
        CArcturusActor::Message(sender, msg, a, b, c);
        break;
    }
}

// The draw per kind, when visible.
void CEffectPrimitive::Draw(CRC* rc, CMatrix* view)
{
    if (m_visible == 0)
        return;
    switch (m_kind) {
    case 0:
        Draw0(rc, view);
        break;
    case 1:
        Draw1(rc, view);
        break;
    case 2:
        Draw2(rc, view);
        break;
    case 3:
        Draw3(rc, view);
        break;
    case 5:
    case 6:
    case 7:
    case 8:
    case 17:
        DrawSprite(rc, view);
        break;
    case 9:
    case 10:
        DrawQuads(rc, view);
        break;
    case 11:
        Draw11(rc, view);
        break;
    case 12:
        Draw12(rc, view);
        break;
    case 13:
        Draw13(rc, view);
        break;
    case 14:
    case 15:
        DrawStrip(rc, view);
        break;
    case 16:
        Draw16(rc, view);
        break;
    default:
        ShowError("CEffectPrimitive :: Render - invalid effect primitive");
        break;
    }
}

// Lock every texture of the primitive.
void CEffectPrimitive::LockTextures()
{
    for (int i = 0; i < m_texCount; i++)
        g_tgaTextures.Lock(m_textures[i]);
}

// Project v through m to the screen; z is kept 2 units in
// front of the near plane and rhw is 1 / (z - 2).
CScreenVertex CEffectPrimitive::Project(CRC* rc, const CMatrix& m, CVector v)
{
    float w;
    CVector p0;
    CScreenVertex out;

    p0.Transform(v, m);
    if (p0.z < CLIP_NEAR + 2.0f)
        p0.z = CLIP_NEAR + 2.0f;
    w = 1.0f / (p0.z - 2.0f);
    out.sx = p0.x * w * rc->m_projScaleX + rc->m_centerX;
    out.sy = p0.y * w * rc->m_proj08 + rc->m_centerY;
    out.rhw = w;
    return out;
}

// Kind 0, the frame of the effect's own .act/.spr at m_pos,
// scaled by m_size and turned by m_yaw. Palette layers go to the normal
// sprite queue, RGBA layers to the overlay queue. Note that x is
// subtracted from m_pos.x, so the sprite comes out mirrored compared with
// the 2D actors.
void CEffectPrimitive::Draw0(CRC* rc, CMatrix* view)
{
    CSprRes* sprx = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    CActRes* act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    CActFrame* frame = act->GetFrame(m_action, m_frame);
    for (int i = 0; i < frame->m_layerCount; i++) {
        CActLayer* layer2 = frame->m_layers[i];
        if (layer2->type == 0) {
            float x0n = layer2->x * m_size;
            float x1m = (layer2->x + sprx->m_frames[layer2->index]->m_width) * m_size;
            float y1 = (layer2->y + sprx->m_frames[layer2->index]->m_height) * m_size;
            float y0 = layer2->y * m_size;
            CSpritePiece ps;
            ps.top = y0 + m_pos.y;
            ps.bottom = y1 + m_pos.y;
            ps.left = m_pos.x - (!(layer2->flags & 1) ? x1m : x0n);
            ps.right = m_pos.x - (!(layer2->flags & 1) ? x0n : x1m);
            ps.rhw = SPRITE_RHW - 0.0001f;
            ps.rhwHead = SPRITE_RHW - 0.0001f;
            ps.frame = sprx->m_frames[layer2->index];
            ps.colour = m_colour;
            ps.rotation = (int)(layer2->rotation + m_yaw);
            rc->QueueSprite(ps);
        } else {
            float x0n = layer2->x * m_size;
            float x1m = (layer2->x + sprx->m_rgbaFrames[layer2->index]->m_width) * m_size;
            float y1 = (layer2->y + sprx->m_rgbaFrames[layer2->index]->m_height) * m_size;
            float y0 = layer2->y * m_size;
            COverlayPiece q0;
            q0.top = y0 + m_pos.y;
            q0.bottom = y1 + m_pos.y;
            q0.left = m_pos.x - (!(layer2->flags & 1) ? x1m : x0n);
            q0.right = m_pos.x - (!(layer2->flags & 1) ? x0n : x1m);
            q0.rhw = SPRITE_RHW - 0.0001f;
            q0.rhwHead = SPRITE_RHW - 0.0001f;
            q0.frame = sprx->m_rgbaFrames[layer2->index];
            q0.colour = m_colour;
            q0.rotation = (int)(layer2->rotation + m_yaw);
            rc->QueueOverlay(q0);
        }
    }
}

// Kind 1, a flat arrow head of two triangles at m_pos, turned
// by m_rot.y: half width m_width / 2 (at least 1), half length
// m_length / 2, with the back edge pulled in by a sixth of the length.
void CEffectPrimitive::Draw1(CRC* rc, CMatrix* view)
{
    float sn;
    DWORD c1;
    DWORD c2;
    DWORD c3;
    float w;
    float x;
    float cosine;
    int i;
    float y;
    float len;
    float tailY;
    CEffectTri etri;

    c3 = ((int)m_alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
    c2 = ((int)m_alpha << 24) + (m_red << 16) + (m_green << 8) + m_blue;
    c1 = 0xFFFFFFFF;
    sn = sin(DegToRad(m_rot.y));
    cosine = cos(DegToRad(m_rot.y));
    w = m_width / 2.0f;
    if (w < 1.0f)
        w = 1.0f;
    tailY = (len = m_length / 2.0f) / 1.2f;

    etri.v[0].sx = -w;
    etri.v[0].sy = -len + tailY;
    etri.v[0].rhw = SPRITE_RHW - 0.0001f;
    etri.v[0].color = c3;
    etri.v[0].tu = 0.0f;
    etri.v[0].tv = 0.5f;
    etri.v[1].sx = 0.0f;
    etri.v[1].sy = len;
    etri.v[1].rhw = SPRITE_RHW - 0.0001f;
    etri.v[1].color = c2;
    etri.v[1].tu = 1.0f;
    etri.v[1].tv = 1.0f;
    etri.v[2].sx = 0.0f;
    etri.v[2].sy = -len;
    etri.v[2].rhw = SPRITE_RHW - 0.0001f;
    etri.v[2].color = c1;
    etri.v[2].tu = 1.0f;
    etri.v[2].tv = 0.0f;
    for (i = 0; i < 3; i++) {
        x = etri.v[i].sx;
        y = etri.v[i].sy;
        etri.v[i].sx = x * cosine - y * sn + m_pos.x;
        etri.v[i].sy = x * sn + y * cosine + m_pos.y;
    }
    rc->QueueEffectTri(m_textures[0], etri);

    etri.v[0].sx = w;
    etri.v[0].sy = len - tailY;
    etri.v[0].rhw = SPRITE_RHW - 0.0001f;
    etri.v[0].color = c3;
    etri.v[0].tu = 1.0f;
    etri.v[0].tv = 0.5f;
    etri.v[1].sx = 0.0f;
    etri.v[1].sy = len;
    etri.v[1].rhw = SPRITE_RHW - 0.0001f;
    etri.v[1].color = c2;
    etri.v[1].tu = 0.0f;
    etri.v[1].tv = 1.0f;
    etri.v[2].sx = 0.0f;
    etri.v[2].sy = -len;
    etri.v[2].rhw = SPRITE_RHW - 0.0001f;
    etri.v[2].color = c1;
    etri.v[2].tu = 0.0f;
    etri.v[2].tv = 0.0f;
    for (i = 0; i < 3; i++) {
        x = etri.v[i].sx;
        y = etri.v[i].sy;
        etri.v[i].sx = x * cosine - y * sn + m_pos.x;
        etri.v[i].sy = x * sn + y * cosine + m_pos.y;
    }
    rc->QueueEffectTri(m_textures[0], etri);
}

// Kind 2, a fan wedge of one triangle from m_pos out to
// m_length, m_segStep degrees each side of m_yaw (screen y grows
// downwards, so the angle runs counter-clockwise).
void CEffectPrimitive::Draw2(CRC* rc, CMatrix* view)
{
    CEffectTri tx;
    float sinB;
    float sinA;
    float cosB;
    float cosA;

    cosA = cos(DegToRad(m_yaw - m_segStep));
    sinA = sin(DegToRad(m_yaw - m_segStep));
    cosB = cos(DegToRad(m_yaw + m_segStep));
    sinB = sin(DegToRad(m_yaw + m_segStep));
    tx.v[0].sx = m_pos.x;
    tx.v[0].sy = m_pos.y;
    tx.v[0].rhw = SPRITE_RHW - 0.0001f;
    tx.v[0].color = m_colour;
    tx.v[0].tu = 0.5f;
    tx.v[0].tv = 0.0f;
    tx.v[1].sx = cosA * m_length + m_pos.x;
    tx.v[1].sy = m_pos.y - sinA * m_length;
    tx.v[1].rhw = SPRITE_RHW - 0.0001f;
    tx.v[1].color = m_colour;
    tx.v[1].tu = 1.0f;
    tx.v[1].tv = 1.0f;
    tx.v[2].sx = cosB * m_length + m_pos.x;
    tx.v[2].sy = m_pos.y - sinB * m_length;
    tx.v[2].rhw = SPRITE_RHW - 0.0001f;
    tx.v[2].color = m_colour;
    tx.v[2].tu = 0.0f;
    tx.v[2].tv = 1.0f;
    rc->QueueEffectTri(m_textures[0], tx);
}

// Kind 3, a flat ring around m_pos from m_radius - m_size out
// to m_radius, two triangles per m_segStep degrees.
void CEffectPrimitive::Draw3(CRC* rc, CMatrix* view)
{
    CEffectTri tx;
    float sinB;
    float anglem;
    float sinA;
    float end2;
    float cosB;
    float cosA;
    float inner0;

    inner0 = m_radius - m_size;
    end2 = 360.0f - m_segStep;
    for (anglem = 0.0f; anglem <= end2; anglem += m_segStep) {
        cosA = cos(DegToRad(anglem));
        sinA = sin(DegToRad(anglem));
        cosB = cos(DegToRad(anglem + m_segStep));
        sinB = sin(DegToRad(anglem + m_segStep));
        tx.v[0].sx = inner0 * cosA + m_pos.x;
        tx.v[0].sy = m_pos.y - inner0 * sinA;
        tx.v[0].rhw = SPRITE_RHW - 0.0001f;
        tx.v[0].color = m_colour;
        tx.v[0].tu = 0.0f;
        tx.v[0].tv = 1.0f;
        tx.v[1].sx = cosB * m_radius + m_pos.x;
        tx.v[1].sy = m_pos.y - sinB * m_radius;
        tx.v[1].rhw = SPRITE_RHW - 0.0001f;
        tx.v[1].color = m_colour;
        tx.v[1].tu = 1.0f;
        tx.v[1].tv = 0.0f;
        tx.v[2].sx = cosA * m_radius + m_pos.x;
        tx.v[2].sy = m_pos.y - sinA * m_radius;
        tx.v[2].rhw = SPRITE_RHW - 0.0001f;
        tx.v[2].color = m_colour;
        tx.v[2].tu = 0.0f;
        tx.v[2].tv = 0.0f;
        rc->QueueEffectTri(m_textures[0], tx);
        tx.v[0].sx = inner0 * cosA + m_pos.x;
        tx.v[0].sy = m_pos.y - inner0 * sinA;
        tx.v[0].rhw = SPRITE_RHW - 0.0001f;
        tx.v[0].color = m_colour;
        tx.v[0].tu = 0.0f;
        tx.v[0].tv = 1.0f;
        tx.v[1].sx = inner0 * cosB + m_pos.x;
        tx.v[1].sy = m_pos.y - inner0 * sinB;
        tx.v[1].rhw = SPRITE_RHW - 0.0001f;
        tx.v[1].color = m_colour;
        tx.v[1].tu = 1.0f;
        tx.v[1].tv = 1.0f;
        tx.v[2].sx = cosB * m_radius + m_pos.x;
        tx.v[2].sy = m_pos.y - sinB * m_radius;
        tx.v[2].rhw = SPRITE_RHW - 0.0001f;
        tx.v[2].color = m_colour;
        tx.v[2].tu = 1.0f;
        tx.v[2].tv = 0.0f;
        rc->QueueEffectTri(m_textures[0], tx);
    }
}

// Kinds 5-8 and 17, the effect's .act/.spr frame drawn at
// every copy, projected through the view. The sprite scale is the
// projection factor at that depth over 7, times the copy's size; the
// head rhw comes from a point 10 units higher. RGBA layers go to the
// normal RGBA queue with flag 0x20000, else to the overlay queue. Unlike
// Draw0 the RGBA layers mirror the other way round from the palette ones.
void CEffectPrimitive::DrawSprite(CRC* rc, CMatrix* view)
{
    CActLayer* layer;
    CActFrame* frm;
    int j0;
    float scales;
    CSprRes* spn;
    float rw2;
    int k;
    CScreenVertex pt;      // only the first two floats are written; the name only places it in the /Od frame
    CActRes* act;
    float rhwHead;

    spn = (CSprRes*)GetResMgr()->Get(m_sprName.c_str());
    act = (CActRes*)GetResMgr()->Get(m_resName.c_str());
    CVector pv;
    CVector hp;
    for (k = 0; k < m_copyCount; k++) {
        pv.Transform(m_copies[k].pos, *view);
        hp.Transform(m_copies[k].pos - CVector(0.0f, 10.0f, 0.0f), *view);
        if (pv.z < CLIP_NEAR + 2.0f)
            pv.z = CLIP_NEAR + 2.0f;
        if (hp.z < CLIP_NEAR + 2.0f)
            hp.z = CLIP_NEAR + 2.0f;
        rw2 = 1.0f / (pv.z - 2.0f);
        rhwHead = 1.0f / (hp.z - 2.0f);
        pt.sx = pv.x * rw2 * rc->m_projScaleX + rc->m_centerX;
        pt.sy = pv.y * rw2 * rc->m_proj08 + rc->m_centerY;
        scales = rw2 * rc->m_projScaleX / 7.0f;
        frm = act->GetFrame(m_action, m_frame);
        for (j0 = 0; j0 < frm->m_layerCount; j0++) {
            layer = frm->m_layers[j0];
            if (layer->type == 0) {
                float xl = layer->x * m_copies[k].size * scales;
                float xr = (layer->x + spn->m_frames[layer->index]->m_width) * m_copies[k].size * scales;
                float by = (layer->y + spn->m_frames[layer->index]->m_height) * m_copies[k].size * scales;
                float ty = layer->y * m_copies[k].size * scales;
                CSpritePiece p;
                p.top = pt.sy + ty;
                p.bottom = pt.sy + by;
                p.left = pt.sx - (!(layer->flags & 1) ? xr : xl);
                p.right = pt.sx - (!(layer->flags & 1) ? xl : xr);
                p.rhw = rw2;
                p.rhwHead = rhwHead;
                p.frame = spn->m_frames[layer->index];
                p.colour = m_copies[k].colour;
                p.rotation = (int)(layer->rotation + m_rot.y);
                rc->QueueSprite(p);
            } else if (m_flags & 0x20000) {
                float xl = layer->x * m_copies[k].size * scales;
                float xr = (layer->x + spn->m_rgbaFrames[layer->index]->m_width) * m_copies[k].size * scales;
                float by = (layer->y + spn->m_rgbaFrames[layer->index]->m_height) * m_copies[k].size * scales;
                float ty = layer->y * m_copies[k].size * scales;
                CRgbaPiece p;
                p.top = pt.sy + ty;
                p.bottom = pt.sy + by;
                p.left = pt.sx - (!(layer->flags & 1) ? xl : xr);
                p.right = pt.sx - (!(layer->flags & 1) ? xr : xl);
                p.rhw = rw2;
                p.rhwHead = rhwHead;
                p.frame = spn->m_rgbaFrames[layer->index];
                p.colour = m_copies[k].colour;
                p.rotation = (int)(layer->rotation + m_rot.y);
                rc->QueueRgbaSprite(p);
            } else {
                float xl = layer->x * m_copies[k].size * scales;
                float xr = (layer->x + spn->m_rgbaFrames[layer->index]->m_width) * m_copies[k].size * scales;
                float by = (layer->y + spn->m_rgbaFrames[layer->index]->m_height) * m_copies[k].size * scales;
                float ty = layer->y * m_copies[k].size * scales;
                COverlayPiece p;
                p.top = pt.sy + ty;
                p.bottom = pt.sy + by;
                p.left = pt.sx - (!(layer->flags & 1) ? xl : xr);
                p.right = pt.sx - (!(layer->flags & 1) ? xr : xl);
                p.rhw = rw2;
                p.rhwHead = rhwHead;
                p.frame = spn->m_rgbaFrames[layer->index];
                p.colour = m_copies[k].colour;
                p.rotation = (int)(layer->rotation + m_rot.y);
                rc->QueueOverlay(p);
            }
        }
    }
}

// Kinds 9 and 10, every copy's four corners as a textured
// quad of two triangles. The four vectors are left over (never used).
void CEffectPrimitive::DrawQuads(CRC* rc, CMatrix* view)
{
    CVector a;
    CVector b;
    CVector c;
    CVector d;
    CEffectTri poly;
    int i;

    for (i = 0; i < m_copyCount; i++) {
        poly.v[0] = Project(rc, *view, m_copies[i].corners[0]);
        poly.v[0].color = m_copies[i].colour;
        poly.v[0].tu = 0.0f;
        poly.v[0].tv = 1.0f;
        poly.v[1] = Project(rc, *view, m_copies[i].corners[1]);
        poly.v[1].color = m_copies[i].colour;
        poly.v[1].tu = 1.0f;
        poly.v[1].tv = 1.0f;
        poly.v[2] = Project(rc, *view, m_copies[i].corners[2]);
        poly.v[2].color = m_copies[i].colour;
        poly.v[2].tu = 0.0f;
        poly.v[2].tv = 0.0f;
        rc->QueueEffectTri(m_textures[0], poly);
        poly.v[0] = Project(rc, *view, m_copies[i].corners[3]);
        poly.v[0].color = m_copies[i].colour;
        poly.v[0].tu = 1.0f;
        poly.v[0].tv = 0.0f;
        poly.v[1] = Project(rc, *view, m_copies[i].corners[2]);
        poly.v[1].color = m_copies[i].colour;
        poly.v[1].tu = 0.0f;
        poly.v[1].tv = 0.0f;
        poly.v[2] = Project(rc, *view, m_copies[i].corners[1]);
        poly.v[2].color = m_copies[i].colour;
        poly.v[2].tu = 1.0f;
        poly.v[2].tv = 1.0f;
        rc->QueueEffectTri(m_textures[0], poly);
    }
}

// Kind 11, a ring around every copy in the plane of m_aim,
// from the copy's radius out to radius + m_size, two triangles per
// m_segStep degrees. Flag 0x20000 queues it with the particles instead
// of the effects.
void CEffectPrimitive::Draw11(CRC* rc, CMatrix* view)
{
    CVector a;
    float cnA;
    float size;
    CParticleTri quad;
    CEffectTri tri;
    CVector b;
    float cnB;
    CVector c;
    float sA;
    CVector d;
    float end = 360.0f - m_segStep;
    int i;
    float ang;
    float snB;
    for (i = 0; i < m_copyCount; i++) {
        size = m_copies[i].radius + m_size;
        for (ang = 0.0f; ang <= end; ang += m_segStep) {
            cnA = cos(DegToRad(ang));
            sA = sin(DegToRad(ang));
            cnB = cos(DegToRad(ang + m_segStep));
            snB = sin(DegToRad(ang + m_segStep));
            a.Rotate(m_aim, CVector(size * cnA, size * sA, 0.0f));
            b.Rotate(m_aim, CVector(size * cnB, size * snB, 0.0f));
            c.Rotate(m_aim, CVector(cnA * m_copies[i].radius, sA * m_copies[i].radius, 0.0f));
            d.Rotate(m_aim, CVector(cnB * m_copies[i].radius, snB * m_copies[i].radius, 0.0f));
            if (m_flags & 0x20000) {
                quad.v[0] = Project(rc, *view, m_copies[i].pos + a);
                quad.v[0].color = m_copies[i].colour;
                quad.v[0].tu = 0.0f;
                quad.v[0].tv = 1.0f;
                quad.v[1] = Project(rc, *view, m_copies[i].pos + b);
                quad.v[1].color = m_copies[i].colour;
                quad.v[1].tu = 1.0f;
                quad.v[1].tv = 1.0f;
                quad.v[2] = Project(rc, *view, m_copies[i].pos + c);
                quad.v[2].color = m_copies[i].colour;
                quad.v[2].tu = 0.0f;
                quad.v[2].tv = 0.0f;
                rc->QueueParticleTri(m_textures[0], quad);
                quad.v[0] = Project(rc, *view, m_copies[i].pos + d);
                quad.v[0].color = m_copies[i].colour;
                quad.v[0].tu = 1.0f;
                quad.v[0].tv = 0.0f;
                quad.v[1] = Project(rc, *view, m_copies[i].pos + c);
                quad.v[1].color = m_copies[i].colour;
                quad.v[1].tu = 0.0f;
                quad.v[1].tv = 0.0f;
                quad.v[2] = Project(rc, *view, m_copies[i].pos + b);
                quad.v[2].color = m_copies[i].colour;
                quad.v[2].tu = 1.0f;
                quad.v[2].tv = 1.0f;
                rc->QueueParticleTri(m_textures[0], quad);
            } else {
                tri.v[0] = Project(rc, *view, m_copies[i].pos + a);
                tri.v[0].color = m_copies[i].colour;
                tri.v[0].tu = 0.0f;
                tri.v[0].tv = 1.0f;
                tri.v[1] = Project(rc, *view, m_copies[i].pos + b);
                tri.v[1].color = m_copies[i].colour;
                tri.v[1].tu = 1.0f;
                tri.v[1].tv = 1.0f;
                tri.v[2] = Project(rc, *view, m_copies[i].pos + c);
                tri.v[2].color = m_copies[i].colour;
                tri.v[2].tu = 0.0f;
                tri.v[2].tv = 0.0f;
                rc->QueueEffectTri(m_textures[0], tri);
                tri.v[0] = Project(rc, *view, m_copies[i].pos + d);
                tri.v[0].color = m_copies[i].colour;
                tri.v[0].tu = 1.0f;
                tri.v[0].tv = 0.0f;
                tri.v[1] = Project(rc, *view, m_copies[i].pos + c);
                tri.v[1].color = m_copies[i].colour;
                tri.v[1].tu = 0.0f;
                tri.v[1].tv = 0.0f;
                tri.v[2] = Project(rc, *view, m_copies[i].pos + b);
                tri.v[2].color = m_copies[i].colour;
                tri.v[2].tu = 1.0f;
                tri.v[2].tv = 1.0f;
                rc->QueueEffectTri(m_textures[0], tri);
            }
        }
    }
}

// Kind 12, a funnel at the primitive's position: a ring of
// radius m_nearRadius at the origin joined to a ring of radius m_farRadius at
// -m_length, both turned by m_aim, two triangles per m_segStep degrees.
// Flag 0x20000 queues it with the particles instead of the effects.
void CEffectPrimitive::Draw12(CRC* rc, CMatrix* view)
{
    CVector a;
    float cnA;
    CVector b;
    float cnB;
    CVector c;
    float sA;
    CVector d;
    CVector lp1;
    CVector pt1;
    CVector pt2;
    CVector pv2;
    CParticleTri quad;
    float end = 360.0f - m_segStep;
    float ang;
    float snB;
    CEffectTri tri;
    for (ang = 0.0f; ang <= end; ang += m_segStep) {
        cnA = cos(DegToRad(ang));
        sA = sin(DegToRad(ang));
        cnB = cos(DegToRad(ang + m_segStep));
        snB = sin(DegToRad(ang + m_segStep));
        lp1.x = cnA * m_nearRadius;
        lp1.y = 0.0f;
        lp1.z = -(sA * m_nearRadius);
        a.Rotate(m_aim, lp1);
        a += m_pos;
        pt1.x = cnB * m_nearRadius;
        pt1.y = 0.0f;
        pt1.z = -(snB * m_nearRadius);
        b.Rotate(m_aim, pt1);
        b += m_pos;
        pt2.x = cnA * m_farRadius;
        pt2.y = -m_length;
        pt2.z = -(sA * m_farRadius);
        c.Rotate(m_aim, pt2);
        c += m_pos;
        pv2.x = cnB * m_farRadius;
        pv2.y = -m_length;
        pv2.z = -(snB * m_farRadius);
        d.Rotate(m_aim, pv2);
        d += m_pos;
        if (m_flags & 0x20000) {
            quad.v[0] = Project(rc, *view, a);
            quad.v[0].color = m_colour;
            quad.v[0].tu = 0.0f;
            quad.v[0].tv = 0.0f;
            quad.v[1] = Project(rc, *view, b);
            quad.v[1].color = m_colour;
            quad.v[1].tu = 1.0f;
            quad.v[1].tv = 0.0f;
            quad.v[2] = Project(rc, *view, c);
            quad.v[2].color = m_colour;
            quad.v[2].tu = 0.0f;
            quad.v[2].tv = 1.0f;
            rc->QueueParticleTri(m_textures[m_frame], quad);
            quad.v[0] = Project(rc, *view, d);
            quad.v[0].color = m_colour;
            quad.v[0].tu = 1.0f;
            quad.v[0].tv = 1.0f;
            quad.v[1] = Project(rc, *view, c);
            quad.v[1].color = m_colour;
            quad.v[1].tu = 0.0f;
            quad.v[1].tv = 1.0f;
            quad.v[2] = Project(rc, *view, b);
            quad.v[2].color = m_colour;
            quad.v[2].tu = 1.0f;
            quad.v[2].tv = 0.0f;
            rc->QueueParticleTri(m_textures[m_frame], quad);
        } else {
            tri.v[0] = Project(rc, *view, a);
            tri.v[0].color = m_colour;
            tri.v[0].tu = 0.0f;
            tri.v[0].tv = 0.0f;
            tri.v[1] = Project(rc, *view, b);
            tri.v[1].color = m_colour;
            tri.v[1].tu = 1.0f;
            tri.v[1].tv = 0.0f;
            tri.v[2] = Project(rc, *view, c);
            tri.v[2].color = m_colour;
            tri.v[2].tu = 0.0f;
            tri.v[2].tv = 1.0f;
            rc->QueueEffectTri(m_textures[m_frame], tri);
            tri.v[0] = Project(rc, *view, d);
            tri.v[0].color = m_colour;
            tri.v[0].tu = 1.0f;
            tri.v[0].tv = 1.0f;
            tri.v[1] = Project(rc, *view, c);
            tri.v[1].color = m_colour;
            tri.v[1].tu = 0.0f;
            tri.v[1].tv = 1.0f;
            tri.v[2] = Project(rc, *view, b);
            tri.v[2].color = m_colour;
            tri.v[2].tu = 1.0f;
            tri.v[2].tv = 0.0f;
            rc->QueueEffectTri(m_textures[m_frame], tri);
        }
    }
}

// Kind 13, a sphere of radius m_radius around the primitive's
// position, two triangles per m_segStep by m_segStep degrees of yaw and
// pitch.
void CEffectPrimitive::Draw13(CRC* rc, CMatrix* view)
{
    CMatrix r1;
    CMatrix r2;
    CVector a;
    CMatrix r3;
    CVector b;
    CMatrix r4;
    CVector c;
    CVector d;
    CEffectTri etri;
    float end = 360.0f - m_segStep;
    float yaw;
    float pitch;
    float angles[4];
    for (yaw = 0.0f; yaw <= end; yaw += m_segStep) {
        for (pitch = 0.0f; pitch <= end; pitch += m_segStep) {
            angles[0] = DegToRad(yaw);
            angles[1] = DegToRad(pitch);
            angles[2] = DegToRad(yaw + m_segStep);
            angles[3] = DegToRad(pitch + m_segStep);
            r1.SetRotationY(angles[0]);
            r1.RotateX(angles[1]);
            a.Rotate(r1, CVector(0.0f, 0.0f, m_radius));
            r2.SetRotationY(angles[0]);
            r2.RotateX(angles[3]);
            b.Rotate(r2, CVector(0.0f, 0.0f, m_radius));
            r3.SetRotationY(angles[2]);
            r3.RotateX(angles[1]);
            c.Rotate(r3, CVector(0.0f, 0.0f, m_radius));
            r4.SetRotationY(angles[2]);
            r4.RotateX(angles[3]);
            d.Rotate(r4, CVector(0.0f, 0.0f, m_radius));
            etri.v[0] = Project(rc, *view, m_pos + a);
            etri.v[0].color = m_colour;
            etri.v[0].tu = 0.0f;
            etri.v[0].tv = 1.0f;
            etri.v[1] = Project(rc, *view, m_pos + b);
            etri.v[1].color = m_colour;
            etri.v[1].tu = 1.0f;
            etri.v[1].tv = 1.0f;
            etri.v[2] = Project(rc, *view, m_pos + c);
            etri.v[2].color = m_colour;
            etri.v[2].tu = 0.0f;
            etri.v[2].tv = 0.0f;
            rc->QueueEffectTri(m_textures[0], etri);
            etri.v[0] = Project(rc, *view, m_pos + d);
            etri.v[0].color = m_colour;
            etri.v[0].tu = 1.0f;
            etri.v[0].tv = 0.0f;
            etri.v[1] = Project(rc, *view, m_pos + c);
            etri.v[1].color = m_colour;
            etri.v[1].tu = 0.0f;
            etri.v[1].tv = 0.0f;
            etri.v[2] = Project(rc, *view, m_pos + b);
            etri.v[2].color = m_colour;
            etri.v[2].tu = 1.0f;
            etri.v[2].tv = 1.0f;
            rc->QueueEffectTri(m_textures[0], etri);
        }
    }
}

// Kinds 14 and 15, one textured quad m_length long and
// m_width wide in the primitive's local y/z plane, turned by m_matrix.
void CEffectPrimitive::DrawStrip(CRC* rc, CMatrix* view)
{
    CVector corners[4];
    CVector world[4];
    CEffectTri t;
    corners[0].x = 0.0f;
    corners[0].y = -m_length;
    corners[0].z = m_width;
    corners[1].x = 0.0f;
    corners[1].y = -m_length;
    corners[1].z = -m_width;
    corners[2].x = 0.0f;
    corners[2].y = m_length;
    corners[2].z = m_width;
    corners[3].x = 0.0f;
    corners[3].y = m_length;
    corners[3].z = -m_width;
    world[0].Rotate(m_matrix, corners[0]);
    world[1].Rotate(m_matrix, corners[1]);
    world[2].Rotate(m_matrix, corners[2]);
    world[3].Rotate(m_matrix, corners[3]);
    t.v[0] = Project(rc, *view, m_pos + world[0]);
    t.v[0].color = m_colour;
    t.v[0].tu = 0.0f;
    t.v[0].tv = 1.0f;
    t.v[1] = Project(rc, *view, m_pos + world[1]);
    t.v[1].color = m_colour;
    t.v[1].tu = 1.0f;
    t.v[1].tv = 1.0f;
    t.v[2] = Project(rc, *view, m_pos + world[2]);
    t.v[2].color = m_colour;
    t.v[2].tu = 0.0f;
    t.v[2].tv = 0.0f;
    rc->QueueEffectTri(m_textures[m_frame], t);
    t.v[0] = Project(rc, *view, m_pos + world[3]);
    t.v[0].color = m_colour;
    t.v[0].tu = 1.0f;
    t.v[0].tv = 0.0f;
    t.v[1] = Project(rc, *view, m_pos + world[2]);
    t.v[1].color = m_colour;
    t.v[1].tu = 0.0f;
    t.v[1].tv = 0.0f;
    t.v[2] = Project(rc, *view, m_pos + world[1]);
    t.v[2].color = m_colour;
    t.v[2].tu = 1.0f;
    t.v[2].tv = 1.0f;
    rc->QueueEffectTri(m_textures[m_frame], t);
}

// Kind 16, two crossed quads m_length long and m_width wide,
// one in the local x/z plane and one in the y/z plane, turned by m_aim.
// Flag 0x20000 queues them with the particles instead of the effects.
void CEffectPrimitive::Draw16(CRC* rc, CMatrix* view)
{
    int i;
    CVector local[2][4];
    CVector turned[4];
    CParticleTri quad;
    CEffectTri tri;
    local[0][0].x = -m_length;
    local[0][0].y = 0.0f;
    local[0][0].z = m_width;
    local[0][1].x = -m_length;
    local[0][1].y = 0.0f;
    local[0][1].z = -m_width;
    local[0][2].x = m_length;
    local[0][2].y = 0.0f;
    local[0][2].z = m_width;
    local[0][3].x = m_length;
    local[0][3].y = 0.0f;
    local[0][3].z = -m_width;
    local[1][0].x = 0.0f;
    local[1][0].y = -m_length;
    local[1][0].z = m_width;
    local[1][1].x = 0.0f;
    local[1][1].y = -m_length;
    local[1][1].z = -m_width;
    local[1][2].x = 0.0f;
    local[1][2].y = m_length;
    local[1][2].z = m_width;
    local[1][3].x = 0.0f;
    local[1][3].y = m_length;
    local[1][3].z = -m_width;
    for (i = 0; i < 2; i++) {
        turned[0].Rotate(m_aim, local[i][0]);
        turned[1].Rotate(m_aim, local[i][1]);
        turned[2].Rotate(m_aim, local[i][2]);
        turned[3].Rotate(m_aim, local[i][3]);
        if (m_flags & 0x20000) {
            quad.v[0] = Project(rc, *view, m_pos + turned[0]);
            quad.v[0].color = m_colour;
            quad.v[0].tu = 0.0f;
            quad.v[0].tv = 1.0f;
            quad.v[1] = Project(rc, *view, m_pos + turned[1]);
            quad.v[1].color = m_colour;
            quad.v[1].tu = 1.0f;
            quad.v[1].tv = 1.0f;
            quad.v[2] = Project(rc, *view, m_pos + turned[2]);
            quad.v[2].color = m_colour;
            quad.v[2].tu = 0.0f;
            quad.v[2].tv = 0.0f;
            rc->QueueParticleTri(m_textures[m_frame], quad);
            quad.v[0] = Project(rc, *view, m_pos + turned[3]);
            quad.v[0].color = m_colour;
            quad.v[0].tu = 1.0f;
            quad.v[0].tv = 0.0f;
            quad.v[1] = Project(rc, *view, m_pos + turned[2]);
            quad.v[1].color = m_colour;
            quad.v[1].tu = 0.0f;
            quad.v[1].tv = 0.0f;
            quad.v[2] = Project(rc, *view, m_pos + turned[1]);
            quad.v[2].color = m_colour;
            quad.v[2].tu = 1.0f;
            quad.v[2].tv = 1.0f;
            rc->QueueParticleTri(m_textures[m_frame], quad);
        } else {
            tri.v[0] = Project(rc, *view, m_pos + turned[0]);
            tri.v[0].color = m_colour;
            tri.v[0].tu = 0.0f;
            tri.v[0].tv = 1.0f;
            tri.v[1] = Project(rc, *view, m_pos + turned[1]);
            tri.v[1].color = m_colour;
            tri.v[1].tu = 1.0f;
            tri.v[1].tv = 1.0f;
            tri.v[2] = Project(rc, *view, m_pos + turned[2]);
            tri.v[2].color = m_colour;
            tri.v[2].tu = 0.0f;
            tri.v[2].tv = 0.0f;
            rc->QueueEffectTri(m_textures[m_frame], tri);
            tri.v[0] = Project(rc, *view, m_pos + turned[3]);
            tri.v[0].color = m_colour;
            tri.v[0].tu = 1.0f;
            tri.v[0].tv = 0.0f;
            tri.v[1] = Project(rc, *view, m_pos + turned[2]);
            tri.v[1].color = m_colour;
            tri.v[1].tu = 0.0f;
            tri.v[1].tv = 0.0f;
            tri.v[2] = Project(rc, *view, m_pos + turned[1]);
            tri.v[2].color = m_colour;
            tri.v[2].tu = 1.0f;
            tri.v[2].tv = 1.0f;
            rc->QueueEffectTri(m_textures[m_frame], tri);
        }
    }
}
