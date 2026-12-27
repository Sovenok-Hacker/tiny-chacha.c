#define _POSIX_C_SOURCE 199309L

#include "../chacha20.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>

// The benchmark encryption key
static const uint8_t KEY_BYTES[] = {
	0x74, 0x68, 0x65, 0x71, 0x75, 0x69, 0x63, 0x6b,
	0x62, 0x72, 0x6f, 0x77, 0x6e, 0x66, 0x6f, 0x78,
	0x6a, 0x75, 0x6d, 0x70, 0x73, 0x6f, 0x76, 0x65,
	0x72, 0x74, 0x68, 0x65, 0x6c, 0x61, 0x7a, 0x79
};
// The benchmark encryption nonce
static const uint8_t NONCE_BYTES[] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
// Number of QWORDS to read & encrypt at once (must be divisible by 8)
#define BATCH 10000000

static double now_sec() {
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void format_size(double bytes, char *out, size_t out_size) {
	static const char *units[] = { "B", "KiB", "MiB", "GiB", "TiB" };
	int idx = 0;
	while (bytes >= 1024.0 && idx < 4) {
		bytes /= 1024.0;
		idx++;
	}
	snprintf(out, out_size, "%.2f %s", bytes, units[idx]);
}

static void print_bar(double ratio, int width) {
	int filled = (int)(ratio * width);
	putchar('[');
	for (int i = 0; i < width; i++) {
		putchar(i < filled ? '#' : '-');
	}
	putchar(']');
}

int main(int argc, char **argv) {
	if (argc != 2 && argc != 3) {
		printf("Usage: %s [INPUT FILE] (OUTPUT FILE)\n", argv[0]);
		return 1;
	}

	FILE *inf = fopen(argv[1], "rb");
	if (inf == NULL) {
		printf("Input file open error\n");
		return 1;
	}

	fseek(inf, 0, SEEK_END);
	unsigned long long file_size = ftell(inf);
	rewind(inf);

	FILE *of = NULL;
	if (argc == 3) {
		of = fopen(argv[2], "wb");
		if (of == NULL) {
			printf("Output file open error\n");
			return 1;
		}
	}

	printf("\033[?25l"); // Hide cursor during progress bar
	double bench_start = now_sec();

	uint8_t *buf = malloc(BATCH * 8);
	uint32_t counter = 0;
	unsigned long long total_bytes = 0;
	size_t n;
	char done_str[32], total_str[32], speed_str[32];

	format_size((double)file_size, total_str, sizeof(total_str));

	while ((n = fread(buf, 1, BATCH * 8, inf)) > 0) {
		double start = now_sec();

		chacha20_cipher(
			KEY_BYTES,
			NONCE_BYTES,
			counter,
			buf,
			n
		);
		if (of) {
			fwrite(buf, 1, n, of);
		}
		counter += n / 64;
		total_bytes += n;

		double speed = (double)n / (now_sec() - start);
		double ratio = file_size > 0 ? (double)total_bytes / file_size : 1.0;
		format_size((double)total_bytes, done_str, sizeof(done_str));
		format_size(speed, speed_str, sizeof(speed_str));

		printf("\033[2K\r");
		print_bar(ratio, 24);
		printf(" %5.1f%% | %s / %s | %s/s", ratio * 100.0, done_str, total_str, speed_str);
		fflush(stdout);
	}

	double total_time = now_sec() - bench_start;
	format_size((double)total_bytes, total_str, sizeof(total_str));
	format_size((double)total_bytes / total_time, speed_str, sizeof(speed_str));

	printf("\033[2K\rDone: %s in %.3f s (avg %s/s)\n\033[?25h",
		   total_str, total_time, speed_str);

	free(buf);
	if (of) fclose(of);
	fclose(inf);
}
