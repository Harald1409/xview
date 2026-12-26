#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int
main(int argc, char *argv[])
{
   Display     *display;
   int         screen;
   XSizeHints  sizehints;      
   Window      window;
   XEvent      event;
   XButtonEvent *button;
   XColormapEvent *colormap;
   short	i;
   int         done = 0;
   Colormap    cmap, orig_cmap;
   XVisualInfo   vTemplate, *visualList;
   int          visualsMatched;
   Visual       *visual;
   int          depth, writable;
   XSetWindowAttributes atts;
   XColor      color;

   display = XOpenDisplay("");
   screen = DefaultScreen ( display );
   window = XDefaultRootWindow(display);

   vTemplate.screen = screen;
   vTemplate.depth = 8;
   vTemplate.class = PseudoColor;
   visualList = XGetVisualInfo(display, 
      VisualScreenMask|VisualClassMask|VisualDepthMask,
      &vTemplate, &visualsMatched);
   if ( visualsMatched == 0 ) {
      puts("visual not found, using default");
      visual = DefaultVisual( display, screen );
      depth = DefaultDepth( display, screen );
   } else {
      printf("found %d visuals\n", visualsMatched);
      visual = visualList[0].visual;
      depth = visualList[0].depth;
   }

   sizehints.x = 200;
   sizehints.y = 0;
   sizehints.width = sizehints.height = 150;
   sizehints.flags = USSize | USPosition;

   /* Only these visuals have colormap cells that can be changed */
   writable = visual->class == PseudoColor || visual->class == GrayScale ||
      visual->class == DirectColor;
   cmap = XCreateColormap( display,window, visual,
      writable ? AllocAll : AllocNone);
   orig_cmap = DefaultColormap(display, DefaultScreen(display));
   atts.colormap = cmap;
   atts.border_pixel = 0;

   window = XCreateWindow(display,DefaultRootWindow(display), 
            sizehints.x, sizehints.y, sizehints.width, sizehints.height,
	    0, depth, InputOutput, visual, CWColormap | CWBorderPixel, &atts);

   XSetStandardProperties(display, window, argv[0],
		      argv[0], None, argv, 1, &sizehints);

   color.flags = DoRed|DoGreen|DoBlue;
   srand(time(0));
   printf("Allocating %d colors\n", visual->map_entries);
   for (color.pixel=0; writable && color.pixel < visual->map_entries; color.pixel++) {
      color.red =   rand()%65536;
      color.green = rand()%65536;
      color.blue =  rand()%65536;
      XStoreColor ( display, cmap, &color );
   }

   /* while (visualsMatched > 0)
       XFree(visualList[--visualsMatched]);
   */
   if (visualList)
      XFree((char *)visualList);
   /*  Now that the screen is defined, select inputs and get them  */
   XSelectInput(display, window, ButtonPressMask | ColormapChangeMask);
   XMapWindow(display, window);

   do {
      XNextEvent ( display, &event );
      switch (event.type) {
	  case ButtonPress:
	     printf ("*********  Found ButtonPress event ********\n");
	     button = (XButtonEvent *) &event;
	     printf ("button is %d\n", button->button );
		 if (button->button == 3)
		    done = -1;
	     break;
	  case ColormapNotify:
	     printf ("*********  Found ColormapNotify event ********\n");
	     colormap = (XColormapEvent *) &event;
	     if ( colormap->state == ColormapInstalled )
		 printf ("Colormap has been installed\n");
	     else 
		 printf ("Colormap has been uninstalled\n");
	     printf ("Colormap is %d\n", colormap->colormap );
	     printf ("Associated window is %d\n", colormap->window );
      }
   } while (!done);
   XCloseDisplay(display);
   return 0;
}
