#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Font		*mediumfont;
Image 	*back;
int 		left_s;

void
redraw(Image *screen)
{
	Rectangle r;
	Point c;
	char buf[16];

	r = screen->r;
	c = divpt(addpt(r.min, r.max), 2);

	draw(screen, screen->r, back, nil, ZP);

	sprint(buf, "%02d:%02d", left_s / 60, left_s % 60);
	string(screen, c, display->black, ZP, mediumfont, buf);

	flushimage(display, 1);
}

void
eresized(int new)
{
	if(new && getwindow(display, Refnone) < 0)
		fprint(2,"can't reattach to window");
	redraw(screen);
}

void
usage(void)
{
	fprint(2, "usage: stats [-F font] [-P period_in_minutes]\n" );
	exit(1);
}

void
main(int argc, char **argv)
{
	char	*fontname = nil;
	Event e;
	Mouse m;
	Menu menu;
	char *mstr[] = {"exit", 0};
	int key, timer;
	int i, t;
	int period = 30 * 60;
	char *s;
	int pause = 0;
	char *cmd = nil;

	ARGBEGIN{
	case 'F':
		fontname = EARGF(usage());
		break;
	case 'P':
		s = ARGF();
		if(s == nil)
			usage();
		i = atoi(s);
		if(i > 0)
			period = i * 60;
		break;
	default:
		usage();
	}ARGEND

	while (*argv) {
		cmd = realloc(cmd, strlen(*argv)+1+1);
		strcpy(cmd, *argv++);
	}

	if (initdraw(0, 0, "pomo") < 0)
		sysfatal("initdraw failed");
	back = allocimagemix(display, DPalebluegreen, DWhite);
	if(fontname)
		mediumfont = openfont(display, fontname);
	if(mediumfont == nil)
		mediumfont = font;

	left_s = period;
	redraw(screen);

	einit(Emouse);
	t = (1*1000);
	timer = etimer(0, t);

	menu.item = mstr;
	menu.lasthit = 0;
	for(;;) {
		key = event(&e);
		if(key == Emouse) {
			m = e.mouse;
			if(m.buttons & 4) {
				if(emenuhit(3, &m, &menu) == 0)
					exits(0);
			}
			if (m.buttons & 1)
				pause ^= 1;
		} else if(key == timer && !pause) {
			left_s--;
			if (left_s == 0) {
				if (cmd) {
					system(cmd);
				}
				left_s = period;
			}
			redraw(screen);
		}
	}
}
