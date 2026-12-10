// Off-device check of the Reborn corner reset policy on the view tree that
// iOS 16.2 SpringBoard builds while an app closes into its icon: the overlay
// accessory holds the home bar and an icon overlay, whose SBIconView is scaled
// up to the card and clips the reparented page in its crossfade container.
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "../iOS27AnimationsReborn/CornerResetPolicy.h"

typedef struct Node {
    const char *name;
    double width, scale, cornerRadius; // local bounds width, own transform scale, layer radius
    int parent;
} Node;

// 14 Pro Max: 430 pt card, 64 pt icon, so the overlay scales the icon view by 430/64.
static const double W = 430, S = 430.0 / 64.0;
static const Node tree[] = {
    {"SBFluidSwitcherSpaceOverlayAccessoryView", 430, 1, 215, -1},  // 0 root, droplet radius
    {"SBFluidSwitcherIconOverlayView", 430, 1, 215, 0},             // 1
    {"SBIconView", 64, S, 0, 1},                                    // 2
    {"SBIconImageCrossfadeView", 64, 1, 0, 2},                      // 3
    {"UIView", 64, 1, 32, 3},                                       // 4 crossfade container: clips the card
    {"SBAppSwitcherPageView", 430, 64.0 / 430.0, 215, 4},           // 5 page moved into the crossfade
    {"SBIconBadgeView", 26, 1, 13, 2},                              // 6
    {"SBHomeGrabberRotationView", 430, 1, 0, 0},                    // 7
    {"SBHomeGrabberView", 154, 1, 0, 7},                            // 8
    {"MTLumaDodgePillView", 154, 1, 4, 8},                          // 9 home bar pill
    {"UIView", 154, 1, 4, 0},                                       // 10 a small rounded view outside the grabber
};
enum { kCount = sizeof(tree) / sizeof(tree[0]) };

static double WidthInRoot(int i) {
    double width = tree[i].width;
    for (int p = i; p > 0; p = tree[p].parent) width *= tree[p].scale;
    return width;
}

static int Skipped(int i, bool (*skips)(const char *)) {
    for (int p = i; p >= 0; p = tree[p].parent)
        if (skips(tree[p].name)) return 1;
    return 0;
}

// Beta 2.1 policy, kept here to prove the test reproduces the regression.
static bool Beta21Skips(const char *name) {
    return CG27CornerResetSkipsClass(name) || strstr(name, "IconView") || strstr(name, "IconImage");
}
static bool Beta21Follows(int i) { return tree[i].width > 1 && tree[i].width >= 0.5 * tree[0].width; }

static bool Resets(int i) {
    return !Skipped(i, CG27CornerResetSkipsClass) && tree[i].cornerRadius > 0 &&
        CG27CornerResetFollowsCard(tree[i].width, WidthInRoot(i), tree[0].width);
}

int main(void) {
    // The regression: beta 2.1 never reached the layer that clips the closing card.
    assert(Skipped(4, Beta21Skips) && !Beta21Follows(4));
    assert(Skipped(5, Beta21Skips));

    // Card clipping layers follow the card corner, including the scaled icon subtree.
    assert(Resets(0) && Resets(1) && Resets(4) && Resets(5));
    assert(fabs(WidthInRoot(4) - W) < 1e-9);

    // The reset target radius * localWidth / W lands on the card corner on screen.
    double radius = 97, target = radius * tree[4].width / W;
    assert(fabs(target * WidthInRoot(4) / tree[4].width - radius) < 1e-9);

    // Home bar pill and badge keep their stock radius (by class and by size).
    assert(!Resets(6) && !Resets(9));
    assert(!CG27CornerResetFollowsCard(tree[9].width, WidthInRoot(9), tree[0].width));
    assert(CG27CornerResetSkipsClass("SBHomeGrabberView") && CG27CornerResetSkipsClass("MTLumaDodgePillView") &&
           CG27CornerResetSkipsClass("SBIconBadgeView"));
    assert(!CG27CornerResetSkipsClass("SBIconView") && !CG27CornerResetSkipsClass("SBIconImageCrossfadeView") &&
           !CG27CornerResetSkipsClass(NULL));

    // Small unscaled rounded views stay out; degenerate geometry is rejected.
    assert(!Resets(10));
    assert(!CG27CornerResetFollowsCard(64, NAN, 430) && !CG27CornerResetFollowsCard(1, 430, 430) &&
           !CG27CornerResetFollowsCard(64, 430, 0));

    puts("reborn corner reset: ok");
    return 0;
}
