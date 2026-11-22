/* SPDX-License-Identifier: MIT */

#pragma once

/* Host tests do not have a board devicetree. */
#define DT_HAS_CHOSEN(...) 0
#define DT_NODE_EXISTS(...) 0
#define DT_NODE_HAS_COMPAT(...) 0
