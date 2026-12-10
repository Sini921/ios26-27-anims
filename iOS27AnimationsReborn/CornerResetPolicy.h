#pragma once

// Which rounded views the corner reset rescales to the card corner. Plain C so
// tests/reborn-corner-reset.c can check it off-device.

#include <math.h>
#include <stdbool.h>
#include <string.h>

// The home bar pill and icon badges keep their stock radius, with their whole
// subtree: rescaling them is a model change that SpringBoard never undoes.
static inline bool CG27CornerResetSkipsClass(const char *name) {
    return name && (strstr(name, "Badge") || strstr(name, "HomeGrabber") || strstr(name, "LumaDodge"));
}

// Only card-sized layers follow the card corner. Size is measured in the root's
// coordinate space (widthInRoot = bounds converted to the item container or
// accessory): when an app closes, SpringBoard moves the page into an icon view
// that is scaled up to the card, and the icon-sized crossfade container inside
// it is what clips the card. Local bounds would call it small.
static inline bool CG27CornerResetFollowsCard(double localWidth, double widthInRoot, double rootWidth) {
    return localWidth > 1 && rootWidth > 1 && isfinite(widthInRoot) && widthInRoot >= 0.5 * rootWidth;
}
