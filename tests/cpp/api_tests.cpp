// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

#include <auxid/macros.hpp>

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

import auxid;
import auxid.test;
import impaws;

#include "impaws_c_handles.hpp"

using namespace au;

namespace
{
  auto bytes_of(const char *text) -> Span<const u8>
  {
    // SAFETY: u8 may alias char, and the text lives as long as the caller's literal.
    AU_UNSAFE return Span<const u8>(reinterpret_cast<const u8 *>(text), StringView(text).size());
  }

  auto text_of(const String &text) -> StringView
  {
    return StringView(text.data(), text.size());
  }

  auto contains(const String &text, const char *needle) -> bool
  {
    return text_of(text).find(needle) != StringView::npos;
  }

  auto view_equals(ImpawsStringView view, const char *text) -> bool
  {
    const StringView expected(text);
    return view.size == expected.size() && StringView(view.data, view.size) == expected;
  }

  /** @brief A small scene in static storage: 2 nodes, 1 triangle mesh, 1 material, 1 metadata entry. */
  struct TestScene
  {
    glm::vec3 positions[3] = {{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}};
    glm::vec2 uvs[3] = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}};
    u16 indices[3] = {0, 1, 2};
    u32 root_children[1] = {1};
    u32 child_meshes[1] = {0};
    u32 roots[1] = {0};
    impw::UvSet uv_sets[1];
    impw::Node nodes[2];
    impw::Mesh meshes[1];
    impw::Material materials[1];
    impw::MetadataEntry metadata[1];
    impw::SceneData data;

    TestScene()
    {
      uv_sets[0].name = "uv0";
      uv_sets[0].uv = Span<const glm::vec2>(uvs, 3);

      nodes[0].name = "root";
      nodes[0].children = Span<const u32>(root_children, 1);
      nodes[0].translation = glm::vec3(1.0f, 2.0f, 3.0f);
      nodes[0].world_matrix[3] = glm::vec4(1.0f, 2.0f, 3.0f, 1.0f);
      nodes[0].metadata = {0, 1};

      nodes[1].name = "child";
      nodes[1].parent = 0;
      nodes[1].meshes = Span<const u32>(child_meshes, 1);
      nodes[1].scale = glm::vec3(2.0f);
      nodes[1].flags = impw::ENodeFlags::NonTrs;

      meshes[0].name = "tri";
      meshes[0].primitive = impw::EPrimitive::Triangles;
      meshes[0].vertex_count = 3;
      meshes[0].material = 0;
      meshes[0].bounds.max = glm::vec3(1.0f, 1.0f, 0.0f);
      meshes[0].indices = impw::IndexStream{indices, 3, 2};
      meshes[0].positions = Span<const glm::vec3>(positions, 3);
      meshes[0].uv_sets = Span<const impw::UvSet>(uv_sets, 1);

      materials[0].name = "paint";
      materials[0].alpha_mode = impw::EAlphaMode::Mask;
      materials[0].alpha_cutoff = 0.4f;
      materials[0].flags = impw::EMaterialFlags::DoubleSided;
      materials[0].extensions = impw::EMaterialExtensions::Ior;
      materials[0].base_color_factor = glm::vec4(0.25f, 0.5f, 0.75f, 1.0f);
      materials[0].roughness_factor = 0.5f;
      materials[0].ior = 1.4f;

      metadata[0].key = "author";
      metadata[0].type = impw::EMetaType::String;
      metadata[0].string = "ias";

      data.info.source_format = impw::EFormat::Glb;
      data.info.generator = "tests";
      data.nodes = Span<const impw::Node>(nodes, 2);
      data.root_nodes = Span<const u32>(roots, 1);
      data.meshes = Span<const impw::Mesh>(meshes, 1);
      data.materials = Span<const impw::Material>(materials, 1);
      data.metadata = Span<const impw::MetadataEntry>(metadata, 1);
      data.scene_metadata = {0, 1};
    }

    TestScene(const TestScene &) = delete;
    auto operator=(const TestScene &) -> TestScene & = delete;
  };

  auto test_scene() -> const TestScene &
  {
    static const TestScene scene;
    return scene;
  }

  auto make_test_scene() -> impw::Scene
  {
    return impw::internal::make_scene(test_scene().data);
  }

  struct LogCounter
  {
    i32 calls{0};
    impw::EStatus last_status{impw::EStatus::Ok};
  };

  struct CLogCounter
  {
    i32 calls{0};
    ImpawsStatus last_status{IMPAWS_STATUS_OK};
    bool message_ok{false};
  };

  struct ApiBlock final : test::Block
  {
    [[nodiscard]] auto get_name() const -> const char * override
    {
      return "impaws::api";
    }

    auto declare_tests() -> void override
    {
      add_test("format_from_extension", [this] { return format_from_extension(); });
      add_test("detect_format", [this] { return detect_format(); });
      add_test("status_name_and_status_of", [this] { return status_name_and_status_of(); });
      add_test("import_memory_empty_input", [this] { return import_memory_empty_input(); });
      add_test("import_memory_limit_exceeded", [this] { return import_memory_limit_exceeded(); });
      add_test("import_memory_unsupported", [this] { return import_memory_unsupported(); });
      add_test("import_memory_hint_and_log", [this] { return import_memory_hint_and_log(); });
      add_test("import_file_missing", [this] { return import_file_missing(); });
      add_test("scene_default_and_move", [this] { return scene_default_and_move(); });
      add_test("unfinished_operations", [this] { return unfinished_operations(); });
      add_test("c_version_and_status", [this] { return c_version_and_status(); });
      add_test("c_null_handling", [this] { return c_null_handling(); });
      add_test("c_scene_getters", [this] { return c_scene_getters(); });
      add_test("c_getters_out_of_range", [this] { return c_getters_out_of_range(); });
      add_test("c_partial_view", [this] { return c_partial_view(); });
      add_test("c_import_options", [this] { return c_import_options(); });
      add_test("c_import_reports_and_log", [this] { return c_import_reports_and_log(); });
      add_test("c_unfinished_operations", [this] { return c_unfinished_operations(); });
    }

    auto eq(u64 actual, u64 expected, const char *description) -> bool
    {
      return check_eq(actual, expected, description);
    }

    auto format_from_extension() -> bool
    {
      bool ok = true;
      ok &= check(impw::format_from_extension("gltf") == impw::EFormat::Gltf, "gltf");
      ok &= check(impw::format_from_extension("glb") == impw::EFormat::Glb, "glb");
      ok &= check(impw::format_from_extension("fbx") == impw::EFormat::Fbx, "fbx");
      ok &= check(impw::format_from_extension("obj") == impw::EFormat::Obj, "obj");
      ok &= check(impw::format_from_extension("stl") == impw::EFormat::Stl, "stl");
      ok &= check(impw::format_from_extension("ply") == impw::EFormat::Ply, "ply");
      ok &= check(impw::format_from_extension(".glb") == impw::EFormat::Glb, "leading dot is optional");
      ok &= check(impw::format_from_extension("GLTF") == impw::EFormat::Gltf, "upper case");
      ok &= check(impw::format_from_extension(".PlY") == impw::EFormat::Ply, "mixed case with dot");
      ok &= check(impw::format_from_extension("") == impw::EFormat::Unknown, "empty");
      ok &= check(impw::format_from_extension(".") == impw::EFormat::Unknown, "only a dot");
      ok &= check(impw::format_from_extension("glbx") == impw::EFormat::Unknown, "longer than a known name");
      ok &= check(impw::format_from_extension("gl") == impw::EFormat::Unknown, "shorter than a known name");
      ok &= check(impw::format_from_extension("..glb") == impw::EFormat::Unknown, "two dots");
      ok &= check(impw::format_from_extension("3ds") == impw::EFormat::Unknown, "unknown extension");
      return ok;
    }

    auto detect_format() -> bool
    {
      bool ok = true;
      ok &= check(impw::detect_format(bytes_of("glTF\x02\x00\x00\x00")) == impw::EFormat::Glb, "glb magic");
      ok &= check(impw::detect_format(bytes_of("Kaydara FBX Binary  \x00")) == impw::EFormat::Fbx, "binary fbx");
      ok &= check(impw::detect_format(bytes_of("ply\nformat ascii 1.0")) == impw::EFormat::Ply, "ply with LF");
      ok &= check(impw::detect_format(bytes_of("ply\r\nformat ascii 1.0")) == impw::EFormat::Ply, "ply with CRLF");
      ok &= check(impw::detect_format(bytes_of("plyx")) == impw::EFormat::Unknown, "ply without a line break");
      ok &= check(impw::detect_format(bytes_of("{\"asset\":{}}")) == impw::EFormat::Gltf, "json");
      ok &= check(impw::detect_format(bytes_of("  \r\n\t {\"asset\":{}}")) == impw::EFormat::Gltf,
                  "json after white space");
      ok &= check(impw::detect_format(bytes_of("\xEF\xBB\xBF{\"asset\":{}}")) == impw::EFormat::Gltf,
                  "json after a byte order mark");
      ok &= check(impw::detect_format(bytes_of("solid cube\nfacet normal 0 0 1")) == impw::EFormat::Stl, "ascii stl");
      ok &= check(impw::detect_format(bytes_of("# a comment\nv 0 0 0")) == impw::EFormat::Unknown, "obj");
      ok &= check(impw::detect_format(bytes_of("glT")) == impw::EFormat::Unknown, "truncated glb magic");
      ok &= check(impw::detect_format(bytes_of("   ")) == impw::EFormat::Unknown, "only white space");
      ok &= check(impw::detect_format(Span<const u8>()) == impw::EFormat::Unknown, "no bytes");
      return ok;
    }

    auto status_name_and_status_of() -> bool
    {
      bool ok = true;
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::Ok)), StringView("ok"), "ok");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::InvalidArgument)), StringView("invalid_argument"),
                     "invalid_argument");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::OutOfMemory)), StringView("out_of_memory"),
                     "out_of_memory");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::IoError)), StringView("io_error"), "io_error");
      ok &=
          check_eq(StringView(impw::status_name(impw::EStatus::Unsupported)), StringView("unsupported"), "unsupported");
      ok &=
          check_eq(StringView(impw::status_name(impw::EStatus::ParseError)), StringView("parse_error"), "parse_error");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::LimitExceeded)), StringView("limit_exceeded"),
                     "limit_exceeded");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::ValidationFailed)), StringView("validation_failed"),
                     "validation_failed");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::Cancelled)), StringView("cancelled"), "cancelled");
      ok &= check_eq(StringView(impw::status_name(impw::EStatus::Internal)), StringView("internal"), "internal");
      ok &= check_eq(StringView(impw::status_name(static_cast<impw::EStatus>(77))), StringView("unknown"),
                     "out of range value");
      ok &= check_eq(StringView(impw::status_name(static_cast<impw::EStatus>(-1))), StringView("unknown"),
                     "negative value");

      const Error parse_error(ErrorDomain::App, static_cast<i32>(impw::EStatus::ParseError), String("bad"));
      ok &= check(impw::status_of(parse_error) == impw::EStatus::ParseError, "App error with a status code");
      const Error out_of_range(ErrorDomain::App, 99, String("bad"));
      ok &= check(impw::status_of(out_of_range) == impw::EStatus::Internal, "App error with an unknown code");
      const Error zero(ErrorDomain::App, 0, String("bad"));
      ok &= check(impw::status_of(zero) == impw::EStatus::Internal, "App error with code 0");
      const Error foreign(ErrorDomain::Fs, static_cast<i32>(impw::EStatus::ParseError), String("bad"));
      ok &= check(impw::status_of(foreign) == impw::EStatus::Internal, "an error of another domain");
      const Error generic("just text");
      ok &= check(impw::status_of(generic) == impw::EStatus::Internal, "a generic error");
      return ok;
    }

    auto import_memory_empty_input() -> bool
    {
      impw::Report report;
      auto result = impw::import_memory(Span<const u8>(), "glb", {}, &report);
      bool ok = check(result.is_err(), "an empty input fails");
      if (!ok)
        return false;
      ok &= check(impw::status_of(result.unwrap_err()) == impw::EStatus::InvalidArgument, "InvalidArgument");
      ok &= eq(report.entries().size(), 1, "one report entry");
      ok &= check(report.has_errors(), "the report has errors");
      ok &= eq(report.entries().size(), 1, "one report entry");
      if (report.entries().size() == 1)
        ok &= check(report.entries()[0].status == impw::EStatus::InvalidArgument, "entry status");

      auto without_report = impw::import_memory(Span<const u8>(), "glb");
      ok &= check(without_report.is_err(), "a null report is fine");
      return ok;
    }

    auto import_memory_limit_exceeded() -> bool
    {
      impw::ImportOptions options;
      options.limits.max_input_bytes = 4;
      impw::Report report;
      auto result = impw::import_memory(bytes_of("glTF-too-long"), "", options, &report);
      bool ok = check(result.is_err(), "an input over the limit fails");
      if (!ok)
        return false;
      ok &= check(impw::status_of(result.unwrap_err()) == impw::EStatus::LimitExceeded, "LimitExceeded");
      ok &= eq(report.entries().size(), 1, "one report entry");
      if (report.entries().size() == 1)
      {
        ok &= check(report.entries()[0].severity == impw::ESeverity::Error, "entry severity");
        ok &= check(report.entries()[0].status == impw::EStatus::LimitExceeded, "entry status");
      }

      // Exactly at the limit is allowed (and then fails for another reason).
      auto at_limit = impw::import_memory(bytes_of("glTF"), "", options);
      ok &= check(at_limit.is_err() && impw::status_of(at_limit.unwrap_err()) == impw::EStatus::Unsupported,
                  "an input at the limit is not a limit error");
      return ok;
    }

    auto import_memory_unsupported() -> bool
    {
      bool ok = true;
      {
        impw::Report report;
        auto result = impw::import_memory(bytes_of("glTF\x02\x00\x00\x00"), "", {}, &report);
        ok &= check(result.is_err(), "glb fails");
        if (result.is_err())
        {
          ok &= check(impw::status_of(result.unwrap_err()) == impw::EStatus::Unsupported, "Unsupported");
          ok &= check(result.unwrap_err().domain == ErrorDomain::App, "App domain");
        }
        ok &= eq(report.entries().size(), 1, "one report entry");
        if (report.entries().size() == 1)
        {
          const impw::ReportEntry &entry = report.entries()[0];
          ok &= check(entry.severity == impw::ESeverity::Error, "severity");
          ok &= check(entry.status == impw::EStatus::Unsupported, "status");
          ok &= check(entry.domain == ErrorDomain::App, "domain");
          ok &= eq(static_cast<u64>(entry.code), static_cast<u64>(impw::EStatus::Unsupported), "code");
          ok &= check(contains(entry.message, "glb"), "the message names the format");
        }
      }
      {
        impw::Report report;
        auto result = impw::import_memory(bytes_of("not a model at all"), "", {}, &report);
        ok &= check(result.is_err() && impw::status_of(result.unwrap_err()) == impw::EStatus::Unsupported,
                    "unrecognised bytes are Unsupported");
        ok &= eq(report.entries().size(), 1, "one report entry for unrecognised bytes");
        if (report.entries().size() == 1)
          ok &= check(contains(report.entries()[0].message, "unrecognised format"), "unrecognised message");
      }
      return ok;
    }

    auto import_memory_hint_and_log() -> bool
    {
      bool ok = true;
      LogCounter counter;
      impw::ImportOptions options;
      options.log = [](void *user_data, const impw::ReportEntry &entry) {
        auto *c = static_cast<LogCounter *>(user_data);
        c->calls++;
        c->last_status = entry.status;
      };
      options.log_user_data = &counter;

      // The hint wins over the bytes.
      impw::Report report;
      auto hinted = impw::import_memory(bytes_of("some bytes"), ".FBX", options, &report);
      ok &= check(hinted.is_err(), "fails");
      ok &= eq(report.entries().size(), 1, "one entry");
      if (report.entries().size() == 1)
        ok &= check(contains(report.entries()[0].message, "fbx"), "the hint picks the format");
      ok &= eq(static_cast<u64>(counter.calls), 1, "the log callback ran once");
      ok &= check(counter.last_status == impw::EStatus::Unsupported, "the log callback saw the status");

      // A hint that isn't a known extension falls back to detecting the format.
      impw::Report fallback_report;
      auto fallback = impw::import_memory(bytes_of("glTF\x02\x00\x00\x00"), "tmp", {}, &fallback_report);
      ok &= check(fallback.is_err(), "fails with an unknown hint");
      ok &= eq(fallback_report.entries().size(), 2, "a warning and an error");
      if (fallback_report.entries().size() == 2)
      {
        ok &= check(fallback_report.entries()[0].severity == impw::ESeverity::Warning, "the hint is warned about");
        ok &= check(contains(fallback_report.entries()[0].message, "tmp"), "the warning names the hint");
        ok &= check(contains(fallback_report.entries()[1].message, "glb"), "unknown hint falls back to detection");
      }
      return ok;
    }

    auto import_file_missing() -> bool
    {
      bool ok = true;
      impw::Report report;
      auto result = impw::import_file("/nonexistent-impaws-dir/none.glb", {}, &report);
      ok &= check(result.is_err(), "a missing file fails");
      if (result.is_err())
        ok &= check(impw::status_of(result.unwrap_err()) == impw::EStatus::IoError, "IoError");
      ok &= eq(report.entries().size(), 1, "one entry");
      if (report.entries().size() == 1)
      {
        ok &= check(report.entries()[0].status == impw::EStatus::IoError, "entry status");
        ok &= check(contains(report.entries()[0].message, "none.glb"), "the message names the file");
      }

      auto empty_path = impw::import_file("");
      ok &= check(empty_path.is_err() && impw::status_of(empty_path.unwrap_err()) == impw::EStatus::InvalidArgument,
                  "an empty path is InvalidArgument");
      return ok;
    }

    auto scene_default_and_move() -> bool
    {
      bool ok = true;
      impw::Scene empty;
      ok &= check(!empty.is_valid(), "default Scene is empty");

      impw::Scene a = make_test_scene();
      ok &= check(a.is_valid(), "made Scene is valid");
      ok &= eq(a->nodes.size(), 2, "operator-> reaches the data");
      ok &= eq((*a).meshes.size(), 1, "operator* reaches the data");
      ok &= check(a.data().info.source_format == impw::EFormat::Glb, "data()");

      impw::Scene b(std::move(a));
      ok &= check(!a.is_valid(), "moved-from Scene is empty");
      ok &= check(b.is_valid(), "move constructor takes the data");
      ok &= eq(b->nodes.size(), 2, "data after move");

      impw::Scene c;
      c = std::move(b);
      ok &= check(!b.is_valid(), "moved-from after assignment is empty");
      ok &= check(c.is_valid(), "move assignment takes the data");

      impw::Scene d = make_test_scene();
      d = std::move(c);
      ok &= check(d.is_valid() && !c.is_valid(), "move assignment over a valid Scene");

      c = std::move(empty);
      ok &= check(!c.is_valid(), "moving an empty Scene in");
      return ok;
    }

    auto unfinished_operations() -> bool
    {
      bool ok = true;
      const impw::Scene empty;
      const impw::Scene scene = make_test_scene();

      {
        impw::Report report;
        auto r = impw::process(empty, {}, &report);
        ok &= check(r.is_err() && impw::status_of(r.unwrap_err()) == impw::EStatus::InvalidArgument,
                    "process on an empty scene");
        ok &= eq(report.entries().size(), 1, "process report");
      }
      {
        impw::Report report;
        auto r = impw::process(scene, {}, &report);
        ok &= check(r.is_err() && impw::status_of(r.unwrap_err()) == impw::EStatus::Unsupported, "process");
        ok &= eq(report.entries().size(), 1, "process report");
        if (report.entries().size() == 1)
          ok &= check(contains(report.entries()[0].message, "not implemented yet"), "process message");
      }
      {
        impw::Report report;
        auto r = impw::export_memory(empty, impw::EFormat::Glb, {}, &report);
        ok &= check(r.is_err() && impw::status_of(r.unwrap_err()) == impw::EStatus::InvalidArgument,
                    "export_memory on an empty scene");
        auto r2 = impw::export_memory(scene, impw::EFormat::Glb, {}, &report);
        ok &= check(r2.is_err() && impw::status_of(r2.unwrap_err()) == impw::EStatus::Unsupported, "export_memory");
        ok &= eq(report.entries().size(), 2, "export_memory reports");
      }
      {
        impw::Report report;
        auto r = impw::export_file(empty, "out.glb", {}, &report);
        ok &= check(r.is_err() && impw::status_of(r.unwrap_err()) == impw::EStatus::InvalidArgument,
                    "export_file on an empty scene");
        auto r2 = impw::export_file(scene, "out.glb", {}, &report);
        ok &= check(r2.is_err() && impw::status_of(r2.unwrap_err()) == impw::EStatus::Unsupported, "export_file");
        ok &= eq(report.entries().size(), 2, "export_file reports");
      }
      {
        impw::Report report;
        auto r = impw::decode_image(empty, 0, {}, &report);
        ok &= check(r.is_err() && impw::status_of(r.unwrap_err()) == impw::EStatus::InvalidArgument,
                    "decode_image on an empty scene");
        auto r2 = impw::decode_image(scene, 0, {}, &report);
        ok &= check(r2.is_err() && impw::status_of(r2.unwrap_err()) == impw::EStatus::InvalidArgument,
                    "decode_image with an image index out of range");
        ok &= eq(report.entries().size(), 2, "decode_image reports");
      }
      return ok;
    }

    // ---- C API ----

    auto c_version_and_status() -> bool
    {
      bool ok = true;
      ok &= eq(impaws_version(), IMPAWS_HEADER_VERSION, "impaws_version");
      ok &= eq(static_cast<u64>(impaws_check_version(IMPAWS_HEADER_VERSION)), IMPAWS_STATUS_OK, "own version");
      ok &= eq(static_cast<u64>(impaws_check_version(IMPAWS_MAKE_VERSION(0, 1, 9))), IMPAWS_STATUS_OK, "another patch");
      ok &= eq(static_cast<u64>(impaws_check_version(IMPAWS_MAKE_VERSION(0, 2, 0))), IMPAWS_STATUS_UNSUPPORTED,
               "another minor before 1.0");
      ok &= eq(static_cast<u64>(impaws_check_version(IMPAWS_MAKE_VERSION(0, 0, 0))), IMPAWS_STATUS_UNSUPPORTED,
               "an older minor before 1.0");
      ok &= eq(static_cast<u64>(impaws_check_version(IMPAWS_MAKE_VERSION(1, 1, 0))), IMPAWS_STATUS_UNSUPPORTED,
               "another major");
      ok &= check_eq(StringView(impaws_status_name(IMPAWS_STATUS_OK)), StringView("ok"), "status name ok");
      ok &= check_eq(StringView(impaws_status_name(IMPAWS_STATUS_UNSUPPORTED)), StringView("unsupported"),
                     "status name unsupported");
      ok &= check_eq(StringView(impaws_status_name(1234)), StringView("unknown"), "status name unknown");

      ImpawsLimits limits = IMPAWS_LIMITS_INIT;
      ok &= eq(static_cast<u64>(impaws_limits_get_defaults(&limits)), IMPAWS_STATUS_OK, "limits defaults");
      const impw::Limits defaults;
      ok &= eq(limits.max_input_bytes, defaults.max_input_bytes, "max_input_bytes");
      ok &= eq(limits.max_arena_bytes, defaults.max_arena_bytes, "max_arena_bytes");
      ok &= eq(limits.max_vertices, defaults.max_vertices, "max_vertices");
      ok &= eq(limits.max_indices, defaults.max_indices, "max_indices");
      ok &= eq(limits.max_node_depth, defaults.max_node_depth, "max_node_depth");
      ok &= eq(limits.max_texture_dimension, defaults.max_texture_dimension, "max_texture_dimension");
      ok &= eq(limits.max_external_files, defaults.max_external_files, "max_external_files");
      ok &= eq(limits.struct_size, sizeof(ImpawsLimits), "struct_size kept");
      ok &= eq(static_cast<u64>(impaws_limits_get_defaults(nullptr)), IMPAWS_STATUS_INVALID_ARGUMENT, "NULL limits");
      return ok;
    }

    auto c_null_handling() -> bool
    {
      bool ok = true;
      impaws_scene_destroy(nullptr);
      impaws_report_destroy(nullptr);
      impaws_export_result_destroy(nullptr);
      impaws_decoded_image_destroy(nullptr);
      ok &= eq(impaws_report_entry_count(nullptr), 0, "NULL report count");
      ok &= eq(impaws_export_result_file_count(nullptr), 0, "NULL export result count");

      ImpawsSceneCounts counts = IMPAWS_SCENE_COUNTS_INIT;
      ok &=
          eq(static_cast<u64>(impaws_scene_get_counts(nullptr, &counts)), IMPAWS_STATUS_INVALID_ARGUMENT, "NULL scene");
      ImpawsScene handle{make_test_scene()};
      ok &= eq(static_cast<u64>(impaws_scene_get_counts(&handle, nullptr)), IMPAWS_STATUS_INVALID_ARGUMENT, "NULL out");

      ImpawsReportEntry entry = IMPAWS_REPORT_ENTRY_INIT;
      ok &= eq(static_cast<u64>(impaws_report_get_entry(nullptr, 0, &entry)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "NULL report entry");

      ImpawsScene *scene = nullptr;
      ok &= eq(static_cast<u64>(impaws_import_memory("abc", 3, nullptr, nullptr, nullptr, nullptr)),
               IMPAWS_STATUS_INVALID_ARGUMENT, "NULL out_scene");
      ok &= eq(static_cast<u64>(impaws_import_memory(nullptr, 3, nullptr, nullptr, &scene, nullptr)),
               IMPAWS_STATUS_INVALID_ARGUMENT, "NULL data");
      ok &= eq(static_cast<u64>(impaws_import_file(nullptr, nullptr, &scene, nullptr)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "NULL path");
      ok &= check(scene == nullptr, "out_scene stays NULL");
      return ok;
    }

    auto c_scene_getters() -> bool
    {
      bool ok = true;
      ImpawsScene handle{make_test_scene()};
      const TestScene &source = test_scene();

      ImpawsSceneCounts counts = IMPAWS_SCENE_COUNTS_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_counts(&handle, &counts)), IMPAWS_STATUS_OK, "counts");
      ok &= eq(counts.nodes, 2, "nodes");
      ok &= eq(counts.root_nodes, 1, "root_nodes");
      ok &= eq(counts.meshes, 1, "meshes");
      ok &= eq(counts.materials, 1, "materials");
      ok &= eq(counts.textures, 0, "textures");
      ok &= eq(counts.images, 0, "images");
      ok &= eq(counts.skeletons, 0, "skeletons");
      ok &= eq(counts.clips, 0, "clips");
      ok &= eq(counts.baked_clips, 0, "baked_clips");
      ok &= eq(counts.cameras, 0, "cameras");
      ok &= eq(counts.lights, 0, "lights");
      ok &= eq(counts.metadata, 1, "metadata");
      ok &= eq(counts.struct_size, sizeof(ImpawsSceneCounts), "counts struct_size kept");

      ImpawsSceneInfo info = IMPAWS_SCENE_INFO_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_info(&handle, &info)), IMPAWS_STATUS_OK, "info");
      ok &= eq(static_cast<u64>(info.source_format), IMPAWS_FORMAT_GLB, "source_format");
      ok &= check(view_equals(info.generator, "tests"), "generator");
      ok &= eq(info.root_nodes.count, 1, "root node count");
      ok &= check(info.root_nodes.data == source.roots, "root nodes are zero-copy");
      ok &= eq(info.metadata.begin, 0, "scene metadata begin");
      ok &= eq(info.metadata.count, 1, "scene metadata count");
      ok &= check(info.source_unit_to_metres == 1.0, "unit");

      ImpawsNode root = IMPAWS_NODE_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_node(&handle, 0, &root)), IMPAWS_STATUS_OK, "node 0");
      ok &= check(view_equals(root.name, "root"), "node 0 name");
      ok &= eq(root.parent, IMPAWS_INVALID_INDEX, "node 0 parent");
      ok &= eq(root.children.count, 1, "node 0 children");
      ok &= check(root.children.data != nullptr && root.children.data[0] == 1, "node 0 child index");
      ok &= eq(root.meshes.count, 0, "node 0 meshes");
      ok &= eq(root.camera, IMPAWS_INVALID_INDEX, "node 0 camera");
      ok &= eq(root.light, IMPAWS_INVALID_INDEX, "node 0 light");
      ok &= check(root.translation.x == 1.0f && root.translation.y == 2.0f && root.translation.z == 3.0f,
                  "node 0 translation");
      ok &= check(root.rotation.x == 0.0f && root.rotation.y == 0.0f && root.rotation.z == 0.0f &&
                      root.rotation.w == 1.0f,
                  "node 0 rotation is x, y, z, w");
      ok &= check(root.world_matrix.m[12] == 1.0f && root.world_matrix.m[13] == 2.0f &&
                      root.world_matrix.m[14] == 3.0f && root.world_matrix.m[15] == 1.0f,
                  "node 0 world matrix is column-major");
      ok &= check(root.local_matrix.m[0] == 1.0f && root.local_matrix.m[5] == 1.0f, "node 0 local matrix");
      ok &= eq(root.metadata.count, 1, "node 0 metadata");

      ImpawsNode child = IMPAWS_NODE_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_node(&handle, 1, &child)), IMPAWS_STATUS_OK, "node 1");
      ok &= check(view_equals(child.name, "child"), "node 1 name");
      ok &= eq(child.parent, 0, "node 1 parent");
      ok &= eq(child.meshes.count, 1, "node 1 meshes");
      ok &= check(child.meshes.data == source.child_meshes, "node 1 mesh list is zero-copy");
      ok &= check(child.scale.x == 2.0f && child.scale.y == 2.0f && child.scale.z == 2.0f, "node 1 scale");
      ok &= eq(child.flags, IMPAWS_NODE_NON_TRS, "node 1 flags");

      ImpawsMesh mesh = IMPAWS_MESH_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 0, &mesh)), IMPAWS_STATUS_OK, "mesh");
      ok &= check(view_equals(mesh.name, "tri"), "mesh name");
      ok &= eq(static_cast<u64>(mesh.primitive), IMPAWS_PRIMITIVE_TRIANGLES, "mesh primitive");
      ok &= eq(mesh.vertex_count, 3, "mesh vertex_count");
      ok &= eq(mesh.material, 0, "mesh material");
      ok &= eq(mesh.skeleton, IMPAWS_INVALID_INDEX, "mesh skeleton");
      ok &= check(mesh.bounds.max.x == 1.0f && mesh.bounds.max.y == 1.0f && mesh.bounds.max.z == 0.0f, "bounds");
      ok &= eq(mesh.indices.count, 3, "index count");
      ok &= eq(mesh.indices.index_size, 2, "index size");
      ok &= check(mesh.indices.data == source.indices, "indices are zero-copy");
      ok &= eq(mesh.positions.count, 3, "position count");
      ok &= check(static_cast<const void *>(mesh.positions.data) == static_cast<const void *>(source.positions),
                  "positions are zero-copy");
      ok &= check(mesh.positions.data[1].x == 1.0f && mesh.positions.data[2].y == 1.0f, "position values");
      ok &= eq(mesh.normals.count, 0, "no normals");
      ok &= eq(mesh.tangents.count, 0, "no tangents");
      ok &= eq(mesh.uv_set_count, 1, "uv_set_count");
      ok &= eq(mesh.color_set_count, 0, "color_set_count");
      ok &= eq(mesh.skin_set_count, 0, "skin_set_count");
      ok &= eq(mesh.morph_target_count, 0, "morph_target_count");
      ok &= eq(mesh.custom_attribute_count, 0, "custom_attribute_count");

      ImpawsUvSet uv = IMPAWS_UV_SET_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_uv_set(&handle, 0, 0, &uv)), IMPAWS_STATUS_OK, "uv set");
      ok &= check(view_equals(uv.name, "uv0"), "uv set name");
      ok &= eq(uv.uv.count, 3, "uv count");
      ok &= check(uv.uv.data[1].x == 1.0f && uv.uv.data[2].y == 1.0f, "uv values");

      ImpawsMaterial material = IMPAWS_MATERIAL_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_material(&handle, 0, &material)), IMPAWS_STATUS_OK, "material");
      ok &= check(view_equals(material.name, "paint"), "material name");
      ok &= eq(static_cast<u64>(material.alpha_mode), IMPAWS_ALPHA_MODE_MASK, "alpha mode");
      ok &= check(material.alpha_cutoff == 0.4f, "alpha cutoff");
      ok &= eq(material.flags, IMPAWS_MATERIAL_DOUBLE_SIDED, "material flags");
      ok &= eq(material.extensions, IMPAWS_MATERIAL_EXT_IOR, "material extensions");
      ok &= check(material.base_color_factor.x == 0.25f && material.base_color_factor.y == 0.5f &&
                      material.base_color_factor.z == 0.75f && material.base_color_factor.w == 1.0f,
                  "base color factor");
      ok &= check(material.metallic_factor == 1.0f && material.roughness_factor == 0.5f, "metal-rough factors");
      ok &= check(material.ior == 1.4f, "ior");
      ok &= eq(material.base_color_texture.texture, IMPAWS_INVALID_INDEX, "no base color texture");
      ok &= check(material.base_color_texture.scale == 1.0f && material.base_color_texture.transform.scale.x == 1.0f,
                  "texture ref defaults");
      ok &= check(material.emissive_strength == 1.0f, "emissive strength default");

      ImpawsMetadataEntry meta = IMPAWS_METADATA_ENTRY_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_metadata(&handle, 0, &meta)), IMPAWS_STATUS_OK, "metadata");
      ok &= check(view_equals(meta.key, "author"), "metadata key");
      ok &= eq(static_cast<u64>(meta.type), IMPAWS_META_STRING, "metadata type");
      ok &= check(view_equals(meta.string, "ias"), "metadata string");
      ok &= eq(static_cast<u64>(meta.b), 0, "metadata bool");
      return ok;
    }

    auto c_getters_out_of_range() -> bool
    {
      bool ok = true;
      ImpawsScene handle{make_test_scene()};
      const u64 bad = IMPAWS_STATUS_INVALID_ARGUMENT;

      ImpawsNode node = IMPAWS_NODE_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_node(&handle, 2, &node)), bad, "node 2");
      ok &= eq(static_cast<u64>(impaws_scene_get_node(&handle, IMPAWS_INVALID_INDEX, &node)), bad, "node -1");
      ImpawsMesh mesh = IMPAWS_MESH_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 1, &mesh)), bad, "mesh 1");
      ImpawsMaterial material = IMPAWS_MATERIAL_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_material(&handle, 1, &material)), bad, "material 1");
      ImpawsMetadataEntry meta = IMPAWS_METADATA_ENTRY_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_metadata(&handle, 1, &meta)), bad, "metadata 1");
      ImpawsUvSet uv = IMPAWS_UV_SET_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_uv_set(&handle, 0, 1, &uv)), bad, "uv set 1");
      ok &= eq(static_cast<u64>(impaws_mesh_get_uv_set(&handle, 1, 0, &uv)), bad, "uv set of mesh 1");
      ImpawsColorSet colors = IMPAWS_COLOR_SET_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_color_set(&handle, 0, 0, &colors)), bad, "color set 0");
      ImpawsSkinSet skin = IMPAWS_SKIN_SET_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_skin_set(&handle, 0, 0, &skin)), bad, "skin set 0");
      ImpawsMorphTarget morph = IMPAWS_MORPH_TARGET_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_morph_target(&handle, 0, 0, &morph)), bad, "morph target 0");
      ImpawsCustomAttribute custom = IMPAWS_CUSTOM_ATTRIBUTE_INIT;
      ok &= eq(static_cast<u64>(impaws_mesh_get_custom_attribute(&handle, 0, 0, &custom)), bad, "custom 0");
      ImpawsTexture texture = IMPAWS_TEXTURE_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_texture(&handle, 0, &texture)), bad, "texture 0");
      ImpawsImage image = IMPAWS_IMAGE_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_image(&handle, 0, &image)), bad, "image 0");
      ImpawsSkeleton skeleton = IMPAWS_SKELETON_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_skeleton(&handle, 0, &skeleton)), bad, "skeleton 0");
      ImpawsAnimationClip clip = IMPAWS_ANIMATION_CLIP_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_clip(&handle, 0, &clip)), bad, "clip 0");
      ImpawsChannel channel = IMPAWS_CHANNEL_INIT;
      ok &= eq(static_cast<u64>(impaws_clip_get_channel(&handle, 0, 0, &channel)), bad, "channel of clip 0");
      ImpawsBakedClip baked = IMPAWS_BAKED_CLIP_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_baked_clip(&handle, 0, &baked)), bad, "baked clip 0");
      ImpawsCamera camera = IMPAWS_CAMERA_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_camera(&handle, 0, &camera)), bad, "camera 0");
      ImpawsLight light = IMPAWS_LIGHT_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_light(&handle, 0, &light)), bad, "light 0");
      ImpawsReportEntry entry = IMPAWS_REPORT_ENTRY_INIT;
      ok &= eq(static_cast<u64>(impaws_scene_get_node(&handle, 0, nullptr)), bad, "NULL out node");
      ok &= eq(static_cast<u64>(impaws_report_get_entry(nullptr, 0, &entry)), bad, "NULL report");
      ok &= eq(static_cast<u64>(impaws_export_result_get_file(nullptr, 0, nullptr)), bad, "NULL export result");
      ok &= eq(static_cast<u64>(impaws_decoded_image_get_view(nullptr, nullptr)), bad, "NULL decoded image");

      // A failed getter leaves the view alone.
      ok &= eq(node.struct_size, sizeof(ImpawsNode), "failed getter keeps struct_size");
      ok &= eq(node.parent, 0, "failed getter writes nothing");
      return ok;
    }

    auto c_partial_view() -> bool
    {
      bool ok = true;
      ImpawsScene handle{make_test_scene()};

      // A view whose struct_size ends right after vertex_count: only what is inside it is written.
      const size_t partial_size = offsetof(ImpawsMesh, vertex_count) + sizeof(uint32_t);
      ImpawsMesh mesh;
      std::memset(&mesh, 0xAB, sizeof(mesh));
      mesh.struct_size = static_cast<uint32_t>(partial_size);
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 0, &mesh)), IMPAWS_STATUS_OK, "partial mesh");
      ok &= eq(mesh.struct_size, partial_size, "struct_size stays as the caller set it");
      ok &= check(view_equals(mesh.name, "tri"), "the name is inside struct_size");
      ok &= eq(mesh.vertex_count, 3, "vertex_count is inside struct_size");

      bool untouched = true;
      // SAFETY: mesh is a plain C struct of sizeof(ImpawsMesh) bytes.
      AU_UNSAFE const auto *raw = reinterpret_cast<const unsigned char *>(&mesh);
      for (size_t i = partial_size; i < sizeof(ImpawsMesh); ++i)
      {
        if (raw[i] != 0xAB)
          untouched = false;
      }
      ok &= check(untouched, "bytes after struct_size are untouched");

      // A view from a newer header (larger struct_size) is filled as far as this library knows it.
      struct Bigger
      {
        ImpawsMesh mesh;
        unsigned char extra[16];
      } bigger;

      std::memset(&bigger, 0xCD, sizeof(bigger));
      bigger.mesh.struct_size = sizeof(Bigger);
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 0, &bigger.mesh)), IMPAWS_STATUS_OK, "larger view");
      ok &= eq(bigger.mesh.struct_size, sizeof(Bigger), "larger struct_size kept");
      ok &= eq(bigger.mesh.vertex_count, 3, "larger view is filled");
      bool extra_untouched = true;
      for (unsigned char byte : bigger.extra)
      {
        if (byte != 0xCD)
          extra_untouched = false;
      }
      ok &= check(extra_untouched, "the bytes of a newer header are untouched");

      // A struct_size that can't hold itself is a mistake.
      ImpawsMesh broken;
      std::memset(&broken, 0, sizeof(broken));
      broken.struct_size = 2;
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 0, &broken)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "struct_size too small");
      broken.struct_size = 0;
      ok &= eq(static_cast<u64>(impaws_scene_get_mesh(&handle, 0, &broken)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "struct_size zero");
      ok &= eq(broken.vertex_count, 0, "nothing written for a bad struct_size");
      return ok;
    }

    auto c_import_options() -> bool
    {
      bool ok = true;
      const char data[] = "glTF\x02\x00\x00\x00";
      ImpawsScene *scene = nullptr;
      ImpawsReport *report = nullptr;

      // Defaults: NULL options and zeroed options work, and reach the unsupported importer.
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, nullptr, &scene, &report)),
               IMPAWS_STATUS_UNSUPPORTED, "NULL options");
      impaws_report_destroy(report);
      ImpawsImportOptions options = IMPAWS_IMPORT_OPTIONS_INIT;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, "", &options, &scene, nullptr)),
               IMPAWS_STATUS_UNSUPPORTED, "zeroed options");

      // A zero limit means the default; a set one is applied.
      ImpawsLimits limits = IMPAWS_LIMITS_INIT;
      limits.max_input_bytes = 4;
      options.limits = &limits;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, nullptr)),
               IMPAWS_STATUS_LIMIT_EXCEEDED, "max_input_bytes");

      // Fields beyond struct_size are not read, even when they are set.
      options.struct_size = static_cast<uint32_t>(offsetof(ImpawsImportOptions, limits));
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, nullptr)),
               IMPAWS_STATUS_UNSUPPORTED, "limits beyond struct_size are ignored");

      // A larger struct_size (a newer header) only has sizeof read.
      struct Bigger
      {
        ImpawsImportOptions options;
        unsigned char extra[32];
      } bigger;

      std::memset(&bigger, 0, sizeof(bigger));
      bigger.options.struct_size = sizeof(Bigger);
      bigger.options.limits = &limits;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &bigger.options, &scene, nullptr)),
               IMPAWS_STATUS_LIMIT_EXCEEDED, "larger struct_size");

      // A struct_size that can't hold itself is an invalid argument, and the report says so.
      options.struct_size = 2;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, &report)),
               IMPAWS_STATUS_INVALID_ARGUMENT, "struct_size too small");
      ok &= eq(impaws_report_entry_count(report), 1, "report for a bad struct_size");
      impaws_report_destroy(report);
      options.struct_size = 0;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, nullptr)),
               IMPAWS_STATUS_INVALID_ARGUMENT, "struct_size zero");

      // scene_index and curve_tolerance conversions are not observable yet, but must be accepted.
      options = ImpawsImportOptions{sizeof(ImpawsImportOptions)};
      options.scene_index = 3;
      options.curve_tolerance = 0.01f;
      options.flags = IMPAWS_IMPORT_NO_EXTERNAL_FILES;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, nullptr)),
               IMPAWS_STATUS_UNSUPPORTED, "scene_index and curve_tolerance");
      ok &= check(scene == nullptr, "no scene on failure");
      return ok;
    }

    static void c_log(void *user_data, const ImpawsReportEntry *entry)
    {
      auto *counter = static_cast<CLogCounter *>(user_data);
      counter->calls++;
      counter->last_status = entry->status;
      counter->message_ok = entry->struct_size == sizeof(ImpawsReportEntry) && entry->message.size > 0 &&
                            entry->message.data[entry->message.size] == '\0';
    }

    auto c_import_reports_and_log() -> bool
    {
      bool ok = true;
      const char data[] = "glTF\x02\x00\x00\x00";
      ImpawsScene *scene = nullptr;
      ImpawsReport *report = nullptr;
      CLogCounter counter;

      ImpawsImportOptions options = IMPAWS_IMPORT_OPTIONS_INIT;
      options.log = &ApiBlock::c_log;
      options.log_user_data = &counter;
      ok &= eq(static_cast<u64>(impaws_import_memory(data, 8, nullptr, &options, &scene, &report)),
               IMPAWS_STATUS_UNSUPPORTED, "import");
      ok &= eq(static_cast<u64>(counter.calls), 1, "the C log callback ran once");
      ok &= eq(static_cast<u64>(counter.last_status), IMPAWS_STATUS_UNSUPPORTED, "log status");
      ok &= check(counter.message_ok, "the log entry is complete");

      ok &= check(report != nullptr, "a report is produced");
      ok &= eq(impaws_report_entry_count(report), 1, "one entry");
      ImpawsReportEntry entry = IMPAWS_REPORT_ENTRY_INIT;
      ok &= eq(static_cast<u64>(impaws_report_get_entry(report, 0, &entry)), IMPAWS_STATUS_OK, "get entry");
      ok &= eq(static_cast<u64>(entry.severity), IMPAWS_SEVERITY_ERROR, "severity");
      ok &= eq(static_cast<u64>(entry.status), IMPAWS_STATUS_UNSUPPORTED, "status");
      ok &= eq(static_cast<u64>(entry.domain), 5, "domain is App");
      ok &= eq(static_cast<u64>(entry.code), IMPAWS_STATUS_UNSUPPORTED, "code");
      ok &= check(entry.message.size > 0 && entry.message.data != nullptr, "message");
      ok &= check(view_equals(entry.message, "no importer for glb yet"), "message text");
      ok &= eq(entry.source_file.size, 0, "no source file");
      ok &= eq(entry.line, 0, "no line");
      ok &= eq(static_cast<u64>(impaws_report_get_entry(report, 1, &entry)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "entry out of range");
      impaws_report_destroy(report);

      // A C-level argument error also lands in the report.
      report = nullptr;
      ok &= eq(static_cast<u64>(impaws_import_file(nullptr, nullptr, &scene, &report)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "NULL path");
      ok &= eq(impaws_report_entry_count(report), 1, "argument error report");
      impaws_report_destroy(report);

      // A missing file.
      report = nullptr;
      ok &= eq(static_cast<u64>(impaws_import_file("/nonexistent-impaws-dir/none.glb", nullptr, &scene, &report)),
               IMPAWS_STATUS_IO_ERROR, "missing file");
      ok &= eq(impaws_report_entry_count(report), 1, "missing file report");
      impaws_report_destroy(report);
      return ok;
    }

    auto c_unfinished_operations() -> bool
    {
      bool ok = true;
      ImpawsScene handle{make_test_scene()};
      ImpawsReport *report = nullptr;
      ImpawsScene *out_scene = nullptr;

      ImpawsProcessOptions process_options = IMPAWS_PROCESS_OPTIONS_INIT;
      ok &= eq(static_cast<u64>(impaws_process(&handle, &process_options, &out_scene, &report)),
               IMPAWS_STATUS_UNSUPPORTED, "process");
      ok &= eq(impaws_report_entry_count(report), 1, "process report");
      impaws_report_destroy(report);
      ok &= eq(static_cast<u64>(impaws_process(nullptr, nullptr, &out_scene, nullptr)), IMPAWS_STATUS_INVALID_ARGUMENT,
               "process NULL scene");

      ImpawsExportResult *result = nullptr;
      report = nullptr;
      ok &= eq(static_cast<u64>(impaws_export_memory(&handle, IMPAWS_FORMAT_GLB, nullptr, &result, &report)),
               IMPAWS_STATUS_UNSUPPORTED, "export_memory");
      ok &= check(result == nullptr, "no export result on failure");
      ok &= eq(impaws_report_entry_count(report), 1, "export report");
      impaws_report_destroy(report);
      ok &= eq(static_cast<u64>(impaws_export_file(&handle, "out.glb", nullptr, nullptr)), IMPAWS_STATUS_UNSUPPORTED,
               "export_file");

      ImpawsDecodedImage *image = nullptr;
      ok &= eq(static_cast<u64>(impaws_image_decode(&handle, 0, nullptr, &image, nullptr)),
               IMPAWS_STATUS_INVALID_ARGUMENT, "decode with no images");
      ok &= check(image == nullptr, "no decoded image on failure");
      return ok;
    }
  };

  test::AutoRegister<ApiBlock> g_api_block;
} // namespace
