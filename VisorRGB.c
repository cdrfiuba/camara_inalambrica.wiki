/*
 * VisorRGB.c
 *
 *  Visor de archivos que salen de bayer2rgb24()
 *
 *  This program is under GPL term :-)
 */

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/ioctl.h>

#include <linux/compiler.h>
#include <linux/videodev.h>

#define PLUS	1
#define MINUS	-1

/*
 * FIX ME:
 * Use change_ctrl as soon as possible
 */
#define STEP	4

#include <SDL/SDL.h>

int main( int argc, char **argv)
{
	unsigned long int x, y, f;
	unsigned char *d;
	//unsigned char d[640*480*3];
	int c;

	Uint32 rmask, gmask, bmask, amask;
	Uint32 delay = 100 ; /* 1/25 * 1000 */

	SDL_Surface *screen;
	SDL_Surface *show ;
	SDL_Rect dest;
	SDL_Event event;

	FILE *pFile;

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
	rmask = 0xff000000;
	gmask = 0x00ff0000;
	bmask = 0x0000ff00;
	amask = 0x000000ff;
#else
	rmask = 0x000000ff;
	gmask = 0x0000ff00;
	bmask = 0x00ff0000;
	amask = 0xff000000;
#endif

	if (argc != 5) {
        	fprintf(stdout, "Usage: %s <input.rgb> <width> <height> <downscalefact>\n"
			"Where downscalefact must be 1,2 or 4 and width*downscalefact "
			"and height*downscalefact\nmust be multiple of 16 and <= than max res\n", 
			argv[0]);
		return 1;
	}
	
	x = atoi(argv[2]);
	y = atoi(argv[3]);
	f = atoi(argv[4]);

	if (SDL_Init (SDL_INIT_VIDEO) < 0) {
		fprintf (stderr, "Impossible d'initialiser SDL\n");
		exit (1);
	}

	screen = SDL_SetVideoMode( x, y, 24, SDL_SWSURFACE|SDL_DOUBLEBUF|SDL_ANYFORMAT);
	if( screen == NULL ) {
		fprintf (stderr, "Impossible de passer en %ldx%ld en %d bpp \n", x , y , 24 );
		exit (1);
	}

	SDL_WM_SetCaption( "Visor de imagenes rgb", NULL );

	d = (char*)malloc(x * y *3);
	if( d == NULL ) {
		perror("Lack of memory !! :-(");
		exit(1);
	}

	if(!(pFile = fopen(argv[1],"rb"))){
		printf("ERROR: no puede abrir el archivo para lectura\n");
		return 0;
	}
	
	if (!(fread(d,sizeof(char),(x*y*3),pFile))){
		printf("ERROR: no puede leer del archivo\n");
		return 0;
	}

	show = SDL_CreateRGBSurfaceFrom( (void *)d, x, y, 24, x*3, rmask, gmask, bmask, 0 );
	if( show == NULL ) {
		printf("Erreur lors de la création de la SDL_Surface\n");
	} else {
		dest.x = 0 ; 
		dest.y = 0 ;
		dest.w = x ;
		dest.h = y ;
   	 
	if( SDL_BlitSurface( show, NULL, screen, &dest) != 0 ) {
		printf("SDL_BlitSurface failed.\n");
	}
		SDL_Flip( screen );
    	}
	SDL_Delay(delay);
	while(1){
		c=getchar();
		if (c=='n')
			break;
	}
	//while(1){
	//	SDL_PollEvent(&event);
	//	if(event.type==SDL_QUIT){
	//		break;
	//	}
	//}
	SDL_FreeSurface( screen );
	SDL_FreeSurface( show ) ;
	SDL_Quit();
	fclose(pFile);
	free(d);
	return 0;
}
