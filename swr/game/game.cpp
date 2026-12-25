#include "vnba/game/vnba_game.h"
namespace vnba::game {
static Profile make()
{
	Profile p {};
	p.id = "swrdc"; p.title = "STAR WARS RACER - RECOMP"; p.libraryName = "Star Wars Racer Recomp";
	p.menuTitle[0] = "EPISODE I"; p.menuTitle[1] = "RACER"; p.menuBackdrop = 1; p.exeName = "StarWarsRacer-Recomp";
	p.romZip = "dreamcast/*.chd"; p.biosZip = "";
	p.entry = 0x0C010000; p.progStart = 0x0C010000; p.progEnd = 0x0C109200;
	p.githubRepo = NAOMI_GAME_REPO; p.assetWin = p.assetLinux = ""; p.builderWin = p.builderLinux = "";
	p.board = Board::Dreamcast; p.codeSegment = 0x80000000; p.discFolder = "dreamcast"; p.discProduct = "T23001D"; p.analogSticks = true;
	return p;
}
const Profile& profile() { static const Profile p = make(); return p; }
}
