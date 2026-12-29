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

#include "../common.h"
#include "../id.h"
#include "../data.h"
#include "../strpool.h"

#include "index.h"

#include <cglm/cglm.h>

AK_HIDE
void
ak_meshPrimGenNormals(AkMeshPrimitive    * __restrict prim);

AK_EXPORT
bool
ak_meshPrimNeedsNormals(AkMeshPrimitive * __restrict prim) {
  AkAccessor   *acc;
  AkInput      *input;
  bool          ret;

  if (!prim
      || (prim->type != AK_PRIMITIVE_TRIANGLES
          && prim->type != AK_PRIMITIVE_POLYGONS))
    return false;

  ret   = true;
  input = prim->input;
  while (input) {
    if (input->semantic == AK_INPUT_NORMAL) {
      if (!(acc = input->accessor) || !acc->buffer)
        return ret;
      ret = false;
      break;
    }

    input = input->next;
  }

  return ret;
}

AK_EXPORT
bool
ak_meshNeedsNormals(AkMesh * __restrict mesh) {
  AkMeshPrimitive *prim;
  bool ret;

  ret  = false;
  prim = mesh->primitive;
  while (prim) {
    ret |= ak_meshPrimNeedsNormals(prim);
    if (ret)
      break;
    prim = prim->next;
  }

  return ret;
}

AK_INLINE
AkUInt
ak_normalIndexGet(const AkIndexArray * __restrict indices,
                  size_t                          index) {
  switch (indices->componentType) {
    case AKT_UBYTE:
      return ((const uint8_t *)(const void *)indices->items)[index];
    case AKT_USHORT:
      return ((const uint16_t *)(const void *)indices->items)[index];
    case AKT_UINT:
      return ((const uint32_t *)(const void *)indices->items)[index];
    default:
      return 0;
  }
}

AK_INLINE
void
ak_normalIndexSet(AkIndexArray * __restrict indices,
                  size_t                    index,
                  AkUInt                    value) {
  switch (indices->componentType) {
    case AKT_UBYTE:
      ((uint8_t *)(void *)indices->items)[index] = (uint8_t)value;
      break;
    case AKT_USHORT:
      ((uint16_t *)(void *)indices->items)[index] = (uint16_t)value;
      break;
    case AKT_UINT:
      ((uint32_t *)(void *)indices->items)[index] = value;
      break;
    default:
      break;
  }
}

AK_INLINE
void
ak_normalCopyTuple(AkIndexArray       * __restrict dst,
                   const AkIndexArray * __restrict src,
                   size_t                          dstOff,
                   size_t                          srcOff,
                   AkUInt                          st) {
  AkUInt i;

  for (i = 0; i < st; i++)
    ak_normalIndexSet(dst, dstOff + i, ak_normalIndexGet(src, srcOff + i));
}

static
AkUInt
ak_normalGeneratedCount(AkMeshPrimitive * __restrict prim,
                        uint32_t                     count) {
  if (prim->type == AK_PRIMITIVE_POLYGONS) {
    AkPolygon *poly;
    AkUInt    *vc_it;
    AkUInt     normalCount;
    size_t     i;

    poly = (AkPolygon *)prim;
    if (!poly->vcount)
      return count / 3;

    vc_it       = poly->vcount->items;
    normalCount = 0;
    for (i = 0; i < poly->vcount->count; i++) {
      if (vc_it[i] >= 3)
        normalCount++;
    }

    return normalCount;
  }

  if (prim->type == AK_PRIMITIVE_TRIANGLES) {
    AkTriangles *tri;

    tri = (AkTriangles *)prim;
    switch (tri->mode) {
      case AK_TRIANGLES:
        return count / 3;
      case AK_TRIANGLE_FAN:
      case AK_TRIANGLE_STRIP:
        return count >= 3 ? count - 2 : 0;
      default:
        return 0;
    }
  }

  return 0;
}

AK_HIDE
void
ak_meshPrimGenNormals(AkMeshPrimitive * __restrict prim) {
  AkDoc         *doc;
  AkIndexArray  *srcIndices;
  AkIndexArray  *inpIndices;
  unsigned char *pos;
  float         *normalData;
  AkHeap        *heap;
  AkInput       *input, *nextInput;
  AkBuffer      *posBuff, *buff;
  AkAccessor    *posAcc, *acc;
  AkTypeId       componentType;
  AkUInt         st, newst, generatedNormals, normalCount, indexMax;
  AkInt          vo;
  size_t         pos_st, normalBytes;
  uint32_t       count, corners, tuple;

  if ((prim->type    != AK_PRIMITIVE_TRIANGLES
       && prim->type != AK_PRIMITIVE_POLYGONS)
      || !prim->pos
      || !(posAcc     = prim->pos->accessor)
      || !(posBuff    = posAcc->buffer)
      || posAcc->componentType != AKT_FLOAT
      || posAcc->componentCount < 3
      || (vo          = prim->pos->indexOffset) == -1)
    return;

  heap   = ak_heap_getheap(prim);
  doc    = ak_heap_data(heap);
  pos    = (unsigned char *)posBuff->data + posAcc->byteOffset;
  pos_st = posAcc->byteStride ? posAcc->byteStride : posAcc->fillByteSize;
  st     = prim->indexStride;

  srcIndices = ak_meshPrimitiveMaterializeIndices(prim);
  if (srcIndices) {
    if (!st || !srcIndices->count || srcIndices->count > UINT32_MAX
        || srcIndices->count % st || (uint32_t)vo >= st)
      return;

    count = (uint32_t)srcIndices->count / st;
  } else {
    /* unindexed strips and fans use consecutive attribute elements. */
    if (prim->indexAccessor || prim->type != AK_PRIMITIVE_TRIANGLES
        || (((AkTriangles *)prim)->mode != AK_TRIANGLE_STRIP
            && ((AkTriangles *)prim)->mode != AK_TRIANGLE_FAN)
        || !posAcc->count || posAcc->count > UINT32_MAX)
      return;

    for (input = prim->input; input; input = input->next) {
      if (!input->accessor || input->accessor->count != posAcc->count)
        return;
    }

    st    = 1u;
    vo    = 0;
    count = (uint32_t)posAcc->count;
  }

  if (prim->type == AK_PRIMITIVE_TRIANGLES
      && ((AkTriangles *)prim)->mode == AK_TRIANGLES && count % 3u)
    return;

  generatedNormals = ak_normalGeneratedCount(prim, count);
  if (generatedNormals == 0)
    return;

#define AK_NORMAL_POS(INDEX)                                                 \
  ((float *)(void *)(pos                                                     \
                    + (size_t)ak_normalIndexGet(srcIndices, (INDEX))         \
                      * pos_st))

  /* each shared corner needs one tuple per incident flat face. */
  corners = count;
  if (prim->type == AK_PRIMITIVE_TRIANGLES) {
    if (generatedNormals > UINT32_MAX / 3u)
      return;
    corners = generatedNormals * 3u;
  }

  newst = st + 1;
  if (!newst || corners > UINT32_MAX / newst
      || (uint64_t)generatedNormals * sizeof(vec3) > UINT32_MAX)
    return;

  indexMax = srcIndices ? ak_indicesMax(srcIndices) : count - 1u;
  if (generatedNormals - 1 > indexMax)
    indexMax = generatedNormals - 1;
  componentType = ak_indexComponentTypeForMax(indexMax);

  /* TODO: for now join this into existing indices,
           but in the future use separate to fix indices  */
  inpIndices = ak_indexArrayAlloc(heap, prim, corners * newst, componentType);
  if (!inpIndices)
    return;

  inpIndices->max = indexMax;

  if (prim->type == AK_PRIMITIVE_POLYGONS) {
    for (tuple = 0u; tuple < count; tuple++) {
      ak_normalCopyTuple(inpIndices, srcIndices, (size_t)tuple * newst,
                         (size_t)tuple * st, st);
    }
  }

  normalBytes = (size_t)generatedNormals * sizeof(vec3);
  acc          = ak_heap_calloc(heap, doc, sizeof(*acc));
  buff         = ak_heap_calloc(heap, doc, sizeof(*buff));
  if (!acc || !buff) {
    if (acc)
      ak_free(acc);
    if (buff)
      ak_free(buff);
    ak_free(inpIndices);
    return;
  }

  buff->data = ak_heap_alloc(heap, buff, normalBytes);
  if (!buff->data) {
    ak_free(acc);
    ak_free(buff);
    ak_free(inpIndices);
    return;
  }
  buff->length = normalBytes;
  normalData   = buff->data;
  normalCount  = 0;

#define AK_NORMAL_APPEND(NORMAL, INDEX)                                      \
  do {                                                                        \
    if (normalCount >= generatedNormals)                                      \
      goto fail;                                                              \
    (INDEX) = normalCount++;                                                   \
    memcpy(normalData + (size_t)(INDEX) * 3u, (NORMAL), sizeof(vec3));         \
  } while (0)

  switch (prim->type) {
    case AK_PRIMITIVE_POLYGONS: {
      AkPolygon *poly;
      AkUInt    *vc_it;
      float     *a, *b, *c;
      vec3       v1, v2, n;
      size_t     i, j, k, vc, ist;
      AkUInt     idx;

      poly = (AkPolygon *)prim;

      if (!poly->vcount) {
        for (i = 0; i < count; i += 3) {
          ist = i * st + vo;

          a = AK_NORMAL_POS(ist);
          b = AK_NORMAL_POS(ist + st);
          c = AK_NORMAL_POS(ist + st + st);

          glm_vec3_sub(a, b, v1);
          glm_vec3_sub(b, c, v2);

          glm_vec3_cross(v1, v2, n);
          glm_vec3_normalize(n);

          AK_NORMAL_APPEND(n, idx);

          for (j = i; j < i + 3; j++)
            ak_normalIndexSet(inpIndices, j * newst + st, idx);
        }
        break;
      }

      vc_it = poly->vcount->items;

      for (i = k = 0; k < poly->vcount->count; k++) {
        vc = vc_it[k];

        /* TODO: normals for lines or points ? */
        if (vc < 3) {
          i += vc;
          continue;
        }

        ist = i * st + vo;

        a = AK_NORMAL_POS(ist);
        b = AK_NORMAL_POS(ist + st);
        c = AK_NORMAL_POS(ist + st + st);

        glm_vec3_sub(a, b, v1);
        glm_vec3_sub(b, c, v2);

        glm_vec3_cross(v1, v2, n);
        glm_vec3_normalize(n);

        AK_NORMAL_APPEND(n, idx);

        for (j = i; j < i + vc; j++) {
          ak_normalIndexSet(inpIndices, j * newst + st, idx);
        }

        i += vc;
      }
      break;
    }
    case AK_PRIMITIVE_TRIANGLES: {
      AkTriangleMode mode;
      vec3           ab, ac, normal;
      float         *a, *b, *c;
      size_t         dest;
      uint32_t       i, j, idx, face[3], vertex[3];

      mode = ((AkTriangles *)prim)->mode;
      dest = 0u;
      for (i = 0u; i < generatedNormals; i++) {
        if (mode == AK_TRIANGLES) {
          face[0] = i * 3u;
          face[1] = face[0] + 1u;
          face[2] = face[0] + 2u;
        } else if (mode == AK_TRIANGLE_STRIP) {
          face[0] = i + (i & 1u);
          face[1] = i + 1u - (i & 1u);
          face[2] = i + 2u;
        } else {
          face[0] = 0u;
          face[1] = i + 1u;
          face[2] = i + 2u;
        }

        for (j = 0u; j < 3u; j++) {
          vertex[j] = srcIndices
                      ? ak_normalIndexGet(srcIndices, (size_t)face[j] * st + vo)
                      : face[j];
          if (vertex[j] >= posAcc->count)
            goto fail;
        }

        a = (float *)(void *)(pos + (size_t)vertex[0] * pos_st);
        b = (float *)(void *)(pos + (size_t)vertex[1] * pos_st);
        c = (float *)(void *)(pos + (size_t)vertex[2] * pos_st);
        glm_vec3_sub(b, a, ab);
        glm_vec3_sub(c, a, ac);
        glm_vec3_cross(ab, ac, normal);
        glm_vec3_normalize(normal);
        AK_NORMAL_APPEND(normal, idx);

        for (j = 0u; j < 3u; j++) {
          if (st == 1u)
            ak_normalIndexSet(inpIndices, dest, vertex[j]);
          else
            ak_normalCopyTuple(inpIndices, srcIndices, dest, (size_t)face[j] * st, st);
          ak_normalIndexSet(inpIndices, dest + st, idx);
          dest += newst;
        }
      }
      break;
    }
    default:
      goto fail;
  }

  if (normalCount != generatedNormals)
    goto fail;

  ak_setypeid(acc, AKT_ACCESSOR);

  acc->componentCount    = 3;
  acc->count             = (uint32_t)normalCount;
  acc->componentType     = AKT_FLOAT;
  acc->componentSize     = AK_COMPONENT_SIZE_VEC3;
  acc->bytesPerComponent = ak_typeDesc(acc->componentType)->size;
  acc->byteStride        = acc->componentCount * acc->bytesPerComponent;
  acc->fillByteSize      = acc->byteStride;
  acc->byteLength        = acc->count * acc->byteStride;

  acc->buffer            = buff;

  AK_LIB_PREPEND(doc->lib.accessors, acc, next);
  AK_LIB_PREPEND(doc->lib.buffers, buff, next);
  
  /* add input */
  input              = ak_heap_calloc(heap, prim, sizeof(*input));
  input->indexOffset = st;
  input->semantic    = AK_INPUT_NORMAL;
  input->semanticRaw = _s_NORMAL;

  nextInput = prim->input;
  if (nextInput) {
    while (nextInput->next)
      nextInput = nextInput->next;
    nextInput->next = input;
  } else {
    prim->input = input;
  }

  input->accessor = acc;

  prim->inputCount++;
  prim->indexStride = newst;
  if (!srcIndices) {
    for (nextInput = prim->input; nextInput && nextInput != input; nextInput = nextInput->next) {
      nextInput->indexOffset = 0;
    }
  }

  if (prim->type == AK_PRIMITIVE_TRIANGLES)
    ((AkTriangles *)prim)->mode = AK_TRIANGLES;

  if (prim->indices)
    ak_free(prim->indices);
  prim->indices = inpIndices;
  prim->indexAccessor = NULL;

#undef AK_NORMAL_APPEND
#undef AK_NORMAL_POS
  return;

fail:
  ak_free(acc);
  ak_free(buff);
  ak_free(inpIndices);

#undef AK_NORMAL_APPEND
#undef AK_NORMAL_POS
}

AK_EXPORT
void
ak_meshGenNormals(AkMesh * __restrict mesh) {
  AkMeshEditHelper *edith;
  AkMeshPrimitive  *prim;

  ak_meshBeginEdit(mesh);

  prim  = mesh->primitive;
  edith = mesh->edith;

  while (prim) {
    ak_meshPrimGenNormals(prim);

    if (!edith->skipFixIndices)
      ak_primFixIndicesRetainDuplicator(mesh, prim, true);

    prim = prim->next;
  }

  ak_meshEndEdit(mesh);
}
