// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

/**
 * @file impaws.cppm
 * @brief Impaws public module interface: import, process, export and image decoding (namespace impw).
 * @module impaws
 */

export module impaws;

export import auxid;
export import impaws.definitions;

export namespace impw
{
  using namespace au;

  /** @cond INTERNAL */
  struct SceneStorage;

  /** @endcond */

  /**
   * @brief An imported scene. Owns the arena that holds all of its data, and can't be changed.
   *
   * Move-only. Read the data through operator-> or data(); every span and string in it stays valid
   * until the Scene is destroyed. A Scene can be read from any number of threads at once.
   */
  class Scene
  {
public:
    Scene() = default;
    ~Scene();

    Scene(Scene &&other) noexcept;
    auto operator=(Scene &&other) noexcept -> Scene &;

    Scene(const Scene &) = delete;
    auto operator=(const Scene &) -> Scene & = delete;

    /**
     * @brief The scene's data.
     * @return The data. Panics if the Scene is empty (default-constructed or moved from).
     */
    [[nodiscard]] auto data() const -> const SceneData &;

    /** @brief Same as data(). */
    [[nodiscard]] auto operator*() const -> const SceneData &
    {
      return data();
    }

    /** @brief Same as &data(). */
    [[nodiscard]] auto operator->() const -> const SceneData *
    {
      return &data();
    }

    /** @brief True if the Scene holds data. */
    [[nodiscard]] auto is_valid() const -> bool
    {
      return m_storage != nullptr;
    }

    /** @cond INTERNAL */
    explicit Scene(SceneStorage *storage) : m_storage(storage)
    {
    }

    [[nodiscard]] auto storage() const -> SceneStorage *
    {
      return m_storage;
    }

    /** @endcond */

private:
    SceneStorage *m_storage{nullptr};
  };

  // -----------------------------------------------------------------------------
  // Formats
  // -----------------------------------------------------------------------------

  /**
   * @brief Finds the format for a file extension or format hint, case-insensitively.
   * @param extension "glb", ".glb", "gltf", "fbx", "obj", "stl" or "ply".
   * @return The format, or EFormat::Unknown.
   */
  [[nodiscard]] auto format_from_extension(StringView extension) -> EFormat;

  /**
   * @brief Finds the format of a file from its first bytes.
   * @param bytes The start of the file (64 bytes are enough).
   * @return The format, or EFormat::Unknown if the bytes don't identify one.
   */
  [[nodiscard]] auto detect_format(Span<const u8> bytes) -> EFormat;

  // -----------------------------------------------------------------------------
  // Import
  // -----------------------------------------------------------------------------

  /**
   * @brief Imports a scene from memory.
   *
   * Files the model refers to (.mtl, .bin, textures) are read through options.file_system, unless
   * EImportFlags::NoExternalFiles is set. The returned scene has been validated.
   * @param bytes The file's contents. Only read during the call.
   * @param format_hint A file extension such as "glb"; empty to detect the format from the bytes.
   * @param options Import options.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return The scene, or the error. The error's code is an EStatus.
   */
  auto import_memory(Span<const u8> bytes, StringView format_hint, const ImportOptions &options = {},
                     Report *report = nullptr) -> Result<Scene>;

  /**
   * @brief Imports a scene from a file. The default file system is sandboxed to the file's directory.
   * @param path Path of the main file, UTF-8.
   * @param options Import options.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return The scene, or the error. The error's code is an EStatus.
   */
  auto import_file(StringView path, const ImportOptions &options = {}, Report *report = nullptr) -> Result<Scene>;

  // -----------------------------------------------------------------------------
  // Process
  // -----------------------------------------------------------------------------

  /**
   * @brief Runs optional processing steps and returns a new scene. The input stays valid and unchanged.
   * @param scene The input scene.
   * @param options The steps to run and their parameters.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return The new scene, or the error. The error's code is an EStatus.
   */
  auto process(const Scene &scene, const ProcessOptions &options, Report *report = nullptr) -> Result<Scene>;

  // -----------------------------------------------------------------------------
  // Export
  // -----------------------------------------------------------------------------

  /**
   * @brief Exports a scene to memory.
   * @param scene The scene to export.
   * @param format Gltf, Glb, Obj, Stl or Ply.
   * @param options Export options.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return The files written, main file first (for example .gltf then .bin, or .obj then .mtl).
   */
  auto export_memory(const Scene &scene, EFormat format, const ExportOptions &options = {}, Report *report = nullptr)
      -> Result<Vec<ExportedFile>>;

  /**
   * @brief Exports a scene to a file. Extra files (.bin, .mtl) are written next to it.
   * @param scene The scene to export.
   * @param path Path of the main file, UTF-8. Its extension picks the format.
   * @param options Export options.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return Success or the error.
   */
  auto export_file(const Scene &scene, StringView path, const ExportOptions &options = {}, Report *report = nullptr)
      -> Result<void>;

  // -----------------------------------------------------------------------------
  // Images
  // -----------------------------------------------------------------------------

  /**
   * @brief Decodes one of a scene's images to pixels. The scene isn't changed.
   * @param scene The scene.
   * @param image Index into SceneData::images.
   * @param options Decode options.
   * @param report Optional. Receives the errors and warnings, on success and on failure.
   * @return The pixels, owned by the caller, or the error.
   */
  auto decode_image(const Scene &scene, u32 image, const DecodeOptions &options = {}, Report *report = nullptr)
      -> Result<DecodedImage>;

  // -----------------------------------------------------------------------------
  // Errors
  // -----------------------------------------------------------------------------

  /**
   * @brief The status category of an error returned by Impaws.
   * @param error An error from an Impaws function.
   * @return Its EStatus; EStatus::Internal if the error isn't one of Impaws'.
   */
  [[nodiscard]] auto status_of(const Error &error) -> EStatus;

  /**
   * @brief A stable name for a status, such as "parse_error".
   * @param status The status.
   * @return A static string; "unknown" for a value Impaws doesn't define.
   */
  [[nodiscard]] auto status_name(EStatus status) -> const char *;

  /** @cond INTERNAL */
  namespace internal
  {
    /**
     * @brief Builds a Scene from data that is already in memory. For importers and tests; not part
     * of the public API.
     *
     * The scene refers to @p data's spans and strings without copying them, so they must stay valid
     * until the Scene is destroyed. (Once scenes have an arena, this will copy them into it.)
     * @param data The scene's data.
     * @return A Scene holding a copy of @p data.
     */
    auto make_scene(const SceneData &data) -> Scene;
  } // namespace internal

  /** @endcond */
} // namespace impw
