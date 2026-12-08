/* "GL on Direct3D": the small part of OpenGL that Ember uses, running on Direct3D 11 or 12.
 * Shared by the Windows client (draws into the game's swap chain) and the Windows launcher (its own swap chain). */
#ifndef EMBER_GL_D3D_H
#define EMBER_GL_D3D_H

/* Start drawing into the swap chain's current back buffer. queue is the ID3D12CommandQueue the game presents with
 * (ignored for Direct3D 11). Returns 0 if nothing can be drawn this frame. */
int gd_begin(void *swapchain, void *queue);
void gd_end(void);

/* The swap chain is about to be resized or destroyed: let go of its buffers (waits for the GPU if needed). */
void gd_release_buffers(void);

/* Goes up every time the graphics device changed: all textures, buffers and programs are gone then. */
extern int gd_generation;

extern int gd_width, gd_height;     /* back buffer size of the last gd_begin */
extern int gd_api;                  /* 11, 12, or 0 = nothing yet */
extern int gd_msaa;                 /* set before the first gd_begin: samples for an own render target (launcher, D3D11 only) */
extern volatile int gd_unlock_fps;  /* eglSwapInterval(0) was asked for: present without waiting for the screen */
extern char gd_error[256];          /* why drawing does not work, for the log and the launcher */

void *plat_gl_proc(const char *name);
unsigned plat_query_surface(void *, void *, int, int *);
#endif
