#ifndef SHIM_TERMIOS_H
#define SHIM_TERMIOS_H
typedef unsigned tcflag_t; typedef unsigned char cc_t;
struct termios { tcflag_t c_iflag, c_oflag, c_cflag, c_lflag; cc_t c_cc[32]; };
#define ICANON 2
#define ECHO 8
#define ISIG 1
#define VMIN 6
#define VTIME 5
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2
static inline int tcgetattr(int f, struct termios *t) { (void)f; (void)t; return -1; }
static inline int tcsetattr(int f, int a, const struct termios *t) { (void)f; (void)a; (void)t; return -1; }

static inline int tcgetpgrp(int f) { (void)f; return -1; }
static inline int getpgrp(void) { return 1; }
#endif
