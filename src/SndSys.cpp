#include "SndSys.hpp"
#include "Level.hpp"
#include "ConstVal.hpp"

extern	CSoundSystem	*gSoundSystem;
extern	CLevel			*gLevel;
extern	tConstValues	*gConst;
extern	tConfigData		*gConfigData;

const short kMaxUserSound = 10;

int InitializeSoundSystem()
{
	if (Mix_OpenAudio(MIX_DEFAULT_FREQUENCY, MIX_DEFAULT_FORMAT, 2, 512) < 0) {
		fprintf(stderr, "Mix_OpenAudio: %s\n", Mix_GetError());
		return -1;
	}
	Mix_AllocateChannels(32);
	return 0;
}

CSoundSystem::CSoundSystem(int status)
{
	state = status;

	for (short n = 0; n < kNumWeapons; n++) {
		weaponLaunchSounds[n] = new CSound(kWeaponLaunchSounds[n]);
		weaponHitSounds[n]    = new CSound(kWeaponHitSounds[n]);
	}

	platformGo      = new CSound(kPlatformGoSound);
	platformStop    = new CSound(kPlatformStopSound);
	lightOn         = new CSound(kLightOnSound);
	lightOff        = new CSound(kLightOffSound);
	firestoneDamage = new CSound(kFirestoneDamage);
	selMenu         = new CSound(kSelMenuSound);
	entrMenu        = new CSound(kEntrMenuSound);
	openMenu        = new CSound(kOpenMenuSound);
	playerJump      = new CSound(kPlayerJumpSound);
	playerDive      = new CSound(kPlayerDiveSound);
	playerPickup    = new CSound(kPlayerPickupSound);

	minDistance = gConst->kSoundMinDistance * gConst->kSoundMinDistance;
	maxDistance = gConst->kSoundMaxDistance * gConst->kSoundMaxDistance;

	currentMaxSound = MIX_MAX_VOLUME * gConfigData->soundVolume / kMaxUserSound;
}

CSoundSystem::~CSoundSystem()
{
	for (short n = 0; n < kNumWeapons; n++) {
		delete weaponLaunchSounds[n];
		delete weaponHitSounds[n];
	}
	delete platformGo;
	delete platformStop;
	delete lightOn;
	delete lightOff;
	delete firestoneDamage;
	delete selMenu;
	delete entrMenu;
	delete openMenu;
	delete playerJump;
	delete playerDive;
	delete playerPickup;

	Mix_CloseAudio();
}

void CSoundSystem::Play(CSound *which, double x, double y)
{
	if (!state || !which || !which->chunk) return;

	long distance = (long)(
		(x - gLevel->focus->xm) * (x - gLevel->focus->xm) +
		(y - gLevel->focus->ym) * (y - gLevel->focus->ym));

	int vol;
	if (distance < minDistance) {
		vol = currentMaxSound;
	} else if (distance < maxDistance) {
		double factor = double(distance - minDistance) / double(maxDistance - minDistance);
		vol = (int)(currentMaxSound - currentMaxSound * factor);
	} else {
		return;
	}

	int ch = Mix_PlayChannel(-1, which->chunk, 0);
	if (ch >= 0) {
		Mix_Volume(ch, vol);
		which->lastChannel = ch;
	}
}
