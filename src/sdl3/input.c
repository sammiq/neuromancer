/* input.c: the keyboard and mouse, as the DOS game reads them.
 *
 * Keyboard: the PC BIOS's (int 16h).  Keys wait in a buffer of 15, each a
 * word: the PC scan code in the high byte, the ASCII code in the low byte
 * (0 for keys with none, such as the arrows), as a US keyboard gives them;
 * the shift flags are the BIOS's too.
 *
 * Mouse: the mouse driver's (int 33h), which the game limits to 320x200:
 * window positions are converted to the game's screen, letterboxing and
 * scaling allowed for.  Buttons: bit 0 left, bit 1 right, bit 2 middle.  A
 * press shows in the next poll even if the button was let go before it.
 * The game draws its own pointer, so the system's is hidden over the
 * window. */

#include <SDL3/SDL.h>
#include "port.h"
#include "sdl3port.h"

extern unsigned char mouse_buttons;
extern i16 mouse_x, mouse_y;

/* the BIOS keyboard buffer */
static u16 keys[15];
static int key_head, key_count;

static int mouse_on;
static int mouse_held;          /* buttons down now */
static int mouse_pressed;       /* buttons pressed since the last poll */
static float mouse_wx, mouse_wy;        /* in the window */

/* PC (set 1) scan codes */
static int scan_code(SDL_Scancode sc)
{
    static const unsigned char letters[26] = {
        0x1e, 0x30, 0x2e, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
        0x31, 0x18, 0x19, 0x10, 0x13, 0x1f, 0x14, 0x16, 0x2f, 0x11, 0x2d, 0x15, 0x2c,
    };

    if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)
        return letters[sc - SDL_SCANCODE_A];
    if (sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_0)
        return 0x02 + (sc - SDL_SCANCODE_1);
    if (sc >= SDL_SCANCODE_F1 && sc <= SDL_SCANCODE_F10)
        return 0x3b + (sc - SDL_SCANCODE_F1);
    switch (sc) {
    case SDL_SCANCODE_ESCAPE:       return 0x01;
    case SDL_SCANCODE_MINUS:        return 0x0c;
    case SDL_SCANCODE_EQUALS:       return 0x0d;
    case SDL_SCANCODE_BACKSPACE:    return 0x0e;
    case SDL_SCANCODE_TAB:          return 0x0f;
    case SDL_SCANCODE_LEFTBRACKET:  return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN:       return 0x1c;
    case SDL_SCANCODE_KP_ENTER:     return 0x1c;
    case SDL_SCANCODE_SEMICOLON:    return 0x27;
    case SDL_SCANCODE_APOSTROPHE:   return 0x28;
    case SDL_SCANCODE_GRAVE:        return 0x29;
    case SDL_SCANCODE_BACKSLASH:    return 0x2b;
    case SDL_SCANCODE_COMMA:        return 0x33;
    case SDL_SCANCODE_PERIOD:       return 0x34;
    case SDL_SCANCODE_SLASH:        return 0x35;
    case SDL_SCANCODE_KP_DIVIDE:    return 0x35;
    case SDL_SCANCODE_KP_MULTIPLY:  return 0x37;
    case SDL_SCANCODE_SPACE:        return 0x39;
    case SDL_SCANCODE_F11:          return 0x85;
    case SDL_SCANCODE_F12:          return 0x86;
    case SDL_SCANCODE_HOME:     case SDL_SCANCODE_KP_7: return 0x47;
    case SDL_SCANCODE_UP:       case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_PAGEUP:   case SDL_SCANCODE_KP_9: return 0x49;
    case SDL_SCANCODE_KP_MINUS:                         return 0x4a;
    case SDL_SCANCODE_LEFT:     case SDL_SCANCODE_KP_4: return 0x4b;
    case SDL_SCANCODE_KP_5:                             return 0x4c;
    case SDL_SCANCODE_RIGHT:    case SDL_SCANCODE_KP_6: return 0x4d;
    case SDL_SCANCODE_KP_PLUS:                          return 0x4e;
    case SDL_SCANCODE_END:      case SDL_SCANCODE_KP_1: return 0x4f;
    case SDL_SCANCODE_DOWN:     case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_PAGEDOWN: case SDL_SCANCODE_KP_3: return 0x51;
    case SDL_SCANCODE_INSERT:   case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_DELETE:   case SDL_SCANCODE_KP_PERIOD: return 0x53;
    default:                        return 0;
    }
}

static int is_keypad(SDL_Scancode sc)
{
    return sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_PERIOD;
}

/* The BIOS word for a key pressed with modifiers mod; 0 for none. */
static int bios_key(SDL_Scancode sc, SDL_Keymod mod)
{
    int scan = scan_code(sc);
    SDL_Keycode k;

    if (scan == 0)
        return 0;
    if (scan >= 0x3b && scan <= 0x44) {             /* F1-F10 */
        if (mod & SDL_KMOD_ALT)   return (scan + 0x2d) << 8;
        if (mod & SDL_KMOD_CTRL)  return (scan + 0x23) << 8;
        if (mod & SDL_KMOD_SHIFT) return (scan + 0x19) << 8;
        return scan << 8;
    }
    if (scan == 0x85 || scan == 0x86)               /* F11, F12 */
        return scan << 8;
    if (mod & SDL_KMOD_ALT)
        return scan << 8;
    /* the arrows and the keys around them: no ASCII (the keypad's give
     * digits when Num Lock is on) */
    if (scan >= 0x47 && scan <= 0x53 && scan != 0x4a && scan != 0x4e) {
        if (is_keypad(sc) && (mod & SDL_KMOD_NUM) && !(mod & SDL_KMOD_CTRL)) {
            k = SDL_GetKeyFromScancode(sc, mod, false);
            return scan << 8 | (k < 128 ? (int)k : 0);
        }
        return scan << 8;
    }
    if (mod & SDL_KMOD_CTRL) {
        if (sc >= SDL_SCANCODE_A && sc <= SDL_SCANCODE_Z)
            return scan << 8 | (1 + (sc - SDL_SCANCODE_A));     /* ^A = 1 */
        if (scan == 0x1c)
            return scan << 8 | 0x0a;
        if (scan == 0x0e)
            return scan << 8 | 0x7f;
        return 0;
    }
    switch (scan) {
    case 0x01: return 0x011b;
    case 0x0e: return 0x0e08;
    case 0x0f: return (mod & SDL_KMOD_SHIFT) ? 0x0f00 : 0x0f09;
    case 0x1c: return 0x1c0d;
    }
    k = SDL_GetKeyFromScancode(sc, mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS), false);
    if (k >= 32 && k < 127)
        return scan << 8 | (int)k;
    return scan << 8;
}

static void push_key(int word)
{
    if (word && key_count < 15) {
        keys[(key_head + key_count) % 15] = (u16)word;
        key_count++;
    }
}

/* video.c passes on the events that are ours. */
void port_input_event(const SDL_Event *e)
{
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:            /* repeats too, as the BIOS's */
        push_key(bios_key(e->key.scancode, e->key.mod));
        break;
    case SDL_EVENT_MOUSE_MOTION:
        mouse_wx = e->motion.x;
        mouse_wy = e->motion.y;
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        int bit = e->button.button == SDL_BUTTON_LEFT ? 1
                : e->button.button == SDL_BUTTON_RIGHT ? 2
                : e->button.button == SDL_BUTTON_MIDDLE ? 4 : 0;

        mouse_wx = e->button.x;
        mouse_wy = e->button.y;
        if (e->button.down) {
            mouse_held |= bit;
            mouse_pressed |= bit;
        } else
            mouse_held &= ~bit;
        break;
    }
    }
}

/* lowlevel.asm: int key_waiting(): is a key waiting? */
int key_waiting(void)
{
    port_pump_events();
    SDL_Delay(1);       /* the game polls in tight loops */
    return key_count != 0;
}

/* _bios_keybrd(_KEYBRD_READ): the next key, waiting for one */
unsigned plat_read_key(void)
{
    u16 k;

    while (key_count == 0) {
        port_pump_events();
        SDL_Delay(1);
    }
    k = keys[key_head];
    key_head = (key_head + 1) % 15;
    key_count--;
    return k;
}

/* _bios_keybrd(_KEYBRD_SHIFTSTATUS): bit 0 right shift, 1 left shift,
 * 2 Ctrl, 3 Alt, 4 Scroll Lock, 5 Num Lock, 6 Caps Lock */
unsigned plat_shift_state(void)
{
    SDL_Keymod m = SDL_GetModState();
    unsigned s = 0;

    if (m & SDL_KMOD_RSHIFT) s |= 0x01;
    if (m & SDL_KMOD_LSHIFT) s |= 0x02;
    if (m & SDL_KMOD_CTRL)   s |= 0x04;
    if (m & SDL_KMOD_ALT)    s |= 0x08;
    if (m & SDL_KMOD_SCROLL) s |= 0x10;
    if (m & SDL_KMOD_NUM)    s |= 0x20;
    if (m & SDL_KMOD_CAPS)   s |= 0x40;
    return s;
}

/* lowlevel.asm: mouse_init(int no_mouse): returns 1 if the mouse is used */
int mouse_init(int no_mouse)
{
    mouse_on = !no_mouse;
    if (mouse_on)
        SDL_HideCursor();
    return mouse_on;
}

/* lowlevel.asm: poll_mouse(): set mouse_buttons, mouse_x and mouse_y */
void poll_mouse(void)
{
    int x, y;

    if (!mouse_on) {
        mouse_buttons = 0;
        mouse_x = mouse_y = 0;
        return;
    }
    port_pump_events();
    port_window_to_screen(mouse_wx, mouse_wy, &x, &y);
    mouse_x = (i16)(x < 0 ? 0 : x > 319 ? 319 : x);
    mouse_y = (i16)(y < 0 ? 0 : y > 199 ? 199 : y);
    mouse_buttons = (unsigned char)(mouse_held | mouse_pressed);
    mouse_pressed = 0;
}
