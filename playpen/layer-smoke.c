/* layer-smoke: a tiny top-anchored panel for the headless layer-shell
 * check. It also serves as the smallest example of atom_layer_add. */
#include <atom/atom.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool quit_timer(void *data)
{
	(void)data;
	atom_quit(0);
	return false;
}

static void on_close(atom_widget *w, void *data)
{
	(void)w;
	(void)data;
	atom_quit(0);
}

int main(int argc, char **argv)
{
	long exit_after = 1000;
	uint32_t output = 0;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--help") == 0) {
			printf("usage: layer-smoke [--output ID] "
				"[--exit-after MS]\n");
			return 0;
		} else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
			output = (uint32_t)strtoul(argv[++i], NULL, 10);
		} else if (strcmp(argv[i], "--exit-after") == 0 && i + 1 < argc) {
			exit_after = strtol(argv[++i], NULL, 10);
		} else {
			fprintf(stderr, "layer-smoke: unknown argument '%s'\n",
				argv[i]);
			return 2;
		}
	}
	if (atom_init() != 0) {
		fprintf(stderr, "layer-smoke: %s\n", atom_error());
		return 1;
	}
	atom_widget *win = atom_layer_add("org.tamlinux.layer-smoke", output,
		ATOM_LAYER_TOP, ATOM_ANCHOR_TOP, 360, 36);
	if (win == NULL) {
		fprintf(stderr, "layer-smoke: %s\n", atom_error());
		return 1;
	}
	atom_layer_exclusive_zone_set(win, 32);
	char text[80];
	snprintf(text, sizeof(text), "tam-atom %s: layer", atom_version());
	atom_label_add(win, text);
	atom_on(win, ATOM_CLOSE, on_close, NULL);
	if (exit_after >= 0)
		atom_loop_timer(atom_main_loop(), (uint64_t)exit_after,
			quit_timer, NULL);
	int code = atom_run();
	atom_shutdown();
	return code;
}
