#ifndef __AMP_SYSTEM__
#define __AMP_SYSTEM__


#include <stdlib.h>
#include <stdarg.h>
#include <math.h>
#include <stdio.h>
#include "AmpHead.hpp"

extern "C" {
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL3/SDL.h>
}

#ifndef INSTALL_DIR
#define INSTALL_DIR  "/usr/local/games/amph"
#endif

#if SDL_BYTEORDER == SDL_LIL_ENDIAN
#undef __BIG_ENDIAN__
#else
#define __BIG_ENDIAN__ 1
#endif

typedef bool boolVar;

const char 	kHomeName[] = ".amph";

enum {
	kKeyLeft = SDLK_LEFT,
	kKeyRight = SDLK_RIGHT,
	kKeyUp = SDLK_UP,
	kKeyDown = SDLK_DOWN,
	kKeyD = SDLK_D,
	kKeyC = SDLK_C,
	kKeyY = SDLK_Y,
	kKeyX = SDLK_X,
	kKeyScrLock = SDLK_SCROLLLOCK,
	kKeyPrscreen = SDLK_NUMLOCKCLEAR,
	kKeyEscape = SDLK_ESCAPE,
	kKeyTab = SDLK_TAB,
	kKeyPlus = SDLK_KP_PLUS,
	kKeyMinus = SDLK_KP_MINUS,
	kKeyControl = SDLK_LCTRL,
	kKeyReturn = SDLK_RETURN,
	kKeySpace = SDLK_SPACE
};

const unsigned char	kASCIISpace = 32;
const unsigned char	kASCIIEqual = 61;

const	long	kTicksPerSecond = 1000;
// Windows can't change the color indexes for black and white
const unsigned char	kWhiteColor = 255;
const unsigned char	kBlackColor = 0;

typedef SDL_Surface	tGraphicBuffer;

//************************* class CSystem ********************

class	CSystem {
protected:
//"""""""""""""""" Misc stuff
	char	name[16];
	long	startTicks;
	bool	textout;  
	
//"""""""""""""""" Graphics stuff
	tGraphicBuffer	*screenPort;
	SDL_Window	*sdl_window;
	SDL_Renderer	*sdl_renderer;
	SDL_Texture	*sdl_texture;
	SDL_Palette	*sdl_palette;
	SDL_Color	*palette;
  
public:
	RGBcolor	*palColors;
	char		*homeDir;
	char		*dataDir;
	int			workingSound;

//"""""""""""""""" System Stuff
	CSystem(const char *);
	~CSystem();

	void	NewWindow(short, short, short, short);
	void	DisposeWindow();
	
//"""""""""""""""" SDL Stuff
	void	AllocateScreen(short rx, short ry, short depth);
	tGraphicBuffer	*AllocateBuffer(short rx, short ry);
	void	DisposeBuffer(tGraphicBuffer *);
	void	DisposeScreen();
	void	LoadPalette(const char *name);
	void	SetBufferPalette(tGraphicBuffer *);
	unsigned char *GetBufferPtr(tGraphicBuffer *, short *width);
	void	ReleaseBufferPtr(tGraphicBuffer *);
	void	FlipSurfaces(tGraphicBuffer *, short width, short height, short posx, short posy);
	
//"""""""""""""""" User stuff
	void	Error(const char *message, short errorNo);
	boolVar	KeyPressed(int key);
	long	GetTicks();
	long	GetTickCount();
	void	ResetTicks(long startTickOffset);
	void	PaintString(const char *, short x, short y, unsigned long color);
	void	ProcessEvents();
	void	GetHomeDir();
	void	ToggleFullscreen();
	char	*QualifyDataDir(const char *fname);
	char	*QualifyHomeDir(const char *fname);
	void 	ScreenShot();
	FILE 	*FindFile(const char *fname);
};

#endif
