#include "SoundList.hpp"
#include "System.hpp"

extern CSystem *gSystem;

CSound::CSound(const char *wav)
    : chunk(NULL), volume(MIX_MAX_VOLUME), lastChannel(-1)
{
    if (wav)
        chunk = Mix_LoadWAV(gSystem->QualifyDataDir(wav));
}

CSound::~CSound()
{
    if (chunk)
        Mix_FreeChunk(chunk);
}

void CSound::SetVol(long vol)
{
    volume = (int)vol;
}

bool CSound::isPlaying() const
{
    return lastChannel >= 0 && Mix_Playing(lastChannel);
}
