// Impaws: Modern Asset Importer Library
//
// Copyright (C) 2026 I-A-S (ias@iasoft.dev)
// Copyright (C) 2026 IASoft (PVT) LTD (contact@iasoft.dev)
//
// This source code is licensed under the Apache License, Version 2.0.
// A copy of this license is included in the LICENSE file at the root of this project,
// and is also available at <https://www.apache.org/licenses/LICENSE-2.0>.

// The C API's opaque handle types. Internal: shared by the C shim and the tests, which build
// handles around scenes made in memory. Include it after `import auxid;` and `import impaws;`.

#pragma once

#include <impaws/impaws.h>

struct ImpawsScene
{
  impw::Scene scene;
};

struct ImpawsReport
{
  impw::Report report;
};

struct ImpawsExportResult
{
  au::Vec<impw::ExportedFile> files;
};

struct ImpawsDecodedImage
{
  impw::DecodedImage image;
};
