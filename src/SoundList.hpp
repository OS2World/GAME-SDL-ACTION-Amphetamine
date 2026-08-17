#if !defined(_AMPH_SOUND_LIST_)
#define _AMPH_SOUND_LIST_

extern "C" {
#include <SDL2/SDL_mixer.h>
}

class CSound
{
public:
    Mix_Chunk *chunk;
    int        volume;
    int        lastChannel;

    CSound(const char *wav);
    ~CSound();
    void SetVol(long vol);
    bool isPlaying() const;
};

#endif
