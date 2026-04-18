#include <u.h>
#include <libc.h>
#include <draw.h>
#include <event.h>

Font		*mediumfont;
Image 	*back;
int 		left_s;
int		xoff = 0, yoff = 0;

void
redraw(Image *screen)
{
	Rectangle r;
	Point c;
	char buf[16];

	r = screen->r;
	c = addpt(r.min, Pt(xoff, yoff));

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
	fprint(2, "usage: stats [-F font] [-P period_in_minutes] [-O x_offset,y_offset\n" );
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
	int i, t, len;
	int period = 30 * 60;
	char *s, *p;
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
	case 'O':
		s = ARGF();
		if(s == nil)
			usage();
		p = strchr(s, ',');
		if (p == nil)
			usage();
		*p = 0;
		xoff = atoi(s);
		yoff = atoi(p+1);
		if(xoff < 0 || yoff < 0)
			usage();
		break;
	default:
		usage();
	}ARGEND

	// Join the rest arguments with space
	if (argc > 0) {
		len = 0;
		for (i = 0; i < argc; i++)
			len += strlen(argv[i]) + 1;
		p = malloc(len);
		if (p == nil)
			sysfatal("allocate %d memory failed", len);
		cmd = p;

		for (i = 0; i < argc; i++) {
			len = strlen(argv[i]);
			memcpy(p, argv[i], len);
			p += len;
			*p++ = (i == argc - 1) ? 0 : ' ';
		}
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
