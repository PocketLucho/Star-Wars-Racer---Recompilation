// STAR WARS RACER - RECOMP: the games of this program. The launcher switches between them.
#include "profiles.h"

const vnba::game::Profile *const kTitles[2] = { &kArcade, &kDreamcast };

const vnba::game::Profile& vnba::game::profile() { return *kTitles[vnba::game::titleIndex()]; }
