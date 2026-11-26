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

#ifndef dae_brep_topology_h
#define dae_brep_topology_h

#include "../common.h"

typedef struct DAEBRepFaceMaterials {
  const AkUIntArray *counts;
  const AkUIntArray *indices;
  const AkAccessor  *accessor;
  size_t             width, offset, stride, face, index;
} DAEBRepFaceMaterials;

AK_HIDE
bool
dae_brep_face_materials(const AkFaces *faces, DAEBRepFaceMaterials *cursor);

AK_HIDE
const char*
dae_brep_face_material_next(DAEBRepFaceMaterials *cursor);

AK_HIDE AkEdges*
dae_edges(DAEState * __restrict dst,
          xml_t    * __restrict xml,
          void     * __restrict memp);

AK_HIDE AkWires*
dae_wires(DAEState * __restrict dst,
          xml_t    * __restrict xml,
          void     * __restrict memp);

AK_HIDE AkFaces*
dae_faces(DAEState * __restrict dst,
          xml_t    * __restrict xml,
          void     * __restrict memp);

AK_HIDE AkPCurves*
dae_pcurves(DAEState * __restrict dst,
            xml_t    * __restrict xml,
            void     * __restrict memp);

AK_HIDE AkShells*
dae_shells(DAEState * __restrict dst,
           xml_t    * __restrict xml,
           void     * __restrict memp);

AK_HIDE AkSolids*
dae_solids(DAEState * __restrict dst,
           xml_t    * __restrict xml,
           void     * __restrict memp);

#endif /* dae_brep_topology_h */
