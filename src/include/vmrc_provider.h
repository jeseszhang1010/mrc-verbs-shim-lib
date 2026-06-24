// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

#ifndef _VMRC_PROVIDER_H_
#define _VMRC_PROVIDER_H_

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include <infiniband/verbs.h>

#include "include/vmrc_log.h"

/*
 * Provider-neutral extension framework.
 *
 * Some applications/CCLs call provider-specific direct-verbs helpers (e.g.
 * <provider>_dv_qp_set_*) directly on the QP returned by ibv_create_qp(). Under
 * the shim that QP is a dummy, so the genuine provider would reject it. This
 * framework lets a provider overlay declare a thin pass-through interceptor that:
 *   1. recovers the genuine provider QP that libmrc created internally, and
 *   2. forwards the call to the real, versioned provider symbol.
 *
 * No provider-specific names appear in the core shim. A provider overlay (built
 * only when VMRC_PROVIDER is selected, or maintained out-of-tree) supplies the
 * symbol name, ELF version node and signature via VMRC_DEFINE_QP_FORWARD.
 */

/*
 * Recover the genuine provider ibv_qp backing a shim dummy QP.
 *
 * Uses the MRC public accessor (mrc_qp_get_verbs_qp); it does NOT assume any
 * private libmrc struct layout. Returns NULL on error (including when the running
 * libmrc does not export the accessor).
 */
struct ibv_qp *vmrc_provider_qp(struct ibv_qp *dummy_qp);

/*
 * Resolve a genuine, optionally-versioned symbol from the next object in the link
 * chain, skipping the shim's own export. Pass version == NULL for an unversioned
 * lookup. Returns NULL if the symbol cannot be found.
 */
void *vmrc_resolve_next(const char *name, const char *version);

/*
 * Define a pass-through interceptor for a provider helper whose FIRST argument is
 * an ibv_qp* (the shim dummy) and whose remaining arguments are forwarded
 * opaquely. The shim recovers the real provider QP and forwards to the genuine,
 * versioned provider symbol.
 *
 * Requirements:
 *   - The first parameter in `params` MUST be named `qp`.
 *   - `fwdargs` MUST pass `real_qp` (the recovered QP) in place of `qp`.
 *
 * Arguments:
 *   sym     - exported/intercepted symbol name (e.g. foo_dv_qp_set_bar)
 *   ver     - ELF version node string (e.g. "FOO_1.0")
 *   rettype - return type of the helper
 *   params  - full parameter list, first param is (struct ibv_qp *qp, ...)
 *   fwdargs - argument list to forward, with real_qp in place of qp
 */
#define VMRC_DEFINE_QP_FORWARD(sym, ver, rettype, params, fwdargs)              \
  __asm__(".symver ovwrt_" #sym ", " #sym "@@" ver);                           \
  __attribute__((visibility("default"))) rettype ovwrt_##sym params {          \
    static rettype (*real_fn) params = NULL;                                   \
    struct ibv_qp *real_qp;                                                    \
    VMRC_DEBUG_PRINT("In " #sym);                                              \
    real_qp = vmrc_provider_qp(qp);                                            \
    VMRC_CHECK_PRINT_EXIT(real_qp, 1, #sym ": could not recover provider qp"); \
    if (real_fn == NULL) *(void **)&real_fn = vmrc_resolve_next(#sym, ver);    \
    VMRC_CHECK_PRINT_EXIT(real_fn, 1,                                          \
                          #sym ": could not resolve real provider symbol");    \
    return real_fn fwdargs;                                                    \
  }

#endif /* _VMRC_PROVIDER_H_ */
