/* SPDX-License-Identifier: GPL-3.0-or-later */
/* tam-atom, the Tamlinux widget toolkit: everything an app needs in one
 * include. The layers can also be included one at a time (arch/layers.md):
 *
 *   atom/loop.h    main loop             atom/draw.h    software drawing
 *   atom/font.h    TrueType text         atom/theme.h   theme tokens
 *   atom/keys.h    keyboard state        atom/wl.h      Wayland windows
 *   atom/ui.h      widgets               atom/reader.h  the document view
 *   atom/bars.h    status line, find bar and Commands menu
 *   atom/rows.h    a list with columns   atom/grid.h    a character grid
 */
#ifndef ATOM_ATOM_H
#define ATOM_ATOM_H

#include "atom/bars.h"
#include "atom/draw.h"
#include "atom/font.h"
#include "atom/keys.h"
#include "atom/loop.h"
#include "atom/reader.h"
#include "atom/rows.h"
#include "atom/grid.h"
#include "atom/theme.h"
#include "atom/ui.h"
#include "atom/version.h"

/* The tam-atom version linked in (ATOM_VERSION_STRING is the one built
 * against; they match, since tam-atom links statically). */
const char *atom_version(void);

#endif
