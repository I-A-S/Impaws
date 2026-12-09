// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

module;

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtc/type_precision.hpp>

#include <type_traits>
#include <utility>

#if defined(GLM_FORCE_QUAT_DATA_WXYZ)
#  error "Impaws needs glm::quat stored as x, y, z, w: don't define GLM_FORCE_QUAT_DATA_WXYZ"
#endif

/**
 * @file impaws-definitions.cppm
 * @brief Public types of Impaws: the scene records, options, reports and results (namespace impw).
 * @module impaws.definitions
 */

export module impaws.definitions;

import auxid;

export namespace impw
{
  using namespace au;

  // -----------------------------------------------------------------------------
  // Constants
  // -----------------------------------------------------------------------------

  /** @brief Index value meaning "none" in every index field of the scene. */
  constexpr u32 INVALID_INDEX = 0xFFFF'FFFFu;

  /** @brief Version of this Impaws library: major, minor and patch. */
  constexpr u32 VERSION_MAJOR = 0;
  /** @brief See VERSION_MAJOR. */
  constexpr u32 VERSION_MINOR = 1;
  /** @brief See VERSION_MAJOR. */
  constexpr u32 VERSION_PATCH = 0;
  /** @brief The version packed as (major << 22) | (minor << 12) | patch. */
  constexpr u32 VERSION = (VERSION_MAJOR << 22) | (VERSION_MINOR << 12) | VERSION_PATCH;

  // -----------------------------------------------------------------------------
  // Status and reports
  // -----------------------------------------------------------------------------

  /**
   * @brief Coarse result categories. An Impaws failure is an au::Error in ErrorDomain::App whose
   * code is one of these values; the C API returns the same values as ImpawsStatus.
   */
  enum class EStatus : i32
  {
    Ok = 0,
    InvalidArgument = 1,  ///< The caller passed something invalid.
    OutOfMemory = 2,      ///< An allocation failed, or the arena limit was reached.
    IoError = 3,          ///< Reading or writing a file (or a FileSystem callback) failed.
    Unsupported = 4,      ///< Unknown format, or a feature Impaws doesn't support.
    ParseError = 5,       ///< The input is malformed.
    LimitExceeded = 6,    ///< A value in Limits was exceeded.
    ValidationFailed = 7, ///< The validator rejected the scene.
    Cancelled = 8,        ///< The progress callback asked to stop.
    Internal = 9,         ///< A bug in Impaws.
  };

  /** @brief How serious a report entry is. */
  enum class ESeverity : i32
  {
    Info = 0,
    Warning = 1,
    Error = 2,
  };

  /**
   * @brief Where in the source a report entry points. Fields that aren't known are empty or zero.
   * @param file The file the entry is about (the main file, or a referenced one).
   * @param byte_offset Byte offset in that file.
   * @param line Line number (1-based) for text formats; 0 if unknown.
   */
  struct SourceLocation
  {
    String file{};
    u64 byte_offset{0};
    u32 line{0};
  };

  /**
   * @brief One error, warning or note produced by an operation.
   * @param severity Info, Warning or Error.
   * @param status The status category.
   * @param domain Domain of the underlying au::Error.
   * @param code Code of the underlying au::Error.
   * @param message The full message, including the context chain of the underlying error.
   * @param location Where in the source the entry points.
   */
  struct ReportEntry
  {
    ESeverity severity{ESeverity::Info};
    EStatus status{EStatus::Ok};
    ErrorDomain domain{ErrorDomain::App};
    i32 code{0};
    String message{};
    SourceLocation location{};
  };

  /**
   * @brief Collects the errors and warnings of one operation. Pass a pointer to one to any
   * operation; it is filled on success and on failure.
   */
  class Report
  {
public:
    /** @brief All entries, in the order they were added. */
    [[nodiscard]] auto entries() const -> Span<const ReportEntry>
    {
      return Span<const ReportEntry>(m_entries.data(), m_entries.size());
    }

    /** @brief True if any entry has ESeverity::Error. */
    [[nodiscard]] auto has_errors() const -> bool
    {
      for (const ReportEntry &entry : m_entries)
      {
        if (entry.severity == ESeverity::Error)
          return true;
      }
      return false;
    }

    /** @brief Adds an entry. */
    auto add(ReportEntry entry) -> void
    {
      m_entries.push_back(std::move(entry));
    }

    /** @brief Removes every entry. */
    auto clear() -> void
    {
      m_entries.clear();
    }

private:
    Vec<ReportEntry> m_entries{};
  };

  // -----------------------------------------------------------------------------
  // Formats
  // -----------------------------------------------------------------------------

  /** @brief File formats Impaws knows about. */
  enum class EFormat : i32
  {
    Unknown = 0,
    Gltf = 1, ///< glTF 2.0, JSON with external or data-URI buffers.
    Glb = 2,  ///< glTF 2.0, binary container.
    Fbx = 3,
    Obj = 4,
    Stl = 5,
    Ply = 6,
  };

  /** @brief Up axis of a source file, before conversion to +Y up. */
  enum class EUpAxis : i32
  {
    Unknown = 0,
    PositiveX,
    NegativeX,
    PositiveY,
    NegativeY,
    PositiveZ,
    NegativeZ,
  };

  /** @brief Handedness of a source file, before conversion to right-handed. */
  enum class EHandedness : i32
  {
    Unknown = 0,
    Right,
    Left,
  };

  // -----------------------------------------------------------------------------
  // Flags
  // -----------------------------------------------------------------------------

  /** @brief Per-node flags. */
  enum class ENodeFlags : u32
  {
    None = 0,
    /** The source matrix had shear: local_matrix is the source of truth and the TRS is the
        closest decomposition. Such a node can't be animated. */
    NonTrs = 0x1,
  };

  /** @brief Per-material flags. */
  enum class EMaterialFlags : u32
  {
    None = 0,
    DoubleSided = 0x1,
    Unlit = 0x2, ///< KHR_materials_unlit.
  };

  /** @brief Which optional blocks of a Material are present. */
  enum class EMaterialExtensions : u32
  {
    None = 0,
    Ior = 0x1,               ///< KHR_materials_ior
    Specular = 0x2,          ///< KHR_materials_specular
    Clearcoat = 0x4,         ///< KHR_materials_clearcoat
    Sheen = 0x8,             ///< KHR_materials_sheen
    Transmission = 0x10,     ///< KHR_materials_transmission
    Volume = 0x20,           ///< KHR_materials_volume
    Anisotropy = 0x40,       ///< KHR_materials_anisotropy
    Iridescence = 0x80,      ///< KHR_materials_iridescence
    EmissiveStrength = 0x100, ///< KHR_materials_emissive_strength
    Legacy = 0x200,          ///< The source used a legacy shading model; see Material::legacy.
  };

  /** @brief Options that change what an import does. */
  enum class EImportFlags : u32
  {
    None = 0,
    /** Don't read any file other than the one being imported (no .mtl, .bin or textures). */
    NoExternalFiles = 0x1,
    /** Move the scene so that it is centred near the origin and record the offset in
        SceneData::origin. Keeps float precision for geo-referenced data. */
    RebaseLargeCoordinates = 0x2,
  };

  /** @brief Optional processing steps run by process(). */
  enum class EProcessSteps : u32
  {
    None = 0,
    GenerateNormals = 0x1,         ///< Only for meshes without normals.
    GenerateTangents = 0x2,        ///< MikkTSpace; only for meshes with normals and UVs and no tangents.
    WeldVertices = 0x4,            ///< Merge vertices whose every stream is equal (within weld_epsilon).
    LimitWeights = 0x8,            ///< Keep the max_weights largest influences per vertex, renormalised.
    OptimizeVertexCache = 0x10,    ///< meshoptimizer: reorder triangles for the post-transform cache.
    OptimizeOverdraw = 0x20,       ///< meshoptimizer: reorder triangles to reduce overdraw.
    OptimizeVertexFetch = 0x40,    ///< meshoptimizer: reorder vertices for fetch locality.
    FlattenHierarchy = 0x80,       ///< Bake static node transforms into meshes and drop the nodes.
    OptimizeScene = 0x100,         ///< Merge duplicate materials, meshes and textures.
    BakeAnimation = 0x200,         ///< Fill SceneData::baked_clips.
    ConvertToLeftHanded = 0x400,   ///< Output convention: left-handed coordinates.
    FlipUvOrigin = 0x800,          ///< Output convention: UV origin at the bottom left.
    FlipWindingOrder = 0x1000,     ///< Output convention: clockwise front faces.
  };

  /** @brief Options that change what an export does. */
  enum class EExportFlags : u32
  {
    None = 0,
    Ascii = 0x1,        ///< STL and PLY: write the text form instead of binary.
    EmbedImages = 0x2,  ///< glTF: embed external images in the output.
  };

  /** @brief Bitwise OR for Impaws flag enums. */
  template<typename E>
    requires(std::is_same_v<E, ENodeFlags> || std::is_same_v<E, EMaterialFlags> ||
             std::is_same_v<E, EMaterialExtensions> || std::is_same_v<E, EImportFlags> ||
             std::is_same_v<E, EProcessSteps> || std::is_same_v<E, EExportFlags>)
  [[nodiscard]] constexpr auto operator|(E a, E b) -> E
  {
    return static_cast<E>(static_cast<u32>(a) | static_cast<u32>(b));
  }

  /** @brief Bitwise AND for Impaws flag enums. */
  template<typename E>
    requires(std::is_same_v<E, ENodeFlags> || std::is_same_v<E, EMaterialFlags> ||
             std::is_same_v<E, EMaterialExtensions> || std::is_same_v<E, EImportFlags> ||
             std::is_same_v<E, EProcessSteps> || std::is_same_v<E, EExportFlags>)
  [[nodiscard]] constexpr auto operator&(E a, E b) -> E
  {
    return static_cast<E>(static_cast<u32>(a) & static_cast<u32>(b));
  }

  /** @brief True if every bit of @p flag is set in @p flags. */
  template<typename E>
    requires(std::is_same_v<E, ENodeFlags> || std::is_same_v<E, EMaterialFlags> ||
             std::is_same_v<E, EMaterialExtensions> || std::is_same_v<E, EImportFlags> ||
             std::is_same_v<E, EProcessSteps> || std::is_same_v<E, EExportFlags>)
  [[nodiscard]] constexpr auto has_flag(E flags, E flag) -> bool
  {
    return (static_cast<u32>(flags) & static_cast<u32>(flag)) == static_cast<u32>(flag);
  }

  // -----------------------------------------------------------------------------
  // Metadata
  // -----------------------------------------------------------------------------

  /** @brief Type of a metadata value. */
  enum class EMetaType : i32
  {
    Bool = 0,
    I64,
    F64,
    String,
    Vec3,
    Bytes,
  };

  /**
   * @brief A range of entries in SceneData::metadata.
   * @param begin Index of the first entry.
   * @param count Number of entries.
   */
  struct MetaRange
  {
    u32 begin{0};
    u32 count{0};
  };

  /**
   * @brief One key/value pair: glTF extras, FBX properties, material properties without a typed
   * field, and similar.
   * @param key UTF-8 key, NUL-terminated.
   * @param type Which of the value fields is used.
   * @param b, i, f, v The value for Bool, I64, F64 and Vec3.
   * @param string The value for String.
   * @param bytes The value for Bytes.
   */
  struct MetadataEntry
  {
    StringView key{};
    EMetaType type{EMetaType::Bool};
    bool b{false};
    i64 i{0};
    f64 f{0.0};
    glm::vec3 v{0.0f};
    StringView string{};
    Span<const u8> bytes{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: nodes
  // -----------------------------------------------------------------------------

  /** @brief An axis-aligned bounding box. */
  struct Aabb
  {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
  };

  /**
   * @brief A node of the scene hierarchy. Nodes are in depth-first pre-order: parent < child.
   * @param name UTF-8 name, NUL-terminated (may be empty).
   * @param parent Parent node, or INVALID_INDEX for a root.
   * @param children Child node indices.
   * @param meshes Mesh indices drawn by this node.
   * @param camera Camera index, or INVALID_INDEX.
   * @param light Light index, or INVALID_INDEX.
   * @param translation, rotation, scale The local transform; the master copy, which animation targets.
   * @param local_matrix The local transform as a matrix (pre-computed from the TRS at rest).
   * @param world_matrix parent.world_matrix * local_matrix.
   * @param flags See ENodeFlags.
   * @param metadata Range in SceneData::metadata.
   */
  struct Node
  {
    StringView name{};
    u32 parent{INVALID_INDEX};
    Span<const u32> children{};
    Span<const u32> meshes{};
    u32 camera{INVALID_INDEX};
    u32 light{INVALID_INDEX};

    glm::vec3 translation{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 local_matrix{1.0f};
    glm::mat4 world_matrix{1.0f};

    ENodeFlags flags{ENodeFlags::None};
    MetaRange metadata{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: meshes
  // -----------------------------------------------------------------------------

  /** @brief Primitive type of a mesh. */
  enum class EPrimitive : i32
  {
    Points = 0,
    Lines = 1,
    Triangles = 2,
  };

  /** @brief Component type of a custom vertex attribute. */
  enum class EScalarType : i32
  {
    F32 = 0,
    U8,
    U16,
    U32,
    I8,
    I16,
    I32,
    Unorm8,
    Unorm16,
    Snorm8,
    Snorm16,
  };

  /**
   * @brief The index buffer of a mesh. Triangles and lines are always indexed; points never are.
   * @param data u16 or u32 indices, tightly packed; null for points.
   * @param count Number of indices: a multiple of 3 for triangles, of 2 for lines.
   * @param index_size 2 or 4 bytes: 2 when the mesh has at most 65,535 vertices.
   */
  struct IndexStream
  {
    const void *data{nullptr};
    u32 count{0};
    u32 index_size{0};
  };

  /** @brief A named 2D texture coordinate set. Origin at the top left (glTF). */
  struct UvSet
  {
    StringView name{};
    Span<const glm::vec2> uv{};
  };

  /** @brief A named vertex colour set, in linear RGBA. */
  struct ColorSet
  {
    StringView name{};
    Span<const glm::vec4> rgba{};
  };

  /**
   * @brief Four skin influences per vertex. Set k holds influences 4k to 4k + 3.
   * @param joints Joint indices into the mesh's skeleton (not node indices).
   * @param weights Weights; across all sets of a vertex they sum to 1.
   */
  struct SkinInfluences
  {
    Span<const glm::u16vec4> joints{};
    Span<const glm::vec4> weights{};
  };

  /** @brief A morph target (blend shape). Each delta stream is empty or has one element per vertex. */
  struct MorphTarget
  {
    StringView name{};
    Span<const glm::vec3> position_deltas{};
    Span<const glm::vec3> normal_deltas{};
    Span<const glm::vec3> tangent_deltas{};
  };

  /**
   * @brief A vertex attribute with no standard stream: glTF "_FOO" attributes, extra PLY
   * properties, Gaussian-splat parameters, 1D or 3D texture coordinates.
   * @param name The attribute name from the source (for example "_TEMPERATURE" or "f_dc_0").
   * @param type Component type.
   * @param components Components per vertex, 1 to 4.
   * @param data vertex_count * components values, tightly packed.
   */
  struct CustomAttribute
  {
    StringView name{};
    EScalarType type{EScalarType::F32};
    u32 components{1};
    const void *data{nullptr};
  };

  /**
   * @brief One primitive type with one material, like a glTF primitive.
   * @param name UTF-8 name, NUL-terminated (may be empty).
   * @param primitive Points, lines or triangles.
   * @param vertex_count Number of vertices; the length of every vertex stream.
   * @param material Material index; always valid.
   * @param skeleton Skeleton index, or INVALID_INDEX if the mesh isn't skinned. A skinned mesh's
   * vertices are in bind space, and the transform of the node that draws it is ignored.
   * @param bounds Bounds in the mesh's own space, in the rest pose.
   * @param indices See IndexStream.
   * @param positions Required.
   * @param normals Empty if absent.
   * @param tangents xyz plus w = bitangent sign (bitangent = cross(n, t.xyz) * t.w). Empty if absent.
   * @param uv_sets Any number of UV sets.
   * @param color_sets Any number of colour sets.
   * @param skin Up to two sets (eight influences per vertex); empty if not skinned.
   * @param morph_targets Morph targets.
   * @param morph_default_weights One per morph target.
   * @param custom Custom attributes.
   * @param metadata Range in SceneData::metadata.
   */
  struct Mesh
  {
    StringView name{};
    EPrimitive primitive{EPrimitive::Triangles};
    u32 vertex_count{0};
    u32 material{0};
    u32 skeleton{INVALID_INDEX};
    Aabb bounds{};

    IndexStream indices{};

    Span<const glm::vec3> positions{};
    Span<const glm::vec3> normals{};
    Span<const glm::vec4> tangents{};
    Span<const UvSet> uv_sets{};
    Span<const ColorSet> color_sets{};

    Span<const SkinInfluences> skin{};

    Span<const MorphTarget> morph_targets{};
    Span<const f32> morph_default_weights{};

    Span<const CustomAttribute> custom{};

    MetaRange metadata{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: materials
  // -----------------------------------------------------------------------------

  /** @brief How alpha is used (glTF). */
  enum class EAlphaMode : i32
  {
    Opaque = 0,
    Mask = 1,
    Blend = 2,
  };

  /** @brief The shading model a legacy material came from. */
  enum class ELegacyShading : i32
  {
    Unknown = 0,
    Lambert,
    Phong,
    Blinn,
  };

  /**
   * @brief KHR_texture_transform. Identity when unused.
   * @param offset UV offset.
   * @param rotation Rotation in radians, counter-clockwise.
   * @param scale UV scale.
   */
  struct TextureTransform
  {
    glm::vec2 offset{0.0f};
    f32 rotation{0.0f};
    glm::vec2 scale{1.0f};
  };

  /**
   * @brief A reference from a material to a texture.
   * @param texture Texture index, or INVALID_INDEX for no texture.
   * @param uv_set Index into Mesh::uv_sets.
   * @param scale Normal maps: normal scale. Occlusion: strength. Otherwise 1.
   * @param transform KHR_texture_transform.
   */
  struct TextureRef
  {
    u32 texture{INVALID_INDEX};
    u32 uv_set{0};
    f32 scale{1.0f};
    TextureTransform transform{};
  };

  /** @brief KHR_materials_specular. */
  struct SpecularParams
  {
    f32 factor{1.0f};
    TextureRef texture{}; ///< Alpha channel.
    glm::vec3 color_factor{1.0f};
    TextureRef color_texture{};
  };

  /** @brief KHR_materials_clearcoat. */
  struct ClearcoatParams
  {
    f32 factor{0.0f};
    TextureRef texture{};
    f32 roughness_factor{0.0f};
    TextureRef roughness_texture{};
    TextureRef normal_texture{};
  };

  /** @brief KHR_materials_sheen. */
  struct SheenParams
  {
    glm::vec3 color_factor{0.0f};
    TextureRef color_texture{};
    f32 roughness_factor{0.0f};
    TextureRef roughness_texture{};
  };

  /** @brief KHR_materials_transmission. */
  struct TransmissionParams
  {
    f32 factor{0.0f};
    TextureRef texture{};
  };

  /** @brief KHR_materials_volume. */
  struct VolumeParams
  {
    f32 thickness_factor{0.0f};
    TextureRef thickness_texture{};
    f32 attenuation_distance{0.0f}; ///< 0 means infinite.
    glm::vec3 attenuation_color{1.0f};
  };

  /** @brief KHR_materials_anisotropy. */
  struct AnisotropyParams
  {
    f32 strength{0.0f};
    f32 rotation{0.0f};
    TextureRef texture{};
  };

  /** @brief KHR_materials_iridescence. */
  struct IridescenceParams
  {
    f32 factor{0.0f};
    TextureRef texture{};
    f32 ior{1.3f};
    f32 thickness_min{100.0f};
    f32 thickness_max{400.0f};
    TextureRef thickness_texture{};
  };

  /**
   * @brief The original values of a legacy material (OBJ/MTL, FBX Lambert or Phong). The core
   * fields hold the metal-rough conversion; these keep the source so that nothing is lost.
   */
  struct LegacyParams
  {
    ELegacyShading shading{ELegacyShading::Unknown};
    glm::vec3 diffuse{0.0f};
    glm::vec3 specular{0.0f};
    glm::vec3 ambient{0.0f};
    glm::vec3 emissive{0.0f};
    f32 shininess{0.0f};
    f32 opacity{1.0f};
    TextureRef diffuse_texture{};
    TextureRef specular_texture{};
    TextureRef ambient_texture{};
    TextureRef emissive_texture{};
    TextureRef shininess_texture{};
    TextureRef opacity_texture{};
    TextureRef bump_texture{};
  };

  /**
   * @brief A material: glTF metal-rough plus ratified KHR_materials_* extensions.
   * An extension block is only meaningful when its bit is set in @p extensions.
   */
  struct Material
  {
    StringView name{};
    EAlphaMode alpha_mode{EAlphaMode::Opaque};
    f32 alpha_cutoff{0.5f};
    EMaterialFlags flags{EMaterialFlags::None};
    EMaterialExtensions extensions{EMaterialExtensions::None};

    glm::vec4 base_color_factor{1.0f};
    TextureRef base_color_texture{};
    f32 metallic_factor{1.0f};
    f32 roughness_factor{1.0f};
    TextureRef metallic_roughness_texture{}; ///< G = roughness, B = metallic.
    TextureRef normal_texture{};
    TextureRef occlusion_texture{};
    glm::vec3 emissive_factor{0.0f};
    f32 emissive_strength{1.0f};
    TextureRef emissive_texture{};

    f32 ior{1.5f};
    SpecularParams specular{};
    ClearcoatParams clearcoat{};
    SheenParams sheen{};
    TransmissionParams transmission{};
    VolumeParams volume{};
    AnisotropyParams anisotropy{};
    IridescenceParams iridescence{};
    LegacyParams legacy{};

    MetaRange metadata{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: textures and images
  // -----------------------------------------------------------------------------

  /** @brief Texture filter (glTF sampler). */
  enum class EFilter : i32
  {
    Linear = 0,
    Nearest = 1,
  };

  /** @brief Mipmap mode (glTF sampler). */
  enum class EMipmapMode : i32
  {
    None = 0,
    Nearest = 1,
    Linear = 2,
  };

  /** @brief Texture wrap mode (glTF sampler). */
  enum class EWrap : i32
  {
    Repeat = 0,
    ClampToEdge = 1,
    MirroredRepeat = 2,
  };

  /** @brief Sampler state of a texture. */
  struct Sampler
  {
    EFilter mag_filter{EFilter::Linear};
    EFilter min_filter{EFilter::Linear};
    EMipmapMode mipmap_mode{EMipmapMode::Linear};
    EWrap wrap_u{EWrap::Repeat};
    EWrap wrap_v{EWrap::Repeat};
  };

  /**
   * @brief An image plus a sampler.
   * @param name UTF-8 name (may be empty).
   * @param image Image index.
   * @param sampler Sampler state.
   * @param metadata Range in SceneData::metadata.
   */
  struct Texture
  {
    StringView name{};
    u32 image{INVALID_INDEX};
    Sampler sampler{};
    MetaRange metadata{};
  };

  /** @brief Where an image's data is. */
  enum class EImageSource : i32
  {
    Embedded = 0, ///< In ImageData::bytes.
    External = 1, ///< A file next to the source, named by ImageData::uri. Impaws never loads it.
  };

  /** @brief Encoding of an image's bytes. */
  enum class EImageEncoding : i32
  {
    Unknown = 0,
    Png,
    Jpeg,
    Ktx2,
    Dds,
    Webp,
    Rgba8Raw, ///< Already decoded RGBA8 (some FBX files).
  };

  /**
   * @brief An image, as stored in the source. The scene never holds decoded pixels: call
   * decode_image() for those.
   * @param name UTF-8 name (may be empty).
   * @param source Embedded or External.
   * @param encoding The encoding, as far as it is known without decoding.
   * @param width, height Size in pixels; 0 if unknown without decoding.
   * @param bytes Embedded: the encoded file, or raw RGBA8. External: empty.
   * @param uri External: a relative path, already checked against the sandbox.
   * @param metadata Range in SceneData::metadata.
   */
  struct ImageData
  {
    StringView name{};
    EImageSource source{EImageSource::Embedded};
    EImageEncoding encoding{EImageEncoding::Unknown};
    u32 width{0};
    u32 height{0};
    Span<const u8> bytes{};
    StringView uri{};
    MetaRange metadata{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: skeletons and animation
  // -----------------------------------------------------------------------------

  /**
   * @brief A skeleton. Joints are nodes; this is also a complete flat table for GPU skinning.
   * Joints are sorted so that a joint's parent comes before it.
   * @param name UTF-8 name (may be empty).
   * @param root_node The nearest common ancestor of the joints (may itself be a joint).
   * @param joint_nodes Joint i -> node index.
   * @param joint_parents Parent joint index, INVALID_INDEX for roots; joint_parents[i] < i.
   * @param inverse_bind One matrix per joint. Skinning is world(joint) * inverse_bind * vertex.
   * @param metadata Range in SceneData::metadata.
   */
  struct Skeleton
  {
    StringView name{};
    u32 root_node{INVALID_INDEX};
    Span<const u32> joint_nodes{};
    Span<const u32> joint_parents{};
    Span<const glm::mat4> inverse_bind{};
    MetaRange metadata{};
  };

  /** @brief What happens outside a clip's key range. */
  enum class EExtrapolation : i32
  {
    Constant = 0,
    Repeat = 1,
    Mirror = 2,
  };

  /** @brief The node property a channel animates. */
  enum class EChannelPath : i32
  {
    Translation = 0, ///< 3 floats per key.
    Rotation = 1,    ///< 4 floats per key: a unit quaternion x, y, z, w, sign-continuous.
    Scale = 2,       ///< 3 floats per key.
    MorphWeights = 3, ///< One float per morph target of the node's meshes.
  };

  /** @brief Interpolation between keys. */
  enum class EInterpolation : i32
  {
    Step = 0,
    Linear = 1,
    CubicSpline = 2,
  };

  /**
   * @brief One animated property of one node.
   * @param node Target node.
   * @param path The property.
   * @param interpolation Step, Linear or CubicSpline.
   * @param width Floats per key (see EChannelPath).
   * @param times Key times in seconds, strictly increasing.
   * @param values key_count * width floats.
   * @param in_tangents CubicSpline only: same shape as values. Otherwise empty.
   * @param out_tangents CubicSpline only: same shape as values. Otherwise empty.
   */
  struct Channel
  {
    u32 node{INVALID_INDEX};
    EChannelPath path{EChannelPath::Translation};
    EInterpolation interpolation{EInterpolation::Linear};
    u32 width{3};
    Span<const f32> times{};
    Span<const f32> values{};
    Span<const f32> in_tangents{};
    Span<const f32> out_tangents{};
  };

  /**
   * @brief An animation clip.
   * @param name UTF-8 name (may be empty).
   * @param duration Seconds; at least the last key time of every channel.
   * @param pre, post Behaviour before the first and after the last key.
   * @param channels The animated properties.
   * @param metadata Range in SceneData::metadata.
   */
  struct AnimationClip
  {
    StringView name{};
    f32 duration{0.0f};
    EExtrapolation pre{EExtrapolation::Constant};
    EExtrapolation post{EExtrapolation::Constant};
    Span<const Channel> channels{};
    MetaRange metadata{};
  };

  /** @brief Layout of a baked clip. Both use 12 floats per joint per frame. */
  enum class EBakeLayout : i32
  {
    LocalTrs = 0,     ///< Translation (3), rotation (4), scale (3), 2 floats of padding.
    SkinMatrices = 1, ///< world * inverse_bind as a column-major mat3x4.
  };

  /**
   * @brief A clip sampled at a fixed rate for one skeleton (EProcessSteps::BakeAnimation).
   * @param clip Source clip index.
   * @param skeleton Skeleton index.
   * @param frame_rate Frames per second.
   * @param frame_count Number of frames.
   * @param joint_count Joints per frame.
   * @param layout LocalTrs or SkinMatrices.
   * @param data frame_count * joint_count * 12 floats, one contiguous block.
   */
  struct BakedClip
  {
    u32 clip{INVALID_INDEX};
    u32 skeleton{INVALID_INDEX};
    f32 frame_rate{30.0f};
    u32 frame_count{0};
    u32 joint_count{0};
    EBakeLayout layout{EBakeLayout::LocalTrs};
    Span<const f32> data{};
  };

  // -----------------------------------------------------------------------------
  // Scene records: cameras and lights
  // -----------------------------------------------------------------------------

  /** @brief Camera projection. */
  enum class ECameraType : i32
  {
    Perspective = 0,
    Orthographic = 1,
  };

  /**
   * @brief A camera. It looks down -Z of the node that holds it.
   * @param yfov Perspective: vertical field of view in radians.
   * @param aspect_ratio Perspective: 0 means use the viewport's.
   * @param xmag, ymag Orthographic: half extents.
   * @param znear, zfar Clip planes; zfar may be +infinity for perspective.
   */
  struct Camera
  {
    StringView name{};
    ECameraType type{ECameraType::Perspective};
    f32 yfov{0.8f};
    f32 aspect_ratio{0.0f};
    f32 xmag{1.0f};
    f32 ymag{1.0f};
    f32 znear{0.1f};
    f32 zfar{1000.0f};
    MetaRange metadata{};
  };

  /** @brief Light type (KHR_lights_punctual). */
  enum class ELightType : i32
  {
    Directional = 0,
    Point = 1,
    Spot = 2,
  };

  /**
   * @brief A light. It points along -Z of the node that holds it.
   * @param color Linear RGB.
   * @param intensity Candela for point and spot lights, lux for directional lights.
   * @param range 0 means infinite.
   * @param inner_cone, outer_cone Spot lights only, in radians.
   */
  struct Light
  {
    StringView name{};
    ELightType type{ELightType::Point};
    glm::vec3 color{1.0f};
    f32 intensity{1.0f};
    f32 range{0.0f};
    f32 inner_cone{0.0f};
    f32 outer_cone{0.785398f};
    MetaRange metadata{};
  };

  // -----------------------------------------------------------------------------
  // Scene
  // -----------------------------------------------------------------------------

  /**
   * @brief Information about the source file. The source_* fields describe the file before
   * conversion to Impaws conventions (right-handed, +Y up, metres) and are for information only.
   */
  struct SceneInfo
  {
    EFormat source_format{EFormat::Unknown};
    StringView format_version{};
    StringView generator{};
    StringView copyright{};
    EUpAxis source_up_axis{EUpAxis::Unknown};
    EHandedness source_handedness{EHandedness::Unknown};
    f64 source_unit_to_metres{1.0};
  };

  /**
   * @brief Everything an import produces. All of it lives in the scene's arena and is read-only;
   * spans and strings stay valid until the Scene is destroyed. Records refer to each other by u32
   * index into these tables, with INVALID_INDEX for "none".
   */
  struct SceneData
  {
    SceneInfo info{};
    glm::dvec3 origin{0.0}; ///< Offset removed by EImportFlags::RebaseLargeCoordinates.

    Span<const Node> nodes{};    ///< Depth-first pre-order.
    Span<const u32> root_nodes{}; ///< Several roots allowed.

    Span<const Mesh> meshes{};
    Span<const Material> materials{}; ///< Always at least one.
    Span<const Texture> textures{};
    Span<const ImageData> images{};
    Span<const Skeleton> skeletons{};
    Span<const AnimationClip> clips{};
    Span<const BakedClip> baked_clips{}; ///< Empty unless EProcessSteps::BakeAnimation ran.
    Span<const Camera> cameras{};
    Span<const Light> lights{};

    Span<const MetadataEntry> metadata{};
    MetaRange scene_metadata{};
  };

  // -----------------------------------------------------------------------------
  // Callbacks
  // -----------------------------------------------------------------------------

  /**
   * @brief Called with the progress of an operation.
   * @param user_data User pointer from the options.
   * @param fraction Progress in [0, 1].
   * @return false to cancel the operation (it then fails with EStatus::Cancelled).
   */
  using ProgressCallback = bool (*)(void *user_data, f32 fraction);

  /**
   * @brief Called for every report entry as soon as it is produced.
   * @param user_data User pointer from the options.
   * @param entry The entry.
   */
  using LogCallback = void (*)(void *user_data, const ReportEntry &entry);

  /**
   * @brief Callbacks Impaws uses to read the files a model refers to (.mtl, .bin, textures).
   * Paths passed to open() are relative to the main file and already checked against the sandbox.
   * Every callback returns 0 on success.
   * @param user_data Passed back to every callback.
   * @param open Opens @p path and stores an opaque handle in @p out_file.
   * @param size Stores the file's size in bytes.
   * @param read Reads up to @p size bytes at @p offset; stores how many were read.
   * @param close Closes the file.
   */
  struct FileSystem
  {
    void *user_data{nullptr};
    i32 (*open)(void *user_data, const char *path, void **out_file){nullptr};
    i32 (*size)(void *user_data, void *file, u64 *out_size){nullptr};
    i32 (*read)(void *user_data, void *file, u64 offset, void *buffer, u64 size, u64 *out_read){nullptr};
    void (*close)(void *user_data, void *file){nullptr};
  };

  /**
   * @brief An allocator for a scene's arena blocks and the operation's temporary memory.
   * @param alloc Returns @p size bytes aligned to @p align, or null.
   * @param free Frees a block from alloc with the same size and alignment.
   */
  struct Allocator
  {
    void *user_data{nullptr};
    void *(*alloc)(void *user_data, usize size, usize align){nullptr};
    void (*free)(void *user_data, void *ptr, usize size, usize align){nullptr};
  };

  // -----------------------------------------------------------------------------
  // Options
  // -----------------------------------------------------------------------------

  /**
   * @brief Safety limits for one operation. Exceeding any of them fails with
   * EStatus::LimitExceeded.
   */
  struct Limits
  {
    u64 max_input_bytes{u64{2} << 30};   ///< Size of the main file and of each referenced file.
    u64 max_arena_bytes{u64{4} << 30};   ///< Total size of the scene's arena.
    u32 max_vertices{1u << 28};          ///< Vertices per mesh.
    u32 max_indices{1u << 30};           ///< Indices per mesh.
    u32 max_node_depth{1024};            ///< Depth of the node hierarchy.
    u32 max_texture_dimension{16384};    ///< Width or height of a decoded image.
    u32 max_external_files{1024};        ///< Files read in addition to the main one.
  };

  /** @brief Options for import_memory() and import_file(). */
  struct ImportOptions
  {
    EImportFlags flags{EImportFlags::None};
    u32 scene_index{INVALID_INDEX};  ///< glTF: which scene to import; INVALID_INDEX = the file's default.
    f32 curve_tolerance{1.0e-4f};    ///< Allowed error when converting Euler and per-axis curves.
    Limits limits{};
    const FileSystem *file_system{nullptr}; ///< Null: the sandboxed default.
    const Allocator *allocator{nullptr};    ///< Null: Auxid's heap.
    ProgressCallback progress{nullptr};
    void *progress_user_data{nullptr};
    LogCallback log{nullptr};
    void *log_user_data{nullptr};
  };

  /** @brief Options for process(). */
  struct ProcessOptions
  {
    EProcessSteps steps{EProcessSteps::None};
    f32 normal_smoothing_angle{1.0472f};  ///< GenerateNormals: radians (60 degrees).
    f32 weld_epsilon{0.0f};               ///< WeldVertices: 0 = exact.
    u32 max_weights{4};                   ///< LimitWeights.
    f32 bake_frame_rate{30.0f};           ///< BakeAnimation.
    EBakeLayout bake_layout{EBakeLayout::LocalTrs};
    Limits limits{};
    const Allocator *allocator{nullptr};
    ProgressCallback progress{nullptr};
    void *progress_user_data{nullptr};
    LogCallback log{nullptr};
    void *log_user_data{nullptr};
  };

  /** @brief Options for export_memory() and export_file(). */
  struct ExportOptions
  {
    EExportFlags flags{EExportFlags::None};
    const Allocator *allocator{nullptr};
    LogCallback log{nullptr};
    void *log_user_data{nullptr};
  };

  /** @brief Pixel format of a decoded image. */
  enum class EPixelFormat : i32
  {
    Rgba8 = 0,   ///< 8 bits per channel, as stored (sRGB stays sRGB).
    Rgba16 = 1,  ///< 16 bits per channel.
    Rgba32F = 2, ///< 32-bit float per channel.
  };

  /** @brief Options for decode_image(). */
  struct DecodeOptions
  {
    EPixelFormat format{EPixelFormat::Rgba8};
    u32 resize_width{0};  ///< 0: keep the image's width (stb_image_resize2 is used otherwise).
    u32 resize_height{0}; ///< 0: keep the image's height.
    Limits limits{};
    const FileSystem *file_system{nullptr}; ///< For External images. Null: the sandboxed default.
  };

  // -----------------------------------------------------------------------------
  // Results
  // -----------------------------------------------------------------------------

  /** @brief One file written by an export. */
  struct ExportedFile
  {
    String name{};   ///< File name, relative to the main file (the main file is first).
    Vec<u8> bytes{};
  };

  /**
   * @brief Pixels from decode_image(), owned by the caller.
   * @param width, height Size in pixels.
   * @param format Pixel format.
   * @param pixels width * height pixels, rows top to bottom, tightly packed.
   */
  struct DecodedImage
  {
    u32 width{0};
    u32 height{0};
    EPixelFormat format{EPixelFormat::Rgba8};
    Vec<u8> pixels{};
  };
} // namespace impw

// -----------------------------------------------------------------------------
// Layout checks: the C API hands these out as plain float arrays.
// -----------------------------------------------------------------------------

static_assert(sizeof(glm::vec2) == 2 * sizeof(float));
static_assert(sizeof(glm::vec3) == 3 * sizeof(float));
static_assert(sizeof(glm::vec4) == 4 * sizeof(float));
static_assert(sizeof(glm::quat) == 4 * sizeof(float));
static_assert(sizeof(glm::mat4) == 16 * sizeof(float));
static_assert(sizeof(glm::u16vec4) == 4 * sizeof(unsigned short));
