# AssetKit: Wavefront Object Status

- [x] v - Positions
- [x] vt - Texture Coords
- [x] vn - Normals
- [x] f - Faces/Indices 
- [ ] Materials
  - [x] d - Dissolve
  - [x] Tr - Transparent (1 - d)
  - [x] Ka - Ambient
  - [x] Kd - Diffuse
  - [x] Ks - Specular
  - [x] Ke - Emission
  - [x] map_Ka - Ambient Texture
  - [x] map_Kd - Diffuse texture with neutral tint when Kd is omitted
  - [x] Repeated map paths share a texture across slots and materials. Each slot
    keeps its own channel selection and color space.
  - [x] map_d - Linear dissolve multiplied by d or 1 - Tr
  - [x] map_Ks - Specular Texture
  - [x] map_Ke - Emission Texture
  - [x] map_Ns - Linear exponent map with optional -imfchan
  - [x] Ns - Shininess/specular exponent
  - [x] Ni - Index of refraction
  - [x] bump - Bump/Normal map
  - [x] illum: Constant
  - [x] illum: Lambert
  - [x] illum: Blinn
  - [ ] illum: Others
- [x] Convert Multi Indices to Single Index Buffer
- [x] Group/Separate mesh primitives by usemtl
- [x] Preserve OBJ object names and group membership on import and export.
  Explicit group names are available as the whitespace-separated `obj_groups`
  value under `ak_extra(primitive)`. Runs share group metadata across material
  and topology boundaries. The default group needs no metadata entry.
- [ ] ...

