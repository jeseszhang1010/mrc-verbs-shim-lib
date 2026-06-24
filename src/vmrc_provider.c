// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

/* Provider-neutral extension helpers. See include/vmrc_provider.h. */

#define _GNU_SOURCE

#include "include/vmrc_provider.h"

#include <dlfcn.h>
#include <stddef.h>

#include "include/vmrc_log.h"
#include "include/vmrc_symbols.h"
#include "mrc.h"

struct ibv_qp *vmrc_provider_qp(struct ibv_qp *dummy_qp) {
  struct vmrc_symbols_t *symbols;
  struct mrc_qp *vmrc_qp;

  if (dummy_qp == NULL) return NULL;

  /* The shim stashes the mrc_qp* in dummy->send_cq (same convention used by
   * post_send/post_recv/modify_qp). */
  vmrc_qp = (struct mrc_qp *)dummy_qp->send_cq;
  if (vmrc_qp == NULL) return NULL;

  symbols = vmrc_symbols_get();
  if (symbols == NULL || symbols->mrc_qp_get_verbs_qp_internal == NULL) return NULL;

  /* Official MRC accessor -- no dependency on private libmrc struct layout. */
  return symbols->mrc_qp_get_verbs_qp_internal(vmrc_qp);
}

void *vmrc_resolve_next(const char *name, const char *version) {
  void *sym = NULL;

  if (name == NULL) return NULL;

  if (version != NULL) sym = dlvsym(RTLD_NEXT, name, version);
  if (sym == NULL) sym = dlsym(RTLD_NEXT, name);

  return sym;
}
