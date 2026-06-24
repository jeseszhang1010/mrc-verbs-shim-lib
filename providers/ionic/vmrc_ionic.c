// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

/*
 * Ionic provider overlay (built only with `make VMRC_PROVIDER=ionic`).
 *
 * This is the ONLY translation unit that knows ionic-specific symbol names and
 * versions. The core shim stays provider-neutral. Each interceptor recovers the
 * genuine provider QP and forwards opaquely via the shared framework, so the
 * shim never mirrors any provider struct layout.
 */

#include <stdint.h>

#include "include/vmrc_provider.h"

/* ANP/RCCL enable GPU-direct access on the QP. */
VMRC_DEFINE_QP_FORWARD(ionic_dv_qp_set_gda, "IONIC_1.0", int,
                       (struct ibv_qp * qp, _Bool enable_send, _Bool enable_recv),
                       (real_qp, enable_send, enable_recv))

/* ANP/RCCL program the per-plane route. `route` stays opaque. */
VMRC_DEFINE_QP_FORWARD(ionic_dv_qp_set_puec_plane_route, "IONIC_1.0", int,
                       (struct ibv_qp * qp, uint8_t plane_idx, void* route),
                       (real_qp, plane_idx, route))

/* perftest (and others) set multiplane connection info. `conn_info` stays opaque. */
VMRC_DEFINE_QP_FORWARD(ionic_dv_qp_set_multiplane_conn_info, "IONIC_1.2", int,
                       (struct ibv_qp * qp, const void* conn_info), (real_qp, conn_info))
