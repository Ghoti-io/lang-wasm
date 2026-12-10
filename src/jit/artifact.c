/*
 * SPDX-License-Identifier: LGPL-3.0-only
 *
 * Copyright (C) 2026 Corey Pennycuff
 *
 * This file is part of Ghoti.io Lang-wasm.
 *
 * Ghoti.io Lang-wasm is free software: you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License version 3 as
 * published by the Free Software Foundation.
 */

/**
 * @file artifact.c
 *
 * Pins module code-page storage through final JIT code destruction.
 */

#include <ghoti.io/lang-wasm/macros.h>
#include <ghoti.io/runtime-core/a/deopt.h>

#include "artifact_internal.h"

#include <ghoti.io/runtime-core/allocator.h>

typedef struct GLWASM_JitArtifact {
  GRJIT_Code *jit_code;
  GRCORE_CodePages *pages;
  const GRCORE_Allocator *allocator;
  /* The most cells any one site's deopt rebuild converts. The code's
   * metadata never changes once it is built, so this is counted once here
   * rather than at every compiled entry. SIZE_MAX when there is no
   * metadata. */
  size_t max_deopt_cells;
} GLWASM_JitArtifact;

static size_t count_max_deopt_cells(const GRJIT_Code *code) {
  const GRCORE_CodeMeta *meta = grjit_code_meta(code);
  if (!meta) return SIZE_MAX;
  size_t maximum = 0;
  for (size_t i = 0; i < meta->site_count; ++i) {
    size_t cells = grcore_deopt_converting_count(&meta->sites[i]);
    if (cells > maximum) maximum = cells;
  }
  return maximum;
}

static void jit_artifact_release(void *payload) {
  GLWASM_JitArtifact *artifact = payload;
  if (artifact == NULL) return;
  grjit_code_destroy(artifact->jit_code);
  GRCORE_CodePages *pages = artifact->pages;
  const GRCORE_Allocator *allocator = artifact->allocator;
  allocator->free_fn(allocator->ctx, artifact);
  grcore_code_pages_release(pages);
}

GLWASM_Result glwasm_jit_artifact_create(GRJIT_Code *jit_code,
    GRCORE_CodePages *pages, GRCORE_Code **out_code) {
  if (jit_code == NULL || pages == NULL || out_code == NULL)
    return GLWASM_ERR_INVALID;
  *out_code = NULL;
  const GRCORE_Allocator *allocator = grcore_allocator_default();
  if (allocator == NULL || allocator->malloc_fn == NULL ||
      allocator->free_fn == NULL) return GLWASM_ERR_INTERNAL;
  GLWASM_JitArtifact *artifact = allocator->malloc_fn(allocator->ctx,
      sizeof(*artifact));
  if (artifact == NULL) return GLWASM_ERR_OOM;
  artifact->jit_code = jit_code;
  artifact->pages = grcore_code_pages_retain(pages);
  artifact->allocator = allocator;
  artifact->max_deopt_cells = count_max_deopt_cells(jit_code);
  GRCORE_Result result = grcore_code_create(NULL, artifact,
      jit_artifact_release, out_code);
  if (result == GRCORE_OK) return GLWASM_OK;
  grcore_code_pages_release(artifact->pages);
  allocator->free_fn(allocator->ctx, artifact);
  if (result == GRCORE_ERR_OOM) return GLWASM_ERR_OOM;
  if (result == GRCORE_ERR_INVALID) return GLWASM_ERR_INVALID;
  return GLWASM_ERR_INTERNAL;
}

GRJIT_Code *glwasm_jit_artifact_code(GRCORE_Code *handle) {
  GLWASM_JitArtifact *artifact = handle == NULL
      ? NULL : grcore_code_payload(handle);
  return artifact == NULL ? NULL : artifact->jit_code;
}

size_t glwasm_jit_artifact_max_deopt_cells(GRCORE_Code *handle) {
  GLWASM_JitArtifact *artifact = handle == NULL
      ? NULL : grcore_code_payload(handle);
  return artifact == NULL ? SIZE_MAX : artifact->max_deopt_cells;
}
