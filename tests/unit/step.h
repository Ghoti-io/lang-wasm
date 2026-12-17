/* SPDX-License-Identifier: LGPL-3.0-only */
/**
 * @file
 *
 * Invocation and resume with the run's result and outcome folded into one
 * value, so that an assertion of ::GLWASM_OK means the run finished and can
 * never pass on a pause. ::step::kPaused is a value no library function
 * returns. The library's own two-value form is tested where it matters
 * (test_boundary_wasm.cpp).
 */
#ifndef GLWASM_TESTS_STEP_H
#define GLWASM_TESTS_STEP_H

#include <ghoti.io/lang-wasm/host.h>


namespace step {

constexpr GLWASM_Result kPaused = GLWASM_RESULT_COUNT;

inline GLWASM_Result fold(GLWASM_Result result, GRCORE_Outcome outcome) {
  return result == GLWASM_OK && outcome == GRCORE_OUTCOME_PAUSED ? kPaused
                                                                 : result;
}

#define GLWASM_STEP(name, function)                                        \
  template <typename... A> GLWASM_Result name(A... arguments) {            \
    GRCORE_Outcome outcome = GRCORE_OUTCOME_FINISHED;                      \
    const GLWASM_Result result = function(arguments..., &outcome);         \
    return fold(result, outcome);                                          \
  }

GLWASM_STEP(instantiate, glwasm_store_instantiate)
GLWASM_STEP(invoke, glwasm_runtime_invoke)
GLWASM_STEP(invoke_results, glwasm_runtime_invoke_results)
GLWASM_STEP(invoke_export, glwasm_runtime_invoke_export)
GLWASM_STEP(invoke_export_results, glwasm_runtime_invoke_export_results)
GLWASM_STEP(invoke_nested, glwasm_runtime_invoke_nested)
GLWASM_STEP(invoke_nested_results, glwasm_runtime_invoke_nested_results)
GLWASM_STEP(resume_nested, glwasm_runtime_resume_nested)
GLWASM_STEP(resume_nested_results, glwasm_runtime_resume_nested_results)
#undef GLWASM_STEP

/* The owned resumes also report whether the run is paused again. */
inline GLWASM_Result resume(GLWASM_Runtime *runtime, uint64_t *result,
    int *paused) {
  GRCORE_Outcome outcome = GRCORE_OUTCOME_FINISHED;
  const GLWASM_Result status =
      glwasm_runtime_resume(runtime, result, &outcome);
  if (paused)
    *paused = status == GLWASM_OK && outcome == GRCORE_OUTCOME_PAUSED;
  return fold(status, outcome);
}
inline GLWASM_Result resume_results(GLWASM_Runtime *runtime,
    uint64_t *results, uint32_t *result_count, int *paused) {
  GRCORE_Outcome outcome = GRCORE_OUTCOME_FINISHED;
  const GLWASM_Result status =
      glwasm_runtime_resume_results(runtime, results, result_count, &outcome);
  if (paused)
    *paused = status == GLWASM_OK && outcome == GRCORE_OUTCOME_PAUSED;
  return fold(status, outcome);
}

} // namespace step

#endif
