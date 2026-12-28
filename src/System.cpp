/*************************************
	System.cpp

	(c) 1999 Jonas Spillmann

	Contains system-depending routines such as creating windows and video buffers
**************************************/

#include "System.hpp"
#include "sdl3_window_compat.h"
#include "sdl3_render_compat.h"
#include "Graphfil.hpp"
#include <sys/time.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include "Appl.hpp"
#include "Level.hpp"
#include "Player.hpp"


extern	FILE	*logFile;
extern  CSystem *gSystem;
extern  CApplication	*gApplication;
extern  CLevel			*gLevel;
extern  tConfigData		*gConfigData;

int		InitializeSoundSystem();

/* This function may run in a separate event thread */
static bool SDLCALL FilterEvents(void *userdata, SDL_Event *event) {
	(void)userdata;
        
        /* This quit event signals the closing of the window */
        if ( (event->type == SDL_EVENT_QUIT) ) {
                exit(0);
                return(0);
        }
        if ( event->type == SDL_EVENT_KEY_DOWN ) {
               if (event->key.mod & (SDL_KMOD_LALT | SDL_KMOD_RALT)) {
               		switch (event->key.key) {
               		case SDLK_RETURN:
               		    if (!event->key.repeat)
               		        gSystem->ToggleFullscreen();
               		    break;
               		case (SDLK_S):
               		    gSystem->ScreenShot();
               		    break;
               		case (SDLK_N):
               			gApplication->command = kCmdNextLevel;
               			break;
               		case (SDLK_P):
               			gApplication->command = kCmdPrevLevel;
               			break;
               		case (SDLK_W):
               			((CPlayer *)gLevel->player)->GetItAll();
               			break;
               		default:
               			break;
               		}
               		return(0);
               }
        }
        return(1);
}

char *CSystem::QualifyHomeDir(const char *fname)
{
	char *tmp = new char[strlen(homeDir)+strlen(fname)+2];
	sprintf(tmp, "%s/%s", homeDir, fname);
	
	return tmp;
}

char *CSystem::QualifyDataDir(const char *fname)
{
	char *tmp = new char[strlen(dataDir)+strlen(fname)+2];
	sprintf(tmp, "%s/%s", dataDir, fname);
	
	return tmp;
}

void CSystem::GetHomeDir()
{
	char *tmp;

	if ((tmp = getenv("HOME"))) {
		homeDir = new char[strlen(tmp)+strlen(kHomeName)+2];
		sprintf(homeDir, "%s/%s", tmp, kHomeName);
	} else {
		homeDir = strdup(".");
	}
	mkdir(homeDir, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH);
}

//---------------------------------------------------------
CSystem::CSystem(const char *theName)
/*	In: theName: Name of the application

	Register the application class and allocates space for the palette

	WP: -
*/
{
	GetHomeDir();
	dataDir = new char[strlen(INSTALL_DIR)+1];
	strcpy(dataDir, INSTALL_DIR);
	
	char	*logFileName = QualifyHomeDir(kLogFileName);

	logFile = fopen(logFileName, "w");  // by LL

	strcpy(name, theName);

	/* Initialize SDL */
    if ( !SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO) ) {
       MSG("SDL_Init_Failed.");
       MSG(SDL_GetError());
 
       exit(1);
    }
    atexit(SDL_Quit);

	// Ignore most events
	SDL_SetEventEnabled(SDL_EVENT_MOUSE_MOTION, false);
	SDL_SetEventEnabled(SDL_EVENT_MOUSE_BUTTON_UP, false);
	SDL_SetEventEnabled(SDL_EVENT_MOUSE_BUTTON_DOWN, false);
	/* Filter quit and key events */
	SDL_SetEventFilter(FilterEvents, NULL);

	sdl_window   = NULL;
	sdl_renderer = NULL;
	sdl_texture  = NULL;
	sdl_palette  = NULL;
	screenPort   = NULL;

	textout = false;

	palColors = new RGBcolor[256];
	palette = new SDL_Color[256];
	startTicks = 0;
	
}


//------------------------------------
CSystem::~CSystem()
/*
	Releases SDL
*/
{

}

//-----------------------------------------------------------------------------
void CSystem::NewWindow(short left, short top, short width, short height)
/*	In: left, top, width, height: position and size of windows being created
		Usually left and top are set to 0 and width, height are equal to the screen size

	Creates a new window
	Initializes DirectX
	Calls sound initialization

	WP:	* Application class registered
*/
{
	MSG("InitializeSoundSystem\n");
	workingSound = gConfigData->haveSound && !(InitializeSoundSystem());
}


//----------------------------------------------------------
void CSystem::DisposeWindow()
/*	
	Destroys window
*/
{
	SDL_Quit();
}


//-----------------------------------------------------------------------
void CSystem::AllocateScreen(short rx, short ry, short depth)
{
	/* Game always renders at its native 640x480; rx/ry is the window size. */
	const int game_w = 640;
	const int game_h = 480;
	(void)depth;

	MSG("Allocating screens\n");

	Uint32 win_flags = 0;
	if (gConfigData->tryFullScreen)
		win_flags = SDL_WINDOW_FULLSCREEN;

	sdl_window = CompatCreateWindow("Amphetamine", rx, ry, 0, win_flags);
	if (!sdl_window) {
		fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
		exit(1);
	}

	sdl_renderer = CompatCreateRenderer(sdl_window);
	if (!sdl_renderer) {
		fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
		exit(1);
	}
	SDL_SetRenderLogicalPresentation(sdl_renderer, game_w, game_h, SDL_LOGICAL_PRESENTATION_LETTERBOX);

	sdl_texture = SDL_CreateTexture(sdl_renderer,
	                                SDL_PIXELFORMAT_ARGB8888,
	                                SDL_TEXTUREACCESS_STREAMING,
	                                game_w, game_h);
	if (!sdl_texture) {
		fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
		exit(1);
	}

	sdl_palette = SDL_CreatePalette(256);
	screenPort  = SDL_CreateSurface(game_w, game_h, SDL_PIXELFORMAT_INDEX8);
	if (!screenPort) {
		fprintf(stderr, "SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
		exit(1);
	}

	PaintString(name, 0, 0, 0);
	SDL_HideCursor();
}


// -------------------------------------------------
tGraphicBuffer	*CSystem::AllocateBuffer(short rx, short ry)
{
	tGraphicBuffer	*port;

	MSG("Allocate a buffer\n");
	port = SDL_CreateSurface(rx, ry, SDL_PIXELFORMAT_INDEX8);
	if (port == NULL) Error("Error while creating an SDL Surface", 0);

	return port;
}

//-------------------------------------------------------
void	CSystem::DisposeScreen()
/* Disposes the screen buffer
*/
{
	if (screenPort) SDL_DestroySurface(screenPort);
}

//------------------------------------------------------
void	CSystem::DisposeBuffer(tGraphicBuffer *buffer)
/*	In: buffer: buffer being disposed
	
	Disposes the indicated graphic buffer

	WP: * buffer exists and is not locked
*/
{	
	if (buffer) SDL_DestroySurface(buffer);
}


// --------------------------------------------------------
void	CSystem::LoadPalette(const char *name)
/*	In: name: Name of palette file. The palette file must be a *.gif image file
				with a saved palette. The image itself is ignored

	Reads the palette file and stores the color information in the allocated palette array
	Transforms the palette to a DirectDraw - palette and loads it
	Make this palette active for the screen buffer

	WP: * directDraw - object allocated
		* palette allocated (in CSystem::CSystem)
		* The file name must exist
*/
{
	Graphic_file	*gf = read_graphic_file(QualifyDataDir(name));
	if (!gf) Error("Cannot find or open the palette file (*.pal)", 0);
	
	for (short n = 0; n < 256; n ++) {
		palColors[n].red = gf->palette[n].red;
		palColors[n].green = gf->palette[n].green;
		palColors[n].blue = gf->palette[n].blue;
	}

	free_graphic_file(gf);
	
	// Alle Farben der Reihe nach aus dem File lesen
    for (short i=0; i<256; i++) {
      	palette[i].r   = palColors[i].red;
       	palette[i].g = palColors[i].green;
        palette[i].b  = palColors[i].blue;
	}

	// Perform funny color switch
	for (short i = 0; i < 256; i++)
		palette[i].a = 255;
	palette[0].r = 0;
	palette[0].g = 0;
	palette[0].b = 0;
	palette[255].r = 255;
	palette[255].g = 255;
	palette[255].b = 255;
	
	SDL_SetPaletteColors(sdl_palette, palette, 0, 256);
	SDL_SetSurfacePalette(screenPort, sdl_palette);
}

// --------------------------------------------------------
void	CSystem::SetBufferPalette(tGraphicBuffer *buffer)
/*	In: buffer: The buffer the palette should be made active
	
	Makes the palette active for the indicated buffer. For each buffer this routine
	must be called

	WP:	* buffer exists
		* The palette is loaded (done in LoadPalette)
*/
{
	SDL_SetSurfacePalette(buffer, sdl_palette);
}

// -------------------------------------------------------------------------
unsigned char *CSystem::GetBufferPtr(tGraphicBuffer *buffer, short *width)
// In: buffer: The buffer being locked for pixel access
//		
// Out:	width: Actual width of pixel plane of this buffer
//
// Prepares the graphic buffer indicated for drawing and returns the actual width
// and the adress of the plane
// if buffer = 0L, then the standard screen buffer will be locked
// 
// WP:	* buffer exists
//		* width points to a valid container
{
	if ( SDL_MUSTLOCK(buffer) ) {
         if ( !SDL_LockSurface(buffer) )
         return NULL;
    }
    
	*width = buffer->pitch;

	return (unsigned char *)buffer->pixels;
}

// -----------------------------------------------------------
void	CSystem::ReleaseBufferPtr(tGraphicBuffer *buffer)
// Unlocks the graphic buffer indicated. If buffer = 0L, then the standard 
// screen buffer will be unlocked
{
	if ( SDL_MUSTLOCK(buffer) ) {
    	SDL_UnlockSurface(buffer);
    }
}

// ----------------------------------------------------------------
void CSystem::FlipSurfaces(tGraphicBuffer *buffer, short width, short height, short posx, short posy)
{
	if (buffer) {
		SDL_Rect rcRect   = {0, 0, width, height};
		SDL_Rect destRect = {posx, posy, width, height};

		SDL_BlitSurface(buffer, &rcRect, screenPort, &destRect);

		/* Convert the 8bpp shadow surface to RGBA and upload to the GPU texture */
		SDL_Surface *rgba = SDL_ConvertSurface(screenPort, SDL_PIXELFORMAT_ARGB8888);
		if (rgba) {
			SDL_UpdateTexture(sdl_texture, NULL, rgba->pixels, rgba->pitch);
			SDL_DestroySurface(rgba);
		}
		SDL_SetTextureBlendMode(sdl_texture, SDL_BLENDMODE_NONE);
		SDL_RenderClear(sdl_renderer);
		SDL_RenderTexture(sdl_renderer, sdl_texture, NULL, NULL);
		SDL_RenderPresent(sdl_renderer);
	}
}

void	CSystem::ProcessEvents() 
{
	SDL_Event event;
	while (SDL_PollEvent(&event)) { 
			
	}   // Luke
}


//----------------------------------------------
boolVar	CSystem::KeyPressed(int key)
// In: key: Virtual key code of the tested key
// Out: True if the key is being pressed
//
// WP: -
{
	const bool *keyboard_state;

	ProcessEvents();
	keyboard_state = SDL_GetKeyboardState(NULL);
	return (boolVar)(keyboard_state[SDL_GetScancodeFromKey((SDL_Keycode)key, NULL)] != 0);
}

//--------------------------------------------------------
void	CSystem::Error(const char *message, short errorNo)
/*	In: message: Error text
		errorNo: Error number

	Writes the message followed by the error number in the log file

	WP: * logFile exists
*/
{
	MSG(message); fprintf(logFile, " %d\n", errorNo); fflush(logFile);
}


long 	CSystem::GetTickCount()
{
	// Unused
	struct timeval now;
	long  ticks;

	gettimeofday(&now, NULL);
	ticks=now.tv_sec*1000+now.tv_usec/1000;
	return ticks;
}
	
//---------------------------------------------
long	CSystem::GetTicks()
/*	Out: Ticks
	
	WP: startTicks is valid (done in ResetTicks)
*/
{	
	return (SDL_GetTicks() + startTicks);
}

//---------------------------------------------------
void	CSystem::ResetTicks(long startTickOffset)
/*	In: startTickOffset: Reset value for ticks
	
*/
{
	startTicks = -SDL_GetTicks() + startTickOffset;
}

//-----------------------------------------------------------------------------------
void	CSystem::PaintString(const char *text, short x, short y, unsigned long foreColor)
/*	In: text: Text being drawn
		x, y: Position on screen
		foreColor: color of text

	Draws the text on the screen. Usually you do not call this routine

	WP: * screenPort is allocated
*/
{
	if (sdl_window) SDL_SetWindowTitle(sdl_window, text);
}

void 	CSystem::ScreenShot()
{
	if (screenPort) {
		char *fileName = QualifyHomeDir("screenshot.bmp");
		SDL_SaveBMP(screenPort, fileName);
		delete [] fileName;
	}
}

FILE	*CSystem::FindFile(const char *fname)
{
	FILE *tmp;

	if ((tmp=fopen(gSystem->QualifyHomeDir(fname), "r")))
		return tmp;

	if ((tmp=fopen(gSystem->QualifyDataDir(fname), "r")))
		return tmp;

	return NULL;
}

void CSystem::ToggleFullscreen()
{
	/* ask the window: a remembered flag can get out of step with it */
	bool fullscreen = !(SDL_GetWindowFlags(sdl_window) & SDL_WINDOW_FULLSCREEN);
	SDL_SetWindowFullscreen(sdl_window, fullscreen);
	if (!fullscreen)
		SDL_SetWindowPosition(sdl_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}