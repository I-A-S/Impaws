/*
 * Impaws: Modern Asset Importer Library
 *
 * Copyright (C) 2026 I-A-S (ias@iasoft.dev)
 * Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
 *
 * This source code is licensed under the Apache License, Version 2.0.
 * A copy of this license is included in the LICENSE file at the root of this project,
 * and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.
 */

/* A plain C99 program: the header compiles as C, the C API links, and its basic contracts hold. */

#include <impaws/impaws.h>

#include <stdio.h>
#include <string.h>

static int g_failures = 0;

#define CHECK(condition)                                                                                               \
  do                                                                                                                   \
  {                                                                                                                    \
    if (!(condition))                                                                                                  \
    {                                                                                                                  \
      printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition);                                                    \
      ++g_failures;                                                                                                    \
    }                                                                                                                  \
  } while (0)

int main(void)
{
  /* Every *_INIT macro must compile cleanly under -Wall -Wextra -pedantic, and set struct_size. */
  ImpawsReportEntry report_entry = IMPAWS_REPORT_ENTRY_INIT;
  ImpawsLimits limits = IMPAWS_LIMITS_INIT;
  ImpawsImportOptions import_options = IMPAWS_IMPORT_OPTIONS_INIT;
  ImpawsSceneCounts counts = IMPAWS_SCENE_COUNTS_INIT;
  ImpawsSceneInfo info = IMPAWS_SCENE_INFO_INIT;
  ImpawsNode node = IMPAWS_NODE_INIT;
  ImpawsMesh mesh = IMPAWS_MESH_INIT;
  ImpawsUvSet uv_set = IMPAWS_UV_SET_INIT;
  ImpawsColorSet color_set = IMPAWS_COLOR_SET_INIT;
  ImpawsSkinSet skin_set = IMPAWS_SKIN_SET_INIT;
  ImpawsMorphTarget morph_target = IMPAWS_MORPH_TARGET_INIT;
  ImpawsCustomAttribute custom_attribute = IMPAWS_CUSTOM_ATTRIBUTE_INIT;
  ImpawsMaterial material = IMPAWS_MATERIAL_INIT;
  ImpawsTexture texture = IMPAWS_TEXTURE_INIT;
  ImpawsImage image = IMPAWS_IMAGE_INIT;
  ImpawsSkeleton skeleton = IMPAWS_SKELETON_INIT;
  ImpawsAnimationClip clip = IMPAWS_ANIMATION_CLIP_INIT;
  ImpawsChannel channel = IMPAWS_CHANNEL_INIT;
  ImpawsBakedClip baked_clip = IMPAWS_BAKED_CLIP_INIT;
  ImpawsCamera camera = IMPAWS_CAMERA_INIT;
  ImpawsLight light = IMPAWS_LIGHT_INIT;
  ImpawsMetadataEntry metadata_entry = IMPAWS_METADATA_ENTRY_INIT;
  ImpawsProcessOptions process_options = IMPAWS_PROCESS_OPTIONS_INIT;
  ImpawsExportOptions export_options = IMPAWS_EXPORT_OPTIONS_INIT;
  ImpawsExportedFile exported_file = IMPAWS_EXPORTED_FILE_INIT;
  ImpawsDecodeOptions decode_options = IMPAWS_DECODE_OPTIONS_INIT;
  ImpawsDecodedImageView decoded_view = IMPAWS_DECODED_IMAGE_VIEW_INIT;
  ImpawsReportEntry entry = IMPAWS_REPORT_ENTRY_INIT;

  const unsigned char bytes[] = {'g', 'l', 'T', 'F', 2, 0, 0, 0};
  ImpawsScene *scene = NULL;
  ImpawsReport *report = NULL;
  ImpawsStatus status;

  CHECK(report_entry.struct_size == sizeof(ImpawsReportEntry));
  CHECK(limits.struct_size == sizeof(ImpawsLimits));
  CHECK(import_options.struct_size == sizeof(ImpawsImportOptions));
  CHECK(counts.struct_size == sizeof(ImpawsSceneCounts));
  CHECK(info.struct_size == sizeof(ImpawsSceneInfo));
  CHECK(node.struct_size == sizeof(ImpawsNode));
  CHECK(mesh.struct_size == sizeof(ImpawsMesh));
  CHECK(uv_set.struct_size == sizeof(ImpawsUvSet));
  CHECK(color_set.struct_size == sizeof(ImpawsColorSet));
  CHECK(skin_set.struct_size == sizeof(ImpawsSkinSet));
  CHECK(morph_target.struct_size == sizeof(ImpawsMorphTarget));
  CHECK(custom_attribute.struct_size == sizeof(ImpawsCustomAttribute));
  CHECK(material.struct_size == sizeof(ImpawsMaterial));
  CHECK(texture.struct_size == sizeof(ImpawsTexture));
  CHECK(image.struct_size == sizeof(ImpawsImage));
  CHECK(skeleton.struct_size == sizeof(ImpawsSkeleton));
  CHECK(clip.struct_size == sizeof(ImpawsAnimationClip));
  CHECK(channel.struct_size == sizeof(ImpawsChannel));
  CHECK(baked_clip.struct_size == sizeof(ImpawsBakedClip));
  CHECK(camera.struct_size == sizeof(ImpawsCamera));
  CHECK(light.struct_size == sizeof(ImpawsLight));
  CHECK(metadata_entry.struct_size == sizeof(ImpawsMetadataEntry));
  CHECK(process_options.struct_size == sizeof(ImpawsProcessOptions));
  CHECK(export_options.struct_size == sizeof(ImpawsExportOptions));
  CHECK(exported_file.struct_size == sizeof(ImpawsExportedFile));
  CHECK(decode_options.struct_size == sizeof(ImpawsDecodeOptions));
  CHECK(decoded_view.struct_size == sizeof(ImpawsDecodedImageView));

  /* Version and status names. */
  CHECK(impaws_version() == IMPAWS_HEADER_VERSION);
  CHECK(impaws_check_version(IMPAWS_HEADER_VERSION) == IMPAWS_STATUS_OK);
  CHECK(strcmp(impaws_status_name(IMPAWS_STATUS_OK), "ok") == 0);
  CHECK(strcmp(impaws_status_name(IMPAWS_STATUS_UNSUPPORTED), "unsupported") == 0);
  CHECK(strcmp(impaws_status_name(IMPAWS_STATUS_INTERNAL), "internal") == 0);
  CHECK(strcmp(impaws_status_name(-5), "unknown") == 0);

  /* Defaults. */
  CHECK(impaws_limits_get_defaults(&limits) == IMPAWS_STATUS_OK);
  CHECK(limits.max_input_bytes != 0 && limits.max_vertices != 0);

  /* NULL handling. */
  impaws_scene_destroy(NULL);
  impaws_report_destroy(NULL);
  CHECK(impaws_report_entry_count(NULL) == 0);
  CHECK(impaws_scene_get_counts(NULL, &counts) == IMPAWS_STATUS_INVALID_ARGUMENT);

  /* An import that the library can't do yet fails cleanly, with a report. */
  status = impaws_import_memory(bytes, sizeof(bytes), NULL, NULL, &scene, &report);
  CHECK(status == IMPAWS_STATUS_UNSUPPORTED);
  CHECK(scene == NULL);
  CHECK(report != NULL);
  CHECK(impaws_report_entry_count(report) >= 1);
  status = impaws_report_get_entry(report, 0, &entry);
  CHECK(status == IMPAWS_STATUS_OK);
  CHECK(entry.severity == IMPAWS_SEVERITY_ERROR);
  CHECK(entry.status == IMPAWS_STATUS_UNSUPPORTED);
  CHECK(entry.message.data != NULL && entry.message.size > 0);
  CHECK(entry.struct_size == sizeof(ImpawsReportEntry));
  impaws_report_destroy(report);
  impaws_scene_destroy(scene);

  /* Without a report. */
  scene = NULL;
  CHECK(impaws_import_memory(bytes, sizeof(bytes), "glb", &import_options, &scene, NULL) == IMPAWS_STATUS_UNSUPPORTED);

  if (g_failures != 0)
  {
    printf("%d check(s) failed\n", g_failures);
    return 1;
  }
  printf("impaws C API smoke test: ok\n");
  return 0;
}
