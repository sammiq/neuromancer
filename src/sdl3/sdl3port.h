/* sdl3port.h: what the SDL3 port's own files share. */

#ifndef SDL3PORT_H
#define SDL3PORT_H

/* port_data.c */
void port_data_init(void);

/* files.c: where NEURO1.DAT and NEURO2.DAT are (the current directory, or
 * the one given on the command line); save games go there too */
extern const char *port_data_dir;
void port_files_check(void);

/* video.c */
void port_video_init(void);
void port_pump_events(void);
void port_window_to_screen(float wx, float wy, int *x, int *y);

/* input.c */
union SDL_Event;
void port_input_event(const union SDL_Event *e);

/* stubs.c: report an unported routine, once per name */
void port_stub(const char *name);
#define STUB() port_stub(__func__)

#endif
