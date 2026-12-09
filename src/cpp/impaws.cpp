// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

module;

#include <auxid/macros.hpp>

#include <cstdio>
#include <new>

module impaws;

namespace impw
{
  using namespace au;

  /** @brief What a Scene owns. The arena will live here; for now it is the data itself. */
  struct SceneStorage
  {
    SceneData data;
  };

  // -----------------------------------------------------------------------------
  // Scene
  // -----------------------------------------------------------------------------

  Scene::~Scene()
  {
    // Box frees the storage with the allocator that make_box used.
    memory::Box<SceneStorage> owner(m_storage);
    m_storage = nullptr;
  }

  Scene::Scene(Scene &&other) noexcept : m_storage(other.m_storage)
  {
    other.m_storage = nullptr;
  }

  auto Scene::operator=(Scene &&other) noexcept -> Scene &
  {
    if (this != &other)
    {
      memory::Box<SceneStorage> owner(m_storage);
      m_storage = other.m_storage;
      other.m_storage = nullptr;
    }
    return *this;
  }

  auto Scene::data() const -> const SceneData &
  {
    if (m_storage == nullptr)
      panic("impw::Scene::data() called on an empty Scene");
    return m_storage->data;
  }

  namespace
  {
    // -----------------------------------------------------------------------------
    // Text helpers
    // -----------------------------------------------------------------------------

    constexpr auto to_lower(char c) -> char
    {
      return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
    }

    auto equals_ignore_case(StringView text, const char *lower_text) -> bool
    {
      const StringView expected(lower_text);
      if (text.size() != expected.size())
        return false;
      for (usize i = 0; i < text.size(); ++i)
      {
        if (to_lower(text[i]) != expected[i])
          return false;
      }
      return true;
    }

    auto format_name(EFormat format) -> const char *
    {
      switch (format)
      {
      case EFormat::Gltf:
        return "gltf";
      case EFormat::Glb:
        return "glb";
      case EFormat::Fbx:
        return "fbx";
      case EFormat::Obj:
        return "obj";
      case EFormat::Stl:
        return "stl";
      case EFormat::Ply:
        return "ply";
      case EFormat::Unknown:
        break;
      }
      return "unknown";
    }

    auto starts_with_bytes(Span<const u8> bytes, usize offset, const char *text) -> bool
    {
      const StringView expected(text);
      if (bytes.size() < offset + expected.size())
        return false;
      for (usize i = 0; i < expected.size(); ++i)
      {
        if (bytes[offset + i] != static_cast<u8>(expected[i]))
          return false;
      }
      return true;
    }

    constexpr auto is_space(u8 c) -> bool
    {
      return c == ' ' || c == '\t' || c == '\r' || c == '\n';
    }

    // -----------------------------------------------------------------------------
    // Errors and reports
    // -----------------------------------------------------------------------------

    /** @brief Where a failed operation sends its report entry. */
    struct Sink
    {
      LogCallback log{nullptr};
      void *log_user_data{nullptr};
      Report *report{nullptr};
    };

    /** @brief Builds the error, records it in the report, tells the log callback, and returns it. */
    auto raise(const Sink &sink, EStatus status, String message) -> Error
    {
      Error error(ErrorDomain::App, static_cast<i32>(status), std::move(message));

      ReportEntry entry{};
      entry.severity = ESeverity::Error;
      entry.status = status;
      entry.domain = error.domain;
      entry.code = error.code;
      entry.message = error.message->clone();

      if (sink.log != nullptr)
        sink.log(sink.log_user_data, entry);
      if (sink.report != nullptr)
        sink.report->add(std::move(entry));
      return error;
    }

    /** @brief Adds a warning to the report and the log callback. */
    auto warn(const Sink &sink, String message) -> void
    {
      ReportEntry entry{};
      entry.severity = ESeverity::Warning;
      entry.status = EStatus::Ok;
      entry.domain = ErrorDomain::App;
      entry.message = std::move(message);
      if (sink.log != nullptr)
        sink.log(sink.log_user_data, entry);
      if (sink.report != nullptr)
        sink.report->add(std::move(entry));
    }

    /** @brief The InvalidArgument/Unsupported answer shared by every operation that isn't built yet. */
    auto raise_not_implemented(const Sink &sink, const Scene &scene, const char *what) -> Error
    {
      if (!scene.is_valid())
        return raise(sink, EStatus::InvalidArgument, String::format("{}: the scene is empty", what));
      return raise(sink, EStatus::Unsupported, String::format("{}: not implemented yet", what));
    }

    /** @brief Everything after the last '.' of a path's file name; empty if there is none. */
    auto extension_of(StringView path) -> StringView
    {
      usize name_start = 0;
      for (usize i = 0; i < path.size(); ++i)
      {
        if (path[i] == '/' || path[i] == '\\')
          name_start = i + 1;
      }
      for (usize i = path.size(); i > name_start; --i)
      {
        if (path[i - 1] == '.')
          return path.substr(i);
      }
      return StringView();
    }
  } // namespace

  // -----------------------------------------------------------------------------
  // Formats
  // -----------------------------------------------------------------------------

  auto format_from_extension(StringView extension) -> EFormat
  {
    if (!extension.empty() && extension[0] == '.')
      extension = extension.substr(1);

    if (equals_ignore_case(extension, "gltf"))
      return EFormat::Gltf;
    if (equals_ignore_case(extension, "glb"))
      return EFormat::Glb;
    if (equals_ignore_case(extension, "fbx"))
      return EFormat::Fbx;
    if (equals_ignore_case(extension, "obj"))
      return EFormat::Obj;
    if (equals_ignore_case(extension, "stl"))
      return EFormat::Stl;
    if (equals_ignore_case(extension, "ply"))
      return EFormat::Ply;
    return EFormat::Unknown;
  }

  auto detect_format(Span<const u8> bytes) -> EFormat
  {
    if (starts_with_bytes(bytes, 0, "glTF"))
      return EFormat::Glb;
    if (starts_with_bytes(bytes, 0, "Kaydara FBX Binary"))
      return EFormat::Fbx;
    if (starts_with_bytes(bytes, 0, "ply\n") || starts_with_bytes(bytes, 0, "ply\r\n"))
      return EFormat::Ply;

    // Text formats may start with a UTF-8 byte order mark and white space.
    usize start = starts_with_bytes(bytes, 0, "\xEF\xBB\xBF") ? 3 : 0;
    while (start < bytes.size() && is_space(bytes[start]))
      ++start;
    if (start >= bytes.size())
      return EFormat::Unknown;

    if (bytes[start] == static_cast<u8>('{'))
      return EFormat::Gltf;
    if (starts_with_bytes(bytes, start, "solid"))
      return EFormat::Stl;
    return EFormat::Unknown;
  }

  // -----------------------------------------------------------------------------
  // Import
  // -----------------------------------------------------------------------------

  auto import_memory(Span<const u8> bytes, StringView format_hint, const ImportOptions &options, Report *report)
      -> Result<Scene>
  {
    const Sink sink{options.log, options.log_user_data, report};

    if (bytes.empty())
      return fail(raise(sink, EStatus::InvalidArgument, String("import_memory: the input is empty")));

    if (static_cast<u64>(bytes.size()) > options.limits.max_input_bytes)
    {
      return fail(raise(sink, EStatus::LimitExceeded,
                        String::format("import_memory: the input is {} bytes, the limit is {}",
                                       static_cast<u64>(bytes.size()), options.limits.max_input_bytes)));
    }

    // A hint that Impaws doesn't recognise (a temporary file's ".tmp", say) falls back to detection.
    EFormat format = format_from_extension(format_hint);
    if (format == EFormat::Unknown)
    {
      if (!format_hint.empty())
        warn(sink, String::format("import_memory: unrecognised format hint \"{}\"; detecting the format instead",
                                  String(format_hint).c_str()));
      format = detect_format(bytes);
    }

    if (format == EFormat::Unknown)
      return fail(raise(sink, EStatus::Unsupported, String("import_memory: unrecognised format")));

    return fail(raise(sink, EStatus::Unsupported, String::format("no importer for {} yet", format_name(format))));
  }

  auto import_file(StringView path, const ImportOptions &options, Report *report) -> Result<Scene>
  {
    const Sink sink{options.log, options.log_user_data, report};

    if (path.empty())
      return fail(raise(sink, EStatus::InvalidArgument, String("import_file: the path is empty")));

    const String path_text(path);
    const filesystem::Path fs_path(path_text.c_str());

    auto size_result = filesystem::file_size(fs_path);
    if (size_result.is_err())
    {
      return fail(
          raise(sink, EStatus::IoError,
                String::format("import_file: cannot read '{}': {}", path_text, size_result.unwrap_err().describe())));
    }
    const u64 size = static_cast<u64>(size_result.unwrap());

    // Refuse before reading, so that a huge file is never loaded just to be rejected.
    if (size > options.limits.max_input_bytes)
    {
      return fail(raise(sink, EStatus::LimitExceeded,
                        String::format("import_file: '{}' is {} bytes, the limit is {}", path_text, size,
                                       options.limits.max_input_bytes)));
    }

    Vec<u8> contents(static_cast<usize>(size));
    {
      // SAFETY: the stream is closed on every path below; fread writes at most contents.size() bytes.
      AU_UNSAFE std::FILE *file = std::fopen(path_text.c_str(), "rb");
      if (file == nullptr)
      {
        return fail(raise(sink, EStatus::IoError, String::format("import_file: cannot open '{}'", path_text)));
      }
      // SAFETY: as above.
      AU_UNSAFE const usize read = contents.empty() ? 0 : std::fread(contents.data(), 1, contents.size(), file);
      // SAFETY: file is open and not used again.
      AU_UNSAFE std::fclose(file);
      if (read != contents.size())
      {
        return fail(raise(sink, EStatus::IoError,
                          String::format("import_file: read {} of {} bytes of '{}'", static_cast<u64>(read),
                                         static_cast<u64>(contents.size()), path_text)));
      }
    }

    return import_memory(Span<const u8>(contents.data(), contents.size()), extension_of(path), options, report);
  }

  // -----------------------------------------------------------------------------
  // Process
  // -----------------------------------------------------------------------------

  auto process(const Scene &scene, const ProcessOptions &options, Report *report) -> Result<Scene>
  {
    const Sink sink{options.log, options.log_user_data, report};
    return fail(raise_not_implemented(sink, scene, "process"));
  }

  // -----------------------------------------------------------------------------
  // Export
  // -----------------------------------------------------------------------------

  auto export_memory(const Scene &scene, EFormat format, const ExportOptions &options, Report *report)
      -> Result<Vec<ExportedFile>>
  {
    AU_UNUSED(format);
    const Sink sink{options.log, options.log_user_data, report};
    return fail(raise_not_implemented(sink, scene, "export_memory"));
  }

  auto export_file(const Scene &scene, StringView path, const ExportOptions &options, Report *report) -> Result<void>
  {
    AU_UNUSED(path);
    const Sink sink{options.log, options.log_user_data, report};
    return fail(raise_not_implemented(sink, scene, "export_file"));
  }

  // -----------------------------------------------------------------------------
  // Images
  // -----------------------------------------------------------------------------

  auto decode_image(const Scene &scene, u32 image, const DecodeOptions &options, Report *report) -> Result<DecodedImage>
  {
    AU_UNUSED(options);
    const Sink sink{nullptr, nullptr, report};

    if (scene.is_valid() && image >= scene->images.size())
    {
      return fail(raise(sink, EStatus::InvalidArgument,
                        String::format("decode_image: image {} is out of range, the scene has {}", image,
                                       static_cast<u64>(scene->images.size()))));
    }
    return fail(raise_not_implemented(sink, scene, "decode_image"));
  }

  // -----------------------------------------------------------------------------
  // Errors
  // -----------------------------------------------------------------------------

  auto status_of(const Error &error) -> EStatus
  {
    if (error.domain != ErrorDomain::App)
      return EStatus::Internal;
    if (error.code < static_cast<i32>(EStatus::InvalidArgument) || error.code > static_cast<i32>(EStatus::Internal))
      return EStatus::Internal;
    return static_cast<EStatus>(error.code);
  }

  auto status_name(EStatus status) -> const char *
  {
    switch (status)
    {
    case EStatus::Ok:
      return "ok";
    case EStatus::InvalidArgument:
      return "invalid_argument";
    case EStatus::OutOfMemory:
      return "out_of_memory";
    case EStatus::IoError:
      return "io_error";
    case EStatus::Unsupported:
      return "unsupported";
    case EStatus::ParseError:
      return "parse_error";
    case EStatus::LimitExceeded:
      return "limit_exceeded";
    case EStatus::ValidationFailed:
      return "validation_failed";
    case EStatus::Cancelled:
      return "cancelled";
    case EStatus::Internal:
      return "internal";
    }
    return "unknown";
  }
} // namespace impw

namespace impw::internal
{
  auto make_scene(const SceneData &data) -> Scene
  {
    return Scene(au::make_box<SceneStorage>(SceneStorage{data}).release());
  }
} // namespace impw::internal
