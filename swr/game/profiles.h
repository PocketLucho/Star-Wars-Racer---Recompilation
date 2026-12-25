// The two games of this program (vnba::game::Profile, base/core/vnba/game/vnba_game.h).
#pragma once
#include "vnba/game/vnba_game.h"

extern const vnba::game::Profile kArcade;		// arcade.cpp: Star Wars Racer Arcade (Sega Hikaru, 2000)
extern const vnba::game::Profile kDreamcast;	// dreamcast.cpp: Star Wars Episode I Racer (Dreamcast, 2000)
extern const vnba::game::Profile *const kTitles[2];

// the parts both share
constexpr void commonProfile(vnba::game::Profile& p)
{
	p.title = "STAR WARS RACER - RECOMP";
	p.libraryName = "Star Wars Racer Recomp";
	p.exeName = "StarWarsRacer-Recomp";
	p.menuBackdrop = 1;
	p.githubRepo = NAOMI_GAME_REPO;
	p.assetWin = "StarWarsRacer-Recomp-win64.zip";
	p.assetLinux = "StarWarsRacer-Recomp-linux-x64.tar.gz";
	p.builderWin = "CONSTRUIR_JUEGO.bat";
	p.builderLinux = "build_game.sh";
	p.titles = kTitles;
	p.titleCount = 2;
}
