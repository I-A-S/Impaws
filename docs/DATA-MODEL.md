# Data model

How the records in an imported scene refer to each other. Arrows are `u32` indices into the scene's tables.

```
Scene --root_nodes[]--+
                      v
+---------------------------- Node ----------------------------+
| parent ------------------------------> Node   (always < self) |
| children_begin/count --> node_children[] --> Node             |
| meshes_begin/count ----> node_meshes[] ----> Mesh             |
| camera ------------------------------> Camera  (or INVALID)   |
| light -------------------------------> Light   (or INVALID)   |
| translation, rotation, scale, local_matrix, world_matrix      |
+---------------------------------------------------------------+

+------------------------------- Mesh -------------------------------+
| primitive: Points | Lines | Triangles                               |
| indices: u16 or u32 (none for points)                               |
| positions, normals, tangents, uv_sets[], color_sets[], custom[]     |
| morph_targets[]: position / normal / tangent deltas                 |
| skin[]: joints (u16 x 4) + weights (f32 x 4) --+                    |
| material ------------------------------------- | ------> Material   |
| skeleton ------------------------+             |                    |
+----------------------------------|-------------|--------------------+
                                   v             | joint index
+------------ Skeleton ------------+ <-----------+
| joint_nodes[i] -------> Node     |
| joint_parents[i] -----> joint < i|
| inverse_bind[i]   (mat4)         |
+----------------------------------+

Material --TextureRef.texture--> Texture --image--> Image
  base_color, metallic_roughness,  sampler            Embedded: encoded bytes
  normal, occlusion, emissive,                        External: uri (never loaded)
  extension blocks, legacy

AnimationClip --channels[]--> Channel --node--> Node
                                path: Translation | Rotation | Scale -> the node's TRS
                                      MorphWeights -> morph targets of the node's meshes
                                times[], values[], in_tangents[], out_tangents[]

BakedClip --clip--> AnimationClip,  --skeleton--> Skeleton

Any named record --metadata (MetaRange)--> Scene::metadata[begin .. begin + count)
```
