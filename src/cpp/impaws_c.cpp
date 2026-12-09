// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// The C API: a thin shim over the C++ API. Handles are heap objects, views are filled from the
// scene's own data without copying, and every failure also lands in an optional report.

#include <impaws/impaws.h>

#include <auxid/macros.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <utility>

import auxid;
import impaws;

#include "impaws_c_handles.hpp"

// -----------------------------------------------------------------------------
// Layout checks: the getters hand out the scene's own memory as C types.
// -----------------------------------------------------------------------------

namespace
{
  using au::i32;
  using au::u32;

  template<typename C, typename G> constexpr bool SAME_LAYOUT = sizeof(C) == sizeof(G) && alignof(C) == alignof(G);

  static_assert(SAME_LAYOUT<ImpawsVec2, decltype(impw::UvSet::uv)::element_type>);
  static_assert(SAME_LAYOUT<ImpawsVec3, decltype(impw::Mesh::positions)::element_type>);
  static_assert(SAME_LAYOUT<ImpawsVec4, decltype(impw::Mesh::tangents)::element_type>);
  static_assert(SAME_LAYOUT<ImpawsQuat, decltype(impw::Node::rotation)>);
  static_assert(SAME_LAYOUT<ImpawsMat4, decltype(impw::Node::world_matrix)>);
  static_assert(SAME_LAYOUT<ImpawsU16Vec4, decltype(impw::SkinInfluences::joints)::element_type>);
  static_assert(SAME_LAYOUT<ImpawsDVec3, decltype(impw::SceneData::origin)>);
  static_assert(sizeof(ImpawsStringView::size) == sizeof(uint32_t));

  static_assert(static_cast<i32>(impw::EStatus::Ok) == IMPAWS_STATUS_OK);
  static_assert(static_cast<i32>(impw::EStatus::InvalidArgument) == IMPAWS_STATUS_INVALID_ARGUMENT);
  static_assert(static_cast<i32>(impw::EStatus::OutOfMemory) == IMPAWS_STATUS_OUT_OF_MEMORY);
  static_assert(static_cast<i32>(impw::EStatus::IoError) == IMPAWS_STATUS_IO_ERROR);
  static_assert(static_cast<i32>(impw::EStatus::Unsupported) == IMPAWS_STATUS_UNSUPPORTED);
  static_assert(static_cast<i32>(impw::EStatus::ParseError) == IMPAWS_STATUS_PARSE_ERROR);
  static_assert(static_cast<i32>(impw::EStatus::LimitExceeded) == IMPAWS_STATUS_LIMIT_EXCEEDED);
  static_assert(static_cast<i32>(impw::EStatus::ValidationFailed) == IMPAWS_STATUS_VALIDATION_FAILED);
  static_assert(static_cast<i32>(impw::EStatus::Cancelled) == IMPAWS_STATUS_CANCELLED);
  static_assert(static_cast<i32>(impw::EStatus::Internal) == IMPAWS_STATUS_INTERNAL);

  static_assert(static_cast<i32>(impw::ESeverity::Info) == IMPAWS_SEVERITY_INFO);
  static_assert(static_cast<i32>(impw::ESeverity::Warning) == IMPAWS_SEVERITY_WARNING);
  static_assert(static_cast<i32>(impw::ESeverity::Error) == IMPAWS_SEVERITY_ERROR);

  static_assert(static_cast<i32>(impw::EFormat::Unknown) == IMPAWS_FORMAT_UNKNOWN);
  static_assert(static_cast<i32>(impw::EFormat::Gltf) == IMPAWS_FORMAT_GLTF);
  static_assert(static_cast<i32>(impw::EFormat::Glb) == IMPAWS_FORMAT_GLB);
  static_assert(static_cast<i32>(impw::EFormat::Fbx) == IMPAWS_FORMAT_FBX);
  static_assert(static_cast<i32>(impw::EFormat::Obj) == IMPAWS_FORMAT_OBJ);
  static_assert(static_cast<i32>(impw::EFormat::Stl) == IMPAWS_FORMAT_STL);
  static_assert(static_cast<i32>(impw::EFormat::Ply) == IMPAWS_FORMAT_PLY);

  static_assert(static_cast<i32>(impw::EUpAxis::Unknown) == IMPAWS_UP_AXIS_UNKNOWN);
  static_assert(static_cast<i32>(impw::EUpAxis::PositiveX) == IMPAWS_UP_AXIS_POSITIVE_X);
  static_assert(static_cast<i32>(impw::EUpAxis::NegativeX) == IMPAWS_UP_AXIS_NEGATIVE_X);
  static_assert(static_cast<i32>(impw::EUpAxis::PositiveY) == IMPAWS_UP_AXIS_POSITIVE_Y);
  static_assert(static_cast<i32>(impw::EUpAxis::NegativeY) == IMPAWS_UP_AXIS_NEGATIVE_Y);
  static_assert(static_cast<i32>(impw::EUpAxis::PositiveZ) == IMPAWS_UP_AXIS_POSITIVE_Z);
  static_assert(static_cast<i32>(impw::EUpAxis::NegativeZ) == IMPAWS_UP_AXIS_NEGATIVE_Z);

  static_assert(static_cast<i32>(impw::EHandedness::Unknown) == IMPAWS_HANDEDNESS_UNKNOWN);
  static_assert(static_cast<i32>(impw::EHandedness::Right) == IMPAWS_HANDEDNESS_RIGHT);
  static_assert(static_cast<i32>(impw::EHandedness::Left) == IMPAWS_HANDEDNESS_LEFT);

  static_assert(static_cast<i32>(impw::EPrimitive::Points) == IMPAWS_PRIMITIVE_POINTS);
  static_assert(static_cast<i32>(impw::EPrimitive::Lines) == IMPAWS_PRIMITIVE_LINES);
  static_assert(static_cast<i32>(impw::EPrimitive::Triangles) == IMPAWS_PRIMITIVE_TRIANGLES);

  static_assert(static_cast<i32>(impw::EScalarType::F32) == IMPAWS_SCALAR_F32);
  static_assert(static_cast<i32>(impw::EScalarType::U8) == IMPAWS_SCALAR_U8);
  static_assert(static_cast<i32>(impw::EScalarType::U16) == IMPAWS_SCALAR_U16);
  static_assert(static_cast<i32>(impw::EScalarType::U32) == IMPAWS_SCALAR_U32);
  static_assert(static_cast<i32>(impw::EScalarType::I8) == IMPAWS_SCALAR_I8);
  static_assert(static_cast<i32>(impw::EScalarType::I16) == IMPAWS_SCALAR_I16);
  static_assert(static_cast<i32>(impw::EScalarType::I32) == IMPAWS_SCALAR_I32);
  static_assert(static_cast<i32>(impw::EScalarType::Unorm8) == IMPAWS_SCALAR_UNORM8);
  static_assert(static_cast<i32>(impw::EScalarType::Unorm16) == IMPAWS_SCALAR_UNORM16);
  static_assert(static_cast<i32>(impw::EScalarType::Snorm8) == IMPAWS_SCALAR_SNORM8);
  static_assert(static_cast<i32>(impw::EScalarType::Snorm16) == IMPAWS_SCALAR_SNORM16);

  static_assert(static_cast<i32>(impw::EAlphaMode::Opaque) == IMPAWS_ALPHA_MODE_OPAQUE);
  static_assert(static_cast<i32>(impw::EAlphaMode::Mask) == IMPAWS_ALPHA_MODE_MASK);
  static_assert(static_cast<i32>(impw::EAlphaMode::Blend) == IMPAWS_ALPHA_MODE_BLEND);

  static_assert(static_cast<i32>(impw::ELegacyShading::Unknown) == IMPAWS_LEGACY_SHADING_UNKNOWN);
  static_assert(static_cast<i32>(impw::ELegacyShading::Lambert) == IMPAWS_LEGACY_SHADING_LAMBERT);
  static_assert(static_cast<i32>(impw::ELegacyShading::Phong) == IMPAWS_LEGACY_SHADING_PHONG);
  static_assert(static_cast<i32>(impw::ELegacyShading::Blinn) == IMPAWS_LEGACY_SHADING_BLINN);

  static_assert(static_cast<i32>(impw::EFilter::Linear) == IMPAWS_FILTER_LINEAR);
  static_assert(static_cast<i32>(impw::EFilter::Nearest) == IMPAWS_FILTER_NEAREST);

  static_assert(static_cast<i32>(impw::EMipmapMode::None) == IMPAWS_MIPMAP_MODE_NONE);
  static_assert(static_cast<i32>(impw::EMipmapMode::Nearest) == IMPAWS_MIPMAP_MODE_NEAREST);
  static_assert(static_cast<i32>(impw::EMipmapMode::Linear) == IMPAWS_MIPMAP_MODE_LINEAR);

  static_assert(static_cast<i32>(impw::EWrap::Repeat) == IMPAWS_WRAP_REPEAT);
  static_assert(static_cast<i32>(impw::EWrap::ClampToEdge) == IMPAWS_WRAP_CLAMP_TO_EDGE);
  static_assert(static_cast<i32>(impw::EWrap::MirroredRepeat) == IMPAWS_WRAP_MIRRORED_REPEAT);

  static_assert(static_cast<i32>(impw::EImageSource::Embedded) == IMPAWS_IMAGE_SOURCE_EMBEDDED);
  static_assert(static_cast<i32>(impw::EImageSource::External) == IMPAWS_IMAGE_SOURCE_EXTERNAL);

  static_assert(static_cast<i32>(impw::EImageEncoding::Unknown) == IMPAWS_IMAGE_ENCODING_UNKNOWN);
  static_assert(static_cast<i32>(impw::EImageEncoding::Png) == IMPAWS_IMAGE_ENCODING_PNG);
  static_assert(static_cast<i32>(impw::EImageEncoding::Jpeg) == IMPAWS_IMAGE_ENCODING_JPEG);
  static_assert(static_cast<i32>(impw::EImageEncoding::Ktx2) == IMPAWS_IMAGE_ENCODING_KTX2);
  static_assert(static_cast<i32>(impw::EImageEncoding::Dds) == IMPAWS_IMAGE_ENCODING_DDS);
  static_assert(static_cast<i32>(impw::EImageEncoding::Webp) == IMPAWS_IMAGE_ENCODING_WEBP);
  static_assert(static_cast<i32>(impw::EImageEncoding::Rgba8Raw) == IMPAWS_IMAGE_ENCODING_RGBA8_RAW);

  static_assert(static_cast<i32>(impw::EExtrapolation::Constant) == IMPAWS_EXTRAPOLATION_CONSTANT);
  static_assert(static_cast<i32>(impw::EExtrapolation::Repeat) == IMPAWS_EXTRAPOLATION_REPEAT);
  static_assert(static_cast<i32>(impw::EExtrapolation::Mirror) == IMPAWS_EXTRAPOLATION_MIRROR);

  static_assert(static_cast<i32>(impw::EChannelPath::Translation) == IMPAWS_CHANNEL_PATH_TRANSLATION);
  static_assert(static_cast<i32>(impw::EChannelPath::Rotation) == IMPAWS_CHANNEL_PATH_ROTATION);
  static_assert(static_cast<i32>(impw::EChannelPath::Scale) == IMPAWS_CHANNEL_PATH_SCALE);
  static_assert(static_cast<i32>(impw::EChannelPath::MorphWeights) == IMPAWS_CHANNEL_PATH_MORPH_WEIGHTS);

  static_assert(static_cast<i32>(impw::EInterpolation::Step) == IMPAWS_INTERPOLATION_STEP);
  static_assert(static_cast<i32>(impw::EInterpolation::Linear) == IMPAWS_INTERPOLATION_LINEAR);
  static_assert(static_cast<i32>(impw::EInterpolation::CubicSpline) == IMPAWS_INTERPOLATION_CUBIC_SPLINE);

  static_assert(static_cast<i32>(impw::EBakeLayout::LocalTrs) == IMPAWS_BAKE_LAYOUT_LOCAL_TRS);
  static_assert(static_cast<i32>(impw::EBakeLayout::SkinMatrices) == IMPAWS_BAKE_LAYOUT_SKIN_MATRICES);

  static_assert(static_cast<i32>(impw::ECameraType::Perspective) == IMPAWS_CAMERA_PERSPECTIVE);
  static_assert(static_cast<i32>(impw::ECameraType::Orthographic) == IMPAWS_CAMERA_ORTHOGRAPHIC);

  static_assert(static_cast<i32>(impw::ELightType::Directional) == IMPAWS_LIGHT_DIRECTIONAL);
  static_assert(static_cast<i32>(impw::ELightType::Point) == IMPAWS_LIGHT_POINT);
  static_assert(static_cast<i32>(impw::ELightType::Spot) == IMPAWS_LIGHT_SPOT);

  static_assert(static_cast<i32>(impw::EMetaType::Bool) == IMPAWS_META_BOOL);
  static_assert(static_cast<i32>(impw::EMetaType::I64) == IMPAWS_META_I64);
  static_assert(static_cast<i32>(impw::EMetaType::F64) == IMPAWS_META_F64);
  static_assert(static_cast<i32>(impw::EMetaType::String) == IMPAWS_META_STRING);
  static_assert(static_cast<i32>(impw::EMetaType::Vec3) == IMPAWS_META_VEC3);
  static_assert(static_cast<i32>(impw::EMetaType::Bytes) == IMPAWS_META_BYTES);

  static_assert(static_cast<i32>(impw::EPixelFormat::Rgba8) == IMPAWS_PIXEL_FORMAT_RGBA8);
  static_assert(static_cast<i32>(impw::EPixelFormat::Rgba16) == IMPAWS_PIXEL_FORMAT_RGBA16);
  static_assert(static_cast<i32>(impw::EPixelFormat::Rgba32F) == IMPAWS_PIXEL_FORMAT_RGBA32F);

  static_assert(static_cast<u32>(impw::ENodeFlags::NonTrs) == IMPAWS_NODE_NON_TRS);

  static_assert(static_cast<u32>(impw::EMaterialFlags::DoubleSided) == IMPAWS_MATERIAL_DOUBLE_SIDED);
  static_assert(static_cast<u32>(impw::EMaterialFlags::Unlit) == IMPAWS_MATERIAL_UNLIT);

  static_assert(static_cast<u32>(impw::EMaterialExtensions::Ior) == IMPAWS_MATERIAL_EXT_IOR);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Specular) == IMPAWS_MATERIAL_EXT_SPECULAR);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Clearcoat) == IMPAWS_MATERIAL_EXT_CLEARCOAT);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Sheen) == IMPAWS_MATERIAL_EXT_SHEEN);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Transmission) == IMPAWS_MATERIAL_EXT_TRANSMISSION);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Volume) == IMPAWS_MATERIAL_EXT_VOLUME);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Anisotropy) == IMPAWS_MATERIAL_EXT_ANISOTROPY);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Iridescence) == IMPAWS_MATERIAL_EXT_IRIDESCENCE);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::EmissiveStrength) == IMPAWS_MATERIAL_EXT_EMISSIVE_STRENGTH);
  static_assert(static_cast<u32>(impw::EMaterialExtensions::Legacy) == IMPAWS_MATERIAL_EXT_LEGACY);

  static_assert(static_cast<u32>(impw::EImportFlags::NoExternalFiles) == IMPAWS_IMPORT_NO_EXTERNAL_FILES);
  static_assert(static_cast<u32>(impw::EImportFlags::RebaseLargeCoordinates) == IMPAWS_IMPORT_REBASE_LARGE_COORDINATES);

  static_assert(static_cast<u32>(impw::EProcessSteps::GenerateNormals) == IMPAWS_PROCESS_GENERATE_NORMALS);
  static_assert(static_cast<u32>(impw::EProcessSteps::GenerateTangents) == IMPAWS_PROCESS_GENERATE_TANGENTS);
  static_assert(static_cast<u32>(impw::EProcessSteps::WeldVertices) == IMPAWS_PROCESS_WELD_VERTICES);
  static_assert(static_cast<u32>(impw::EProcessSteps::LimitWeights) == IMPAWS_PROCESS_LIMIT_WEIGHTS);
  static_assert(static_cast<u32>(impw::EProcessSteps::OptimizeVertexCache) == IMPAWS_PROCESS_OPTIMIZE_VERTEX_CACHE);
  static_assert(static_cast<u32>(impw::EProcessSteps::OptimizeOverdraw) == IMPAWS_PROCESS_OPTIMIZE_OVERDRAW);
  static_assert(static_cast<u32>(impw::EProcessSteps::OptimizeVertexFetch) == IMPAWS_PROCESS_OPTIMIZE_VERTEX_FETCH);
  static_assert(static_cast<u32>(impw::EProcessSteps::FlattenHierarchy) == IMPAWS_PROCESS_FLATTEN_HIERARCHY);
  static_assert(static_cast<u32>(impw::EProcessSteps::OptimizeScene) == IMPAWS_PROCESS_OPTIMIZE_SCENE);
  static_assert(static_cast<u32>(impw::EProcessSteps::BakeAnimation) == IMPAWS_PROCESS_BAKE_ANIMATION);
  static_assert(static_cast<u32>(impw::EProcessSteps::ConvertToLeftHanded) == IMPAWS_PROCESS_CONVERT_TO_LEFT_HANDED);
  static_assert(static_cast<u32>(impw::EProcessSteps::FlipUvOrigin) == IMPAWS_PROCESS_FLIP_UV_ORIGIN);
  static_assert(static_cast<u32>(impw::EProcessSteps::FlipWindingOrder) == IMPAWS_PROCESS_FLIP_WINDING_ORDER);

  static_assert(static_cast<u32>(impw::EExportFlags::Ascii) == IMPAWS_EXPORT_ASCII);
  static_assert(static_cast<u32>(impw::EExportFlags::EmbedImages) == IMPAWS_EXPORT_EMBED_IMAGES);

  static_assert(impw::INVALID_INDEX == IMPAWS_INVALID_INDEX);
  static_assert(impw::VERSION_MAJOR == IMPAWS_VERSION_MAJOR);
  static_assert(impw::VERSION_MINOR == IMPAWS_VERSION_MINOR);
  static_assert(impw::VERSION_PATCH == IMPAWS_VERSION_PATCH);
  static_assert(impw::VERSION == IMPAWS_HEADER_VERSION);

  // -----------------------------------------------------------------------------
  // Threads
  // -----------------------------------------------------------------------------

  /**
   * @brief Makes sure the calling thread can use Auxid's heap for as long as the object lives.
   *
   * C callers can't hold an Auxid thread guard, and the C API may be called from any thread. A
   * thread that is already set up (the caller's own guard) is left alone.
   */
  // -----------------------------------------------------------------------------
  // Small conversions
  // -----------------------------------------------------------------------------

  template<typename C, typename G> auto pod_cast(const G &value) -> C
  {
    static_assert(sizeof(C) == sizeof(G));
    C result;
    // SAFETY: both are plain structs of the same size (checked above) with the same layout.
    AU_UNSAFE std::memcpy(&result, &value, sizeof(C));
    return result;
  }

  auto to_c(au::StringView text) -> ImpawsStringView
  {
    return ImpawsStringView{text.data(), static_cast<uint32_t>(text.size())};
  }

  auto to_c(const au::String &text) -> ImpawsStringView
  {
    return ImpawsStringView{text.data(), static_cast<uint32_t>(text.size())};
  }

  auto to_c(au::Span<const au::u8> bytes) -> ImpawsBytes
  {
    return ImpawsBytes{bytes.data(), static_cast<uint64_t>(bytes.size())};
  }

  auto to_c(au::Span<const au::u32> span) -> ImpawsU32Span
  {
    return ImpawsU32Span{span.data(), static_cast<uint32_t>(span.size())};
  }

  auto to_c(au::Span<const au::f32> span) -> ImpawsF32Span
  {
    return ImpawsF32Span{span.data(), static_cast<uint32_t>(span.size())};
  }

  // SAFETY (the reinterpret_casts below): the layout checks above prove the glm and C types have the
  // same size and alignment, and the C types are plain float and integer members.
  template<typename C, typename G> auto to_c_ptr(const G *data) -> const C *
  {
    static_assert(SAME_LAYOUT<C, G>);
    AU_UNSAFE return reinterpret_cast<const C *>(data);
  }

  template<typename S, typename G> auto to_c_span(au::Span<const G> span) -> S
  {
    using C = std::remove_cvref_t<decltype(*S{}.data)>;
    return S{to_c_ptr<C>(span.data()), static_cast<uint32_t>(span.size())};
  }

  auto to_c(const impw::MetaRange &range) -> ImpawsMetaRange
  {
    return ImpawsMetaRange{range.begin, range.count};
  }

  auto to_c(const impw::TextureRef &ref) -> ImpawsTextureRef
  {
    ImpawsTextureRef out{};
    out.texture = ref.texture;
    out.uv_set = ref.uv_set;
    out.scale = ref.scale;
    out.transform.offset = pod_cast<ImpawsVec2>(ref.transform.offset);
    out.transform.rotation = ref.transform.rotation;
    out.transform.scale = pod_cast<ImpawsVec2>(ref.transform.scale);
    return out;
  }

  // -----------------------------------------------------------------------------
  // Views and options
  // -----------------------------------------------------------------------------

  /**
   * @brief Copies a finished view to the caller, as far as the caller's struct_size reaches.
   *
   * The caller's struct_size is left as it was set. A struct_size that can't even hold itself is a
   * mistake and fails.
   */
  template<typename T> auto write_view(const T &view, T *out) -> ImpawsStatus
  {
    const uint32_t size = out->struct_size;
    if (size < sizeof(uint32_t))
      return IMPAWS_STATUS_INVALID_ARGUMENT;

    const size_t count = size < sizeof(T) ? size : sizeof(T);
    // SAFETY: the caller promises that out points at struct_size writable bytes.
    AU_UNSAFE std::memcpy(out, &view, count);
    out->struct_size = size;
    return IMPAWS_STATUS_OK;
  }

  /** @brief Reads the part of an options struct that the caller's struct_size covers; the rest stays zero. */
  template<typename T> auto read_struct(const T *in, T &local) -> bool
  {
    local = T{};
    if (in == nullptr)
      return true;

    uint32_t size = 0;
    // SAFETY: every struct starts with its uint32_t struct_size, and the pointer is not null.
    AU_UNSAFE std::memcpy(&size, in, sizeof(size));
    if (size < sizeof(uint32_t))
      return false;

    const size_t count = size < sizeof(T) ? size : sizeof(T);
    // SAFETY: the caller promises that in points at struct_size readable bytes.
    AU_UNSAFE std::memcpy(&local, in, count);
    local.struct_size = static_cast<uint32_t>(count);
    return true;
  }

  auto convert_limits(const ImpawsLimits *limits, impw::Limits &out) -> bool
  {
    out = impw::Limits{};
    if (limits == nullptr)
      return true;
    ImpawsLimits in{};
    if (!read_struct(limits, in))
      return false;
    if (in.max_input_bytes != 0)
      out.max_input_bytes = in.max_input_bytes;
    if (in.max_arena_bytes != 0)
      out.max_arena_bytes = in.max_arena_bytes;
    if (in.max_vertices != 0)
      out.max_vertices = in.max_vertices;
    if (in.max_indices != 0)
      out.max_indices = in.max_indices;
    if (in.max_node_depth != 0)
      out.max_node_depth = in.max_node_depth;
    if (in.max_texture_dimension != 0)
      out.max_texture_dimension = in.max_texture_dimension;
    if (in.max_external_files != 0)
      out.max_external_files = in.max_external_files;
    return true;
  }

  auto bad_struct(const char *what) -> au::Error
  {
    return au::Error(au::ErrorDomain::App, IMPAWS_STATUS_INVALID_ARGUMENT,
                     au::String::format("{}: struct_size is smaller than a uint32_t", what));
  }

  /** @brief Bridges the C callbacks to the C++ ones. Lives as long as the operation. */
  struct CallbackBridge
  {
    ImpawsProgressCallback progress{nullptr};
    void *progress_user_data{nullptr};
    ImpawsLogCallback log{nullptr};
    void *log_user_data{nullptr};
  };

  auto to_c(const impw::ReportEntry &entry) -> ImpawsReportEntry
  {
    ImpawsReportEntry out{};
    out.struct_size = sizeof(ImpawsReportEntry);
    out.severity = static_cast<ImpawsSeverity>(entry.severity);
    out.status = static_cast<ImpawsStatus>(entry.status);
    out.domain = static_cast<int32_t>(entry.domain);
    out.code = entry.code;
    out.message = to_c(entry.message);
    out.source_file = to_c(entry.location.file);
    out.byte_offset = entry.location.byte_offset;
    out.line = entry.location.line;
    return out;
  }

  auto progress_trampoline(void *user_data, au::f32 fraction) -> bool
  {
    // SAFETY: user_data is the CallbackBridge that set this trampoline, alive for the operation.
    AU_UNSAFE const auto *bridge = static_cast<const CallbackBridge *>(user_data);
    return bridge->progress(bridge->progress_user_data, fraction) != 0;
  }

  auto log_trampoline(void *user_data, const impw::ReportEntry &entry) -> void
  {
    // SAFETY: user_data is the CallbackBridge that set this trampoline, alive for the operation.
    AU_UNSAFE const auto *bridge = static_cast<const CallbackBridge *>(user_data);
    const ImpawsReportEntry view = to_c(entry);
    bridge->log(bridge->log_user_data, &view);
  }

  /** @brief The C++ file system and allocator that a C pointer stands for; null when the C pointer is null. */
  struct ConvertedHooks
  {
    impw::FileSystem file_system{};
    impw::Allocator allocator{};
    CallbackBridge bridge{};

    ConvertedHooks() = default;
    ConvertedHooks(const ConvertedHooks &) = delete;
    auto operator=(const ConvertedHooks &) -> ConvertedHooks & = delete;
  };

  auto convert_file_system(const ImpawsFileSystem *in, ConvertedHooks &hooks) -> au::Result<const impw::FileSystem *>
  {
    if (in == nullptr)
      return static_cast<const impw::FileSystem *>(nullptr);

    ImpawsFileSystem local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("file_system"));

    hooks.file_system.user_data = local.user_data;
    hooks.file_system.open = local.open;
    hooks.file_system.size = local.size;
    hooks.file_system.read = local.read;
    hooks.file_system.close = local.close;
    return static_cast<const impw::FileSystem *>(&hooks.file_system);
  }

  auto convert_allocator(const ImpawsAllocator *in, ConvertedHooks &hooks) -> au::Result<const impw::Allocator *>
  {
    if (in == nullptr)
      return static_cast<const impw::Allocator *>(nullptr);

    ImpawsAllocator local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("allocator"));

    hooks.allocator.user_data = local.user_data;
    hooks.allocator.alloc = local.alloc;
    hooks.allocator.free = local.free;
    return static_cast<const impw::Allocator *>(&hooks.allocator);
  }

  /** @brief Import options after conversion, with the storage their pointers refer to. */
  struct ImportRequest : ConvertedHooks
  {
    impw::ImportOptions options{};
  };

  auto convert_import_options(const ImpawsImportOptions *in, ImportRequest &out) -> au::Result<void>
  {
    ImpawsImportOptions local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("options"));

    out.options.flags = static_cast<impw::EImportFlags>(local.flags);
    out.options.scene_index = local.scene_index == 0 ? impw::INVALID_INDEX : local.scene_index - 1;
    if (local.curve_tolerance != 0.0f)
      out.options.curve_tolerance = local.curve_tolerance;
    if (!convert_limits(local.limits, out.options.limits))
      return au::fail(bad_struct("limits"));

    AU_TRY(out.options.file_system, convert_file_system(local.file_system, out));
    AU_TRY(out.options.allocator, convert_allocator(local.allocator, out));

    out.bridge = CallbackBridge{local.progress, local.progress_user_data, local.log, local.log_user_data};
    if (local.progress != nullptr)
    {
      out.options.progress = &progress_trampoline;
      out.options.progress_user_data = &out.bridge;
    }
    if (local.log != nullptr)
    {
      out.options.log = &log_trampoline;
      out.options.log_user_data = &out.bridge;
    }
    return {};
  }

  struct ProcessRequest : ConvertedHooks
  {
    impw::ProcessOptions options{};
  };

  auto convert_process_options(const ImpawsProcessOptions *in, ProcessRequest &out) -> au::Result<void>
  {
    ImpawsProcessOptions local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("options"));

    out.options.steps = static_cast<impw::EProcessSteps>(local.steps);
    if (local.normal_smoothing_angle != 0.0f)
      out.options.normal_smoothing_angle = local.normal_smoothing_angle;
    out.options.weld_epsilon = local.weld_epsilon;
    if (local.max_weights != 0)
      out.options.max_weights = local.max_weights;
    if (local.bake_frame_rate != 0.0f)
      out.options.bake_frame_rate = local.bake_frame_rate;
    out.options.bake_layout = static_cast<impw::EBakeLayout>(local.bake_layout);
    if (!convert_limits(local.limits, out.options.limits))
      return au::fail(bad_struct("limits"));

    AU_TRY(out.options.allocator, convert_allocator(local.allocator, out));

    out.bridge = CallbackBridge{local.progress, local.progress_user_data, local.log, local.log_user_data};
    if (local.progress != nullptr)
    {
      out.options.progress = &progress_trampoline;
      out.options.progress_user_data = &out.bridge;
    }
    if (local.log != nullptr)
    {
      out.options.log = &log_trampoline;
      out.options.log_user_data = &out.bridge;
    }
    return {};
  }

  struct ExportRequest : ConvertedHooks
  {
    impw::ExportOptions options{};
  };

  auto convert_export_options(const ImpawsExportOptions *in, ExportRequest &out) -> au::Result<void>
  {
    ImpawsExportOptions local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("options"));

    out.options.flags = static_cast<impw::EExportFlags>(local.flags);
    AU_TRY(out.options.allocator, convert_allocator(local.allocator, out));

    out.bridge = CallbackBridge{nullptr, nullptr, local.log, local.log_user_data};
    if (local.log != nullptr)
    {
      out.options.log = &log_trampoline;
      out.options.log_user_data = &out.bridge;
    }
    return {};
  }

  struct DecodeRequest : ConvertedHooks
  {
    impw::DecodeOptions options{};
  };

  auto convert_decode_options(const ImpawsDecodeOptions *in, DecodeRequest &out) -> au::Result<void>
  {
    ImpawsDecodeOptions local{};
    if (!read_struct(in, local))
      return au::fail(bad_struct("options"));

    out.options.format = static_cast<impw::EPixelFormat>(local.format);
    out.options.resize_width = local.resize_width;
    out.options.resize_height = local.resize_height;
    if (!convert_limits(local.limits, out.options.limits))
      return au::fail(bad_struct("limits"));
    AU_TRY(out.options.file_system, convert_file_system(local.file_system, out));
    return {};
  }

  // -----------------------------------------------------------------------------
  // Reports
  // -----------------------------------------------------------------------------

  /** @brief Collects the report of one C call and hands it over (or drops it) at the end. */
  class ReportSink
  {
public:
    explicit ReportSink(ImpawsReport **out_report) : m_out(out_report)
    {
      if (m_out != nullptr)
        *m_out = nullptr;
    }

    /** @brief The report for the C++ call to fill; null when the caller doesn't want one. */
    auto get() -> impw::Report *
    {
      return m_out != nullptr ? &m_report : nullptr;
    }

    /** @brief Records a failure that the C layer found itself, such as a bad argument. */
    auto record(const au::Error &error) -> ImpawsStatus
    {
      const impw::EStatus status = impw::status_of(error);
      if (m_out != nullptr)
      {
        impw::ReportEntry entry{};
        entry.severity = impw::ESeverity::Error;
        entry.status = status;
        entry.domain = error.domain;
        entry.code = error.code;
        entry.message = error.message.has_value() ? error.message->clone() : error.describe();
        m_report.add(std::move(entry));
      }
      return static_cast<ImpawsStatus>(status);
    }

    /** @brief Records a failure that the C layer found itself, with an explicit status and message. */
    auto record(impw::EStatus status, const char *message) -> ImpawsStatus
    {
      return record(au::Error(au::ErrorDomain::App, static_cast<i32>(status), au::String(message)));
    }

    /** @brief Hands the report to the caller. Call once, whether the operation worked or not. */
    auto finish() -> void
    {
      if (m_out == nullptr)
        return;
      auto box = au::make_box<ImpawsReport>();
      box->report = std::move(m_report);
      *m_out = box.release();
    }

private:
    ImpawsReport **m_out;
    impw::Report m_report{};
  };

  auto scene_data(const ImpawsScene *scene) -> const impw::SceneData *
  {
    if (scene == nullptr || !scene->scene.is_valid())
      return nullptr;
    return &scene->scene.data();
  }

  /** @brief Wraps a Scene made by an operation into a handle. */
  auto wrap_scene(impw::Scene &&scene) -> ImpawsScene *
  {
    auto box = au::make_box<ImpawsScene>();
    box->scene = std::move(scene);
    return box.release();
  }

  /** @brief The arguments every operation checks first. */
  auto check_scene_argument(const ImpawsScene *scene, const char *what) -> au::Result<void>
  {
    if (scene == nullptr)
      return au::fail(au::Error(au::ErrorDomain::App, IMPAWS_STATUS_INVALID_ARGUMENT,
                                au::String::format("{}: scene is NULL", what)));
    return {};
  }
} // namespace

// -----------------------------------------------------------------------------
// Version
// -----------------------------------------------------------------------------

uint32_t impaws_version(void)
{
  return impw::VERSION;
}

int32_t impaws_check_version(uint32_t header_version)
{
  const uint32_t header_major = header_version >> 22;
  const uint32_t header_minor = (header_version >> 12) & 0x3FFu;

  if (header_major != impw::VERSION_MAJOR)
    return IMPAWS_STATUS_UNSUPPORTED;

  // Before 1.0 every minor release may break the API. From 1.0 on, a library is compatible with
  // headers of its own major version that are not newer than itself.
  if (impw::VERSION_MAJOR == 0)
    return header_minor == impw::VERSION_MINOR ? IMPAWS_STATUS_OK : IMPAWS_STATUS_UNSUPPORTED;
  return header_minor <= impw::VERSION_MINOR ? IMPAWS_STATUS_OK : IMPAWS_STATUS_UNSUPPORTED;
}

// -----------------------------------------------------------------------------
// Status
// -----------------------------------------------------------------------------

const char *impaws_status_name(ImpawsStatus status)
{
  return impw::status_name(static_cast<impw::EStatus>(status));
}

// -----------------------------------------------------------------------------
// Reports
// -----------------------------------------------------------------------------

uint32_t impaws_report_entry_count(const ImpawsReport *report)
{
  if (report == nullptr)
    return 0;
  return static_cast<uint32_t>(report->report.entries().size());
}

ImpawsStatus impaws_report_get_entry(const ImpawsReport *report, uint32_t index, ImpawsReportEntry *out_entry)
{
  if (report == nullptr || out_entry == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const auto entries = report->report.entries();
  if (index >= entries.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  return write_view(to_c(entries[index]), out_entry);
}

void impaws_report_destroy(ImpawsReport *report)
{
  if (report == nullptr)
    return;
  au::Box<ImpawsReport> owner(report);
}

// -----------------------------------------------------------------------------
// Limits
// -----------------------------------------------------------------------------

ImpawsStatus impaws_limits_get_defaults(ImpawsLimits *out_limits)
{
  if (out_limits == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  const impw::Limits defaults{};
  ImpawsLimits view{};
  view.struct_size = sizeof(ImpawsLimits);
  view.max_input_bytes = defaults.max_input_bytes;
  view.max_arena_bytes = defaults.max_arena_bytes;
  view.max_vertices = defaults.max_vertices;
  view.max_indices = defaults.max_indices;
  view.max_node_depth = defaults.max_node_depth;
  view.max_texture_dimension = defaults.max_texture_dimension;
  view.max_external_files = defaults.max_external_files;

  return write_view(view, out_limits);
}

// -----------------------------------------------------------------------------
// Import
// -----------------------------------------------------------------------------

ImpawsStatus impaws_import_memory(const void *data, uint64_t size, const char *format_hint,
                                  const ImpawsImportOptions *options, ImpawsScene **out_scene,
                                  ImpawsReport **out_report)
{
  if (out_scene != nullptr)
    *out_scene = nullptr;
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  if (out_scene == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_import_memory: out_scene is NULL");
  }
  else if (data == nullptr && size != 0)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_import_memory: data is NULL");
  }
  else
  {
    ImportRequest request;
    auto converted = convert_import_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      // SAFETY: the caller promises that data points at size readable bytes.
      AU_UNSAFE const au::Span<const au::u8> bytes(static_cast<const au::u8 *>(data), static_cast<au::usize>(size));
      auto result = impw::import_memory(bytes, au::StringView(format_hint), request.options, sink.get());
      if (result.is_ok())
        *out_scene = wrap_scene(std::move(result.unwrap()));
      else
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
    }
  }

  sink.finish();
  return status;
}

ImpawsStatus impaws_import_file(const char *path, const ImpawsImportOptions *options, ImpawsScene **out_scene,
                                ImpawsReport **out_report)
{
  if (out_scene != nullptr)
    *out_scene = nullptr;
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  if (out_scene == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_import_file: out_scene is NULL");
  }
  else if (path == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_import_file: path is NULL");
  }
  else
  {
    ImportRequest request;
    auto converted = convert_import_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      auto result = impw::import_file(au::StringView(path), request.options, sink.get());
      if (result.is_ok())
        *out_scene = wrap_scene(std::move(result.unwrap()));
      else
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
    }
  }

  sink.finish();
  return status;
}

void impaws_scene_destroy(ImpawsScene *scene)
{
  if (scene == nullptr)
    return;
  au::Box<ImpawsScene> owner(scene);
}

// -----------------------------------------------------------------------------
// Scene
// -----------------------------------------------------------------------------

ImpawsStatus impaws_scene_get_counts(const ImpawsScene *scene, ImpawsSceneCounts *out_counts)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_counts == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsSceneCounts view{};
  view.struct_size = sizeof(view);
  view.nodes = static_cast<uint32_t>(data->nodes.size());
  view.root_nodes = static_cast<uint32_t>(data->root_nodes.size());
  view.meshes = static_cast<uint32_t>(data->meshes.size());
  view.materials = static_cast<uint32_t>(data->materials.size());
  view.textures = static_cast<uint32_t>(data->textures.size());
  view.images = static_cast<uint32_t>(data->images.size());
  view.skeletons = static_cast<uint32_t>(data->skeletons.size());
  view.clips = static_cast<uint32_t>(data->clips.size());
  view.baked_clips = static_cast<uint32_t>(data->baked_clips.size());
  view.cameras = static_cast<uint32_t>(data->cameras.size());
  view.lights = static_cast<uint32_t>(data->lights.size());
  view.metadata = static_cast<uint32_t>(data->metadata.size());
  return write_view(view, out_counts);
}

ImpawsStatus impaws_scene_get_info(const ImpawsScene *scene, ImpawsSceneInfo *out_info)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_info == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsSceneInfo view{};
  view.struct_size = sizeof(view);
  view.source_format = static_cast<ImpawsFormat>(data->info.source_format);
  view.format_version = to_c(data->info.format_version);
  view.generator = to_c(data->info.generator);
  view.copyright = to_c(data->info.copyright);
  view.source_up_axis = static_cast<ImpawsUpAxis>(data->info.source_up_axis);
  view.source_handedness = static_cast<ImpawsHandedness>(data->info.source_handedness);
  view.source_unit_to_metres = data->info.source_unit_to_metres;
  view.origin = pod_cast<ImpawsDVec3>(data->origin);
  view.root_nodes = to_c(data->root_nodes);
  view.metadata = to_c(data->scene_metadata);
  return write_view(view, out_info);
}

// ---- Nodes ----

ImpawsStatus impaws_scene_get_node(const ImpawsScene *scene, uint32_t index, ImpawsNode *out_node)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_node == nullptr || index >= data->nodes.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Node &node = data->nodes[index];

  ImpawsNode view{};
  view.struct_size = sizeof(view);
  view.name = to_c(node.name);
  view.parent = node.parent;
  view.children = to_c(node.children);
  view.meshes = to_c(node.meshes);
  view.camera = node.camera;
  view.light = node.light;
  view.translation = pod_cast<ImpawsVec3>(node.translation);
  view.rotation = pod_cast<ImpawsQuat>(node.rotation);
  view.scale = pod_cast<ImpawsVec3>(node.scale);
  view.local_matrix = pod_cast<ImpawsMat4>(node.local_matrix);
  view.world_matrix = pod_cast<ImpawsMat4>(node.world_matrix);
  view.flags = static_cast<uint32_t>(node.flags);
  view.metadata = to_c(node.metadata);
  return write_view(view, out_node);
}

// ---- Meshes ----

namespace
{
  /** @brief Mesh @p index of a scene, or null for a bad scene or index. */
  auto find_mesh(const ImpawsScene *scene, uint32_t index) -> const impw::Mesh *
  {
    const impw::SceneData *data = scene_data(scene);
    if (data == nullptr || index >= data->meshes.size())
      return nullptr;
    return &data->meshes[index];
  }
} // namespace

ImpawsStatus impaws_scene_get_mesh(const ImpawsScene *scene, uint32_t index, ImpawsMesh *out_mesh)
{
  const impw::Mesh *mesh = find_mesh(scene, index);
  if (mesh == nullptr || out_mesh == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsMesh view{};
  view.struct_size = sizeof(view);
  view.name = to_c(mesh->name);
  view.primitive = static_cast<ImpawsPrimitive>(mesh->primitive);
  view.vertex_count = mesh->vertex_count;
  view.material = mesh->material;
  view.skeleton = mesh->skeleton;
  view.bounds.min = pod_cast<ImpawsVec3>(mesh->bounds.min);
  view.bounds.max = pod_cast<ImpawsVec3>(mesh->bounds.max);
  view.indices = ImpawsIndexSpan{mesh->indices.data, mesh->indices.count, mesh->indices.index_size};
  view.positions = to_c_span<ImpawsVec3Span>(mesh->positions);
  view.normals = to_c_span<ImpawsVec3Span>(mesh->normals);
  view.tangents = to_c_span<ImpawsVec4Span>(mesh->tangents);
  view.uv_set_count = static_cast<uint32_t>(mesh->uv_sets.size());
  view.color_set_count = static_cast<uint32_t>(mesh->color_sets.size());
  view.skin_set_count = static_cast<uint32_t>(mesh->skin.size());
  view.morph_target_count = static_cast<uint32_t>(mesh->morph_targets.size());
  view.morph_default_weights = to_c(mesh->morph_default_weights);
  view.custom_attribute_count = static_cast<uint32_t>(mesh->custom.size());
  view.metadata = to_c(mesh->metadata);
  return write_view(view, out_mesh);
}

ImpawsStatus impaws_mesh_get_uv_set(const ImpawsScene *scene, uint32_t mesh, uint32_t set, ImpawsUvSet *out_set)
{
  const impw::Mesh *m = find_mesh(scene, mesh);
  if (m == nullptr || out_set == nullptr || set >= m->uv_sets.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsUvSet view{};
  view.struct_size = sizeof(view);
  view.name = to_c(m->uv_sets[set].name);
  view.uv = to_c_span<ImpawsVec2Span>(m->uv_sets[set].uv);
  return write_view(view, out_set);
}

ImpawsStatus impaws_mesh_get_color_set(const ImpawsScene *scene, uint32_t mesh, uint32_t set, ImpawsColorSet *out_set)
{
  const impw::Mesh *m = find_mesh(scene, mesh);
  if (m == nullptr || out_set == nullptr || set >= m->color_sets.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsColorSet view{};
  view.struct_size = sizeof(view);
  view.name = to_c(m->color_sets[set].name);
  view.rgba = to_c_span<ImpawsVec4Span>(m->color_sets[set].rgba);
  return write_view(view, out_set);
}

ImpawsStatus impaws_mesh_get_skin_set(const ImpawsScene *scene, uint32_t mesh, uint32_t set, ImpawsSkinSet *out_set)
{
  const impw::Mesh *m = find_mesh(scene, mesh);
  if (m == nullptr || out_set == nullptr || set >= m->skin.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsSkinSet view{};
  view.struct_size = sizeof(view);
  view.joints = to_c_span<ImpawsU16Vec4Span>(m->skin[set].joints);
  view.weights = to_c_span<ImpawsVec4Span>(m->skin[set].weights);
  return write_view(view, out_set);
}

ImpawsStatus impaws_mesh_get_morph_target(const ImpawsScene *scene, uint32_t mesh, uint32_t target,
                                          ImpawsMorphTarget *out_target)
{
  const impw::Mesh *m = find_mesh(scene, mesh);
  if (m == nullptr || out_target == nullptr || target >= m->morph_targets.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::MorphTarget &morph = m->morph_targets[target];

  ImpawsMorphTarget view{};
  view.struct_size = sizeof(view);
  view.name = to_c(morph.name);
  view.position_deltas = to_c_span<ImpawsVec3Span>(morph.position_deltas);
  view.normal_deltas = to_c_span<ImpawsVec3Span>(morph.normal_deltas);
  view.tangent_deltas = to_c_span<ImpawsVec3Span>(morph.tangent_deltas);
  return write_view(view, out_target);
}

ImpawsStatus impaws_mesh_get_custom_attribute(const ImpawsScene *scene, uint32_t mesh, uint32_t attribute,
                                              ImpawsCustomAttribute *out_attribute)
{
  const impw::Mesh *m = find_mesh(scene, mesh);
  if (m == nullptr || out_attribute == nullptr || attribute >= m->custom.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::CustomAttribute &custom = m->custom[attribute];

  ImpawsCustomAttribute view{};
  view.struct_size = sizeof(view);
  view.name = to_c(custom.name);
  view.type = static_cast<ImpawsScalarType>(custom.type);
  view.components = custom.components;
  view.data = custom.data;
  view.vertex_count = m->vertex_count;
  return write_view(view, out_attribute);
}

// ---- Materials ----

namespace
{
  auto to_c(const impw::SpecularParams &in) -> ImpawsSpecularParams
  {
    ImpawsSpecularParams out{};
    out.factor = in.factor;
    out.texture = to_c(in.texture);
    out.color_factor = pod_cast<ImpawsVec3>(in.color_factor);
    out.color_texture = to_c(in.color_texture);
    return out;
  }

  auto to_c(const impw::ClearcoatParams &in) -> ImpawsClearcoatParams
  {
    ImpawsClearcoatParams out{};
    out.factor = in.factor;
    out.texture = to_c(in.texture);
    out.roughness_factor = in.roughness_factor;
    out.roughness_texture = to_c(in.roughness_texture);
    out.normal_texture = to_c(in.normal_texture);
    return out;
  }

  auto to_c(const impw::SheenParams &in) -> ImpawsSheenParams
  {
    ImpawsSheenParams out{};
    out.color_factor = pod_cast<ImpawsVec3>(in.color_factor);
    out.color_texture = to_c(in.color_texture);
    out.roughness_factor = in.roughness_factor;
    out.roughness_texture = to_c(in.roughness_texture);
    return out;
  }

  auto to_c(const impw::TransmissionParams &in) -> ImpawsTransmissionParams
  {
    ImpawsTransmissionParams out{};
    out.factor = in.factor;
    out.texture = to_c(in.texture);
    return out;
  }

  auto to_c(const impw::VolumeParams &in) -> ImpawsVolumeParams
  {
    ImpawsVolumeParams out{};
    out.thickness_factor = in.thickness_factor;
    out.thickness_texture = to_c(in.thickness_texture);
    out.attenuation_distance = in.attenuation_distance;
    out.attenuation_color = pod_cast<ImpawsVec3>(in.attenuation_color);
    return out;
  }

  auto to_c(const impw::AnisotropyParams &in) -> ImpawsAnisotropyParams
  {
    ImpawsAnisotropyParams out{};
    out.strength = in.strength;
    out.rotation = in.rotation;
    out.texture = to_c(in.texture);
    return out;
  }

  auto to_c(const impw::IridescenceParams &in) -> ImpawsIridescenceParams
  {
    ImpawsIridescenceParams out{};
    out.factor = in.factor;
    out.texture = to_c(in.texture);
    out.ior = in.ior;
    out.thickness_min = in.thickness_min;
    out.thickness_max = in.thickness_max;
    out.thickness_texture = to_c(in.thickness_texture);
    return out;
  }

  auto to_c(const impw::LegacyParams &in) -> ImpawsLegacyParams
  {
    ImpawsLegacyParams out{};
    out.shading = static_cast<ImpawsLegacyShading>(in.shading);
    out.diffuse = pod_cast<ImpawsVec3>(in.diffuse);
    out.specular = pod_cast<ImpawsVec3>(in.specular);
    out.ambient = pod_cast<ImpawsVec3>(in.ambient);
    out.emissive = pod_cast<ImpawsVec3>(in.emissive);
    out.shininess = in.shininess;
    out.opacity = in.opacity;
    out.diffuse_texture = to_c(in.diffuse_texture);
    out.specular_texture = to_c(in.specular_texture);
    out.ambient_texture = to_c(in.ambient_texture);
    out.emissive_texture = to_c(in.emissive_texture);
    out.shininess_texture = to_c(in.shininess_texture);
    out.opacity_texture = to_c(in.opacity_texture);
    out.bump_texture = to_c(in.bump_texture);
    return out;
  }
} // namespace

ImpawsStatus impaws_scene_get_material(const ImpawsScene *scene, uint32_t index, ImpawsMaterial *out_material)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_material == nullptr || index >= data->materials.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Material &material = data->materials[index];

  ImpawsMaterial view{};
  view.struct_size = sizeof(view);
  view.name = to_c(material.name);
  view.alpha_mode = static_cast<ImpawsAlphaMode>(material.alpha_mode);
  view.alpha_cutoff = material.alpha_cutoff;
  view.flags = static_cast<uint32_t>(material.flags);
  view.extensions = static_cast<uint32_t>(material.extensions);
  view.base_color_factor = pod_cast<ImpawsVec4>(material.base_color_factor);
  view.base_color_texture = to_c(material.base_color_texture);
  view.metallic_factor = material.metallic_factor;
  view.roughness_factor = material.roughness_factor;
  view.metallic_roughness_texture = to_c(material.metallic_roughness_texture);
  view.normal_texture = to_c(material.normal_texture);
  view.occlusion_texture = to_c(material.occlusion_texture);
  view.emissive_factor = pod_cast<ImpawsVec3>(material.emissive_factor);
  view.emissive_strength = material.emissive_strength;
  view.emissive_texture = to_c(material.emissive_texture);
  view.ior = material.ior;
  view.specular = to_c(material.specular);
  view.clearcoat = to_c(material.clearcoat);
  view.sheen = to_c(material.sheen);
  view.transmission = to_c(material.transmission);
  view.volume = to_c(material.volume);
  view.anisotropy = to_c(material.anisotropy);
  view.iridescence = to_c(material.iridescence);
  view.legacy = to_c(material.legacy);
  view.metadata = to_c(material.metadata);
  return write_view(view, out_material);
}

// ---- Textures and images ----

ImpawsStatus impaws_scene_get_texture(const ImpawsScene *scene, uint32_t index, ImpawsTexture *out_texture)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_texture == nullptr || index >= data->textures.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Texture &texture = data->textures[index];

  ImpawsTexture view{};
  view.struct_size = sizeof(view);
  view.name = to_c(texture.name);
  view.image = texture.image;
  view.sampler.mag_filter = static_cast<ImpawsFilter>(texture.sampler.mag_filter);
  view.sampler.min_filter = static_cast<ImpawsFilter>(texture.sampler.min_filter);
  view.sampler.mipmap_mode = static_cast<ImpawsMipmapMode>(texture.sampler.mipmap_mode);
  view.sampler.wrap_u = static_cast<ImpawsWrap>(texture.sampler.wrap_u);
  view.sampler.wrap_v = static_cast<ImpawsWrap>(texture.sampler.wrap_v);
  view.metadata = to_c(texture.metadata);
  return write_view(view, out_texture);
}

ImpawsStatus impaws_scene_get_image(const ImpawsScene *scene, uint32_t index, ImpawsImage *out_image)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_image == nullptr || index >= data->images.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::ImageData &image = data->images[index];

  ImpawsImage view{};
  view.struct_size = sizeof(view);
  view.name = to_c(image.name);
  view.source = static_cast<ImpawsImageSource>(image.source);
  view.encoding = static_cast<ImpawsImageEncoding>(image.encoding);
  view.width = image.width;
  view.height = image.height;
  view.bytes = to_c(image.bytes);
  view.uri = to_c(image.uri);
  view.metadata = to_c(image.metadata);
  return write_view(view, out_image);
}

// ---- Skeletons ----

ImpawsStatus impaws_scene_get_skeleton(const ImpawsScene *scene, uint32_t index, ImpawsSkeleton *out_skeleton)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_skeleton == nullptr || index >= data->skeletons.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Skeleton &skeleton = data->skeletons[index];

  ImpawsSkeleton view{};
  view.struct_size = sizeof(view);
  view.name = to_c(skeleton.name);
  view.root_node = skeleton.root_node;
  view.joint_nodes = to_c(skeleton.joint_nodes);
  view.joint_parents = to_c(skeleton.joint_parents);
  view.inverse_bind = to_c_span<ImpawsMat4Span>(skeleton.inverse_bind);
  view.metadata = to_c(skeleton.metadata);
  return write_view(view, out_skeleton);
}

// ---- Animation ----

ImpawsStatus impaws_scene_get_clip(const ImpawsScene *scene, uint32_t index, ImpawsAnimationClip *out_clip)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_clip == nullptr || index >= data->clips.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::AnimationClip &clip = data->clips[index];

  ImpawsAnimationClip view{};
  view.struct_size = sizeof(view);
  view.name = to_c(clip.name);
  view.duration = clip.duration;
  view.pre = static_cast<ImpawsExtrapolation>(clip.pre);
  view.post = static_cast<ImpawsExtrapolation>(clip.post);
  view.channel_count = static_cast<uint32_t>(clip.channels.size());
  view.metadata = to_c(clip.metadata);
  return write_view(view, out_clip);
}

ImpawsStatus impaws_clip_get_channel(const ImpawsScene *scene, uint32_t clip, uint32_t channel,
                                     ImpawsChannel *out_channel)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_channel == nullptr || clip >= data->clips.size() ||
      channel >= data->clips[clip].channels.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Channel &source = data->clips[clip].channels[channel];

  ImpawsChannel view{};
  view.struct_size = sizeof(view);
  view.node = source.node;
  view.path = static_cast<ImpawsChannelPath>(source.path);
  view.interpolation = static_cast<ImpawsInterpolation>(source.interpolation);
  view.width = source.width;
  view.times = to_c(source.times);
  view.values = to_c(source.values);
  view.in_tangents = to_c(source.in_tangents);
  view.out_tangents = to_c(source.out_tangents);
  return write_view(view, out_channel);
}

ImpawsStatus impaws_scene_get_baked_clip(const ImpawsScene *scene, uint32_t index, ImpawsBakedClip *out_clip)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_clip == nullptr || index >= data->baked_clips.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::BakedClip &baked = data->baked_clips[index];

  ImpawsBakedClip view{};
  view.struct_size = sizeof(view);
  view.clip = baked.clip;
  view.skeleton = baked.skeleton;
  view.frame_rate = baked.frame_rate;
  view.frame_count = baked.frame_count;
  view.joint_count = baked.joint_count;
  view.layout = static_cast<ImpawsBakeLayout>(baked.layout);
  view.data = to_c(baked.data);
  return write_view(view, out_clip);
}

// ---- Cameras and lights ----

ImpawsStatus impaws_scene_get_camera(const ImpawsScene *scene, uint32_t index, ImpawsCamera *out_camera)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_camera == nullptr || index >= data->cameras.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Camera &camera = data->cameras[index];

  ImpawsCamera view{};
  view.struct_size = sizeof(view);
  view.name = to_c(camera.name);
  view.type = static_cast<ImpawsCameraType>(camera.type);
  view.yfov = camera.yfov;
  view.aspect_ratio = camera.aspect_ratio;
  view.xmag = camera.xmag;
  view.ymag = camera.ymag;
  view.znear = camera.znear;
  view.zfar = camera.zfar;
  view.metadata = to_c(camera.metadata);
  return write_view(view, out_camera);
}

ImpawsStatus impaws_scene_get_light(const ImpawsScene *scene, uint32_t index, ImpawsLight *out_light)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_light == nullptr || index >= data->lights.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::Light &light = data->lights[index];

  ImpawsLight view{};
  view.struct_size = sizeof(view);
  view.name = to_c(light.name);
  view.type = static_cast<ImpawsLightType>(light.type);
  view.color = pod_cast<ImpawsVec3>(light.color);
  view.intensity = light.intensity;
  view.range = light.range;
  view.inner_cone = light.inner_cone;
  view.outer_cone = light.outer_cone;
  view.metadata = to_c(light.metadata);
  return write_view(view, out_light);
}

// ---- Metadata ----

ImpawsStatus impaws_scene_get_metadata(const ImpawsScene *scene, uint32_t index, ImpawsMetadataEntry *out_entry)
{
  const impw::SceneData *data = scene_data(scene);
  if (data == nullptr || out_entry == nullptr || index >= data->metadata.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::MetadataEntry &entry = data->metadata[index];

  ImpawsMetadataEntry view{};
  view.struct_size = sizeof(view);
  view.key = to_c(entry.key);
  view.type = static_cast<ImpawsMetaType>(entry.type);
  view.b = entry.b ? 1 : 0;
  view.i = entry.i;
  view.f = entry.f;
  view.v = pod_cast<ImpawsVec3>(entry.v);
  view.string = to_c(entry.string);
  view.bytes = to_c(entry.bytes);
  return write_view(view, out_entry);
}

// -----------------------------------------------------------------------------
// Process
// -----------------------------------------------------------------------------

ImpawsStatus impaws_process(const ImpawsScene *scene, const ImpawsProcessOptions *options, ImpawsScene **out_scene,
                            ImpawsReport **out_report)
{
  if (out_scene != nullptr)
    *out_scene = nullptr;
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  ProcessRequest request;
  auto argument = check_scene_argument(scene, "impaws_process");
  if (argument.is_err())
  {
    status = sink.record(argument.unwrap_err());
  }
  else if (out_scene == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_process: out_scene is NULL");
  }
  else
  {
    auto converted = convert_process_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      auto result = impw::process(scene->scene, request.options, sink.get());
      if (result.is_ok())
        *out_scene = wrap_scene(std::move(result.unwrap()));
      else
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
    }
  }

  sink.finish();
  return status;
}

// -----------------------------------------------------------------------------
// Export
// -----------------------------------------------------------------------------

ImpawsStatus impaws_export_memory(const ImpawsScene *scene, ImpawsFormat format, const ImpawsExportOptions *options,
                                  ImpawsExportResult **out_result, ImpawsReport **out_report)
{
  if (out_result != nullptr)
    *out_result = nullptr;
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  ExportRequest request;
  auto argument = check_scene_argument(scene, "impaws_export_memory");
  if (argument.is_err())
  {
    status = sink.record(argument.unwrap_err());
  }
  else if (out_result == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_export_memory: out_result is NULL");
  }
  else
  {
    auto converted = convert_export_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      auto result = impw::export_memory(scene->scene, static_cast<impw::EFormat>(format), request.options, sink.get());
      if (result.is_ok())
      {
        auto box = au::make_box<ImpawsExportResult>();
        box->files = std::move(result.unwrap());
        *out_result = box.release();
      }
      else
      {
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
      }
    }
  }

  sink.finish();
  return status;
}

ImpawsStatus impaws_export_file(const ImpawsScene *scene, const char *path, const ImpawsExportOptions *options,
                                ImpawsReport **out_report)
{
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  ExportRequest request;
  auto argument = check_scene_argument(scene, "impaws_export_file");
  if (argument.is_err())
  {
    status = sink.record(argument.unwrap_err());
  }
  else if (path == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_export_file: path is NULL");
  }
  else
  {
    auto converted = convert_export_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      auto result = impw::export_file(scene->scene, au::StringView(path), request.options, sink.get());
      if (result.is_err())
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
    }
  }

  sink.finish();
  return status;
}

uint32_t impaws_export_result_file_count(const ImpawsExportResult *result)
{
  if (result == nullptr)
    return 0;
  return static_cast<uint32_t>(result->files.size());
}

ImpawsStatus impaws_export_result_get_file(const ImpawsExportResult *result, uint32_t index,
                                           ImpawsExportedFile *out_file)
{
  if (result == nullptr || out_file == nullptr || index >= result->files.size())
    return IMPAWS_STATUS_INVALID_ARGUMENT;
  const impw::ExportedFile &file = result->files[index];

  ImpawsExportedFile view{};
  view.struct_size = sizeof(view);
  view.name = to_c(file.name);
  view.bytes = ImpawsBytes{file.bytes.data(), static_cast<uint64_t>(file.bytes.size())};
  return write_view(view, out_file);
}

void impaws_export_result_destroy(ImpawsExportResult *result)
{
  if (result == nullptr)
    return;
  au::Box<ImpawsExportResult> owner(result);
}

// -----------------------------------------------------------------------------
// Images
// -----------------------------------------------------------------------------

ImpawsStatus impaws_image_decode(const ImpawsScene *scene, uint32_t image, const ImpawsDecodeOptions *options,
                                 ImpawsDecodedImage **out_image, ImpawsReport **out_report)
{
  if (out_image != nullptr)
    *out_image = nullptr;
  ReportSink sink(out_report);

  ImpawsStatus status = IMPAWS_STATUS_OK;
  DecodeRequest request;
  auto argument = check_scene_argument(scene, "impaws_image_decode");
  if (argument.is_err())
  {
    status = sink.record(argument.unwrap_err());
  }
  else if (out_image == nullptr)
  {
    status = sink.record(impw::EStatus::InvalidArgument, "impaws_image_decode: out_image is NULL");
  }
  else
  {
    auto converted = convert_decode_options(options, request);
    if (converted.is_err())
    {
      status = sink.record(converted.unwrap_err());
    }
    else
    {
      auto result = impw::decode_image(scene->scene, image, request.options, sink.get());
      if (result.is_ok())
      {
        auto box = au::make_box<ImpawsDecodedImage>();
        box->image = std::move(result.unwrap());
        *out_image = box.release();
      }
      else
      {
        status = static_cast<ImpawsStatus>(impw::status_of(result.unwrap_err()));
      }
    }
  }

  sink.finish();
  return status;
}

ImpawsStatus impaws_decoded_image_get_view(const ImpawsDecodedImage *image, ImpawsDecodedImageView *out_view)
{
  if (image == nullptr || out_view == nullptr)
    return IMPAWS_STATUS_INVALID_ARGUMENT;

  ImpawsDecodedImageView view{};
  view.struct_size = sizeof(view);
  view.width = image->image.width;
  view.height = image->image.height;
  view.format = static_cast<ImpawsPixelFormat>(image->image.format);
  view.pixels = ImpawsBytes{image->image.pixels.data(), static_cast<uint64_t>(image->image.pixels.size())};
  return write_view(view, out_view);
}

void impaws_decoded_image_destroy(ImpawsDecodedImage *image)
{
  if (image == nullptr)
    return;
  au::Box<ImpawsDecodedImage> owner(image);
}
