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

#include "skin.h"
#include "accessor.h"
#include <ak/source.h>

static
bool
gltf_bind_poses(AkHeap *heap, AkSkin *skin, const AkAccessor *binds) {
  AkAccessor view;
  size_t     bytes, count;

  if (!binds || binds->componentCount != 16u || binds->componentType != AKT_FLOAT
      || binds->count < skin->nJoints || skin->nJoints > SIZE_MAX / sizeof(mat4))
    return false;

  /* the accessor may contain more matrices than this skin uses. */
  view       = *binds;
  view.count = (uint32_t)skin->nJoints;
  bytes      = skin->nJoints * sizeof(mat4);
  count      = bytes / sizeof(float);

  skin->invBindPoses = ak_heap_aligned_alloc(heap,
                                             skin,
                                             AK_ALIGNOF(AkFloat4x4),
                                             bytes);
  if (!skin->invBindPoses)
    return false;

  return ak_accessorAsFloat(&view, (float *)skin->invBindPoses, count) == count;
}

AK_HIDE
void
gltf_skin(json_t * __restrict jskin,
          void   * __restrict userdata) {
  AkGLTFState        *gst;
  AkHeap             *heap;
  AkDoc              *doc;
  const json_array_t *jskins;
  uint32_t            skinIndex;

  if (!(jskins = json_array(jskin)))
    return;

  gst       = userdata;
  heap      = gst->heap;
  doc       = gst->doc;
  jskin     = jskins->base.value;
  skinIndex = jskins->count - 1;

  while (jskin) {
    AkAccessor *binds = NULL;
    AkSkin     *skin;
    json_t     *jskinVal;
    char        skinid[16];
    bool        hasBinds = false;

    jskinVal = jskin->value;
    skin     = ak_heap_aligned_calloc(heap,
                                      doc,
                                      AK_ALIGNOF(AkSkin),
                                      sizeof(*skin));
    if (!skin)
      return;

    glm_mat4_identity(skin->bindShapeMatrix);

    while (jskinVal) {
      if (GLTF_JSON_KEY_EQ(jskinVal, inverseBindMatrices)) {
        hasBinds = true;
        binds    = gltf_accessor_at(gst, json_int32(jskinVal, -1));
      } else if (GLTF_JSON_KEY_EQ8(jskinVal, joints)) {
        json_array_t *jjoints;
        json_t       *jjoint;
        uint32_t      j;
        
        if ((jjoints = json_array(jskinVal)) && jjoints->count > 0) {
          if ((size_t)jjoints->count > SIZE_MAX / sizeof(*skin->joints))
            goto next;

          skin->joints = ak_heap_alloc(heap,
                                       skin,
                                       sizeof(*skin->joints) * jjoints->count);
          if (!skin->joints)
            return;

          jjoint = jjoints->base.value;
          j      = jjoints->count - 1; /* json parser is reverse */
          while (jjoint) {
            AkNode  *node;
            int32_t  nodeIndex;

            if ((nodeIndex = json_int32(jjoint, -1)) > -1) {
              if ((node = gltf_node_at(gst, nodeIndex))) {
                node->nodeType = AK_NODE_TYPE_JOINT;
                skin->joints[j] = node;
              } else {
                skin->joints[j] = NULL;
              }
            } else {
              skin->joints[j] = NULL;
            }

            j--;
            skin->nJoints++;
            jjoint = jjoint->next;
          } /* while (jjoint) */
        }
      } else if (GLTF_JSON_KEY_EQ8(jskinVal, skeleton)) {
        /* glTF spec: optional hint to the closest common ancestor of the
           joints. Engines (Apple SCNSkinner.skeleton, Three.js Skeleton)
           use it as the coordinate-space reference. We resolve the node
           id to AkNode* — fall back to NULL if missing or unresolved
           (callers default to joints[0]). */
        int32_t skelIndex;

        if ((skelIndex = json_int32(jskinVal, -1)) > -1) {
          skin->skeleton = gltf_node_at(gst, skelIndex);
        }
      } /* if _s_gltf_joints */

      jskinVal = jskinVal->next;
    }

    /* the joint list and the optional inverse binds can appear in either order. */
    if (!skin->nJoints || !skin->joints)
      goto next;

    if (hasBinds && !gltf_bind_poses(heap, skin, binds))
      goto next;

    gltf_imp_skin_id(skinid, skinIndex);
    ak_heap_setId(heap,
                  ak__alignof(skin),
                  ak_heap_strdup(heap, skin, (void *)skinid));

    AK_LIB_PREPEND(doc->lib.skins, skin, next);

next:
    skinIndex--;
    jskin = jskin->next;
  }
}
