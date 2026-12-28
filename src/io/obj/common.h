/*
 * Copyright (C) 2020 Recep Aslantas
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/* hold parser state and private material and geometry records for OBJ. */

#ifndef wobj_commoh_h
#define wobj_commoh_h

#include "../../../include/ak/assetkit.h"
#include "../../common.h"
#include "../../utils.h"
#include "../../tree.h"
#include "../../json.h"
#include "../../data.h"

#include <string.h>
#include <stdlib.h>

#define WOBJ_DATA_NODE_ITEMS 4096
#define WOBJ_GROUPS_EXTRA "obj_groups"

typedef struct WOMtl {
  char *name;
  char *map_Ka;
  char *map_Kd;
  char *map_Ks;
  char *map_Ke;
  char *map_Ns;
  char *map_Pr;
  char *map_Pm;
  char *map_Ps;
  char *map_d;
  char *decal;
  char *disp;
  char *bump;
  AkTextureChannels map_Ka_channels;
  AkTextureChannels map_Kd_channels;
  AkTextureChannels map_Ks_channels;
  AkTextureChannels map_Ns_channels;
  AkTextureChannels map_Ke_channels;
  AkTextureChannels map_Pr_channels;
  AkTextureChannels map_Pm_channels;
  AkTextureChannels map_Ps_channels;
  AkTextureChannels map_d_channels;
  AkTextureChannels bump_channels;
  vec3  Ka;
  vec3  Kd;
  vec3  Ks;
  vec3  Ke;
  vec3  Tf;
  float Ni;
  float Ns;     /* exponent */
  float Pr;     /* roughness */
  float Pm;     /* metallic */
  float Ps;     /* sheen */
  float Pc;     /* clearcoat */
  float Pcr;    /* clearcoat roughness */
  float aniso;
  float anisor;
  float d;      /* dissolve */
  float dHalo;  /* dissolve halo */
  float Tr;     /* Transparent (1 - d) */
  float sharpness; /* The default is 60   */
  int   illum;
  bool  map_aat;
  bool  has_Kd;
  bool  has_Ks;
  bool  has_Ns;
  bool  has_Pr;
  bool  has_Pm;
  bool  has_Ps;
  bool  has_Pc;
  bool  has_Pcr;
  bool  has_aniso;
  bool  has_anisor;
  bool  has_Tf;
} WOMtl;

typedef struct WOMtlLib {
  char   *name;
  RBTree *materials;
} WOMtlLib;

typedef struct WOGroup {
  const char *names;
  AkTree     *extra;
  size_t      length;
} WOGroup;

typedef struct WOPrim {
  struct WOPrim *next;
  const char    *mtlname;
  WOGroup       *groups;
  AkDataContext *dc_face;
  AkDataContext *dc_vcount;
  uint32_t       defaultTexIndex;
  uint32_t       defaultNorIndex;
  uint32_t       maxVC;
  AkMeshPrimitiveType kind;
  uint8_t        faceFastPath;
  uint8_t        faceFastMisses;
  bool           hasTexture;
  bool           hasNormal;
  bool           missingTexture;
  bool           missingNormal;
  bool           useDefaultTexture;
  bool           useDefaultNormal;
  bool           smooth;
} WOPrim;

typedef struct WOObject {
  struct WOObject *next;
  AkGeometry      *geom;
  WOPrim          *prim;
} WOObject;

typedef struct WOState {
  AkHeap        *heap;
  AkDoc         *doc;
  void          *tmp;
  AkGeometryLib *lib_geom;
  AkNode        *node;
  WOMtlLib      *mtlib;
  RBTree        *textures;
  AkDataContext *dc_pos, *dc_tex, *dc_nor, *dc_col;
  AkAccessor    *ac_pos, *ac_tex, *ac_nor, *ac_col;
  WOObject      *obj;
  const char    *mtlname;
  WOGroup       *groups;
  AkComponentSize posCompSize;
  AkComponentSize texCompSize;
  bool            smooth;
  bool            hasFreeform;
  bool            hasColorAlpha;
} WOState;

#ifdef SKIP_SPACES
# undef SKIP_SPACES
#endif

#define SKIP_SPACES                                                           \
  {                                                                           \
    c = p ? *p : '\0';                                                        \
    while (c != '\0' && AK_ARRAY_SPACE_CHECK) c = *++p;                       \
    if (c == '\0')                                                            \
      break; /* to break loop */                                              \
  }

#ifdef NEXT_LINE
# undef NEXT_LINE
#endif

#define NEXT_LINE                                                             \
  do {                                                                        \
    c = p ? *p : '\0';                                                        \
    while (p                                                                  \
           && p[0] != '\0'                                                    \
           && !AK_ARRAY_NLINE_CHECK                                           \
           && (c = *++p) != '\0'                                              \
           && !AK_ARRAY_NLINE_CHECK);                                         \
                                                                              \
    while (p                                                                  \
           && p[0] != '\0'                                                    \
           && AK_ARRAY_NLINE_CHECK                                            \
           && (c = *++p) != '\0'                                              \
           && AK_ARRAY_NLINE_CHECK);                                          \
  } while(0);

#endif /* wobj_commoh_h */
