#include "nemu.h"
#include "device/audio.h"
#include "device/i8259_pic.h"
#include "memory/memory.h"
#include "cpu/reg.h"

#ifdef HAS_DEVICE_AUDIO
#include <stdatomic.h>

/* The SDL callback only consumes host buffers. Guest memory and the PIC
 * belong to the CPU thread, so neither is touched while SDL mixes audio. */
#define MAX_CHUNK_SIZE (1024 * 1024)
static uint8_t chunks[2][MAX_CHUNK_SIZE];
static size_t lengths[2], offset;
static unsigned playing;
static atomic_bool refill;
static bool active, opened;

static void fill_audio(void *unused, Uint8 *stream, int len)
{
	memset(stream, 0, len);
	while (len > 0) {
		if (offset == lengths[playing]) {
			if (!lengths[playing ^ 1]) return;
			lengths[playing] = 0;
			playing ^= 1;
			offset = 0;
			atomic_store(&refill, true);
		}
		size_t count = lengths[playing] - offset;
		if (count > (size_t)len) count = len;
		memcpy(stream, chunks[playing] + offset, count);
		stream += count;
		offset += count;
		len -= count;
	}
}

void do_audio(void)
{
	if (active && atomic_load(&refill) && atomic_exchange(&refill, false))
		i8259_raise_intr(AUDIO_IRQ);
}

make_pio_handler(audio_io_handler)
{
	if (!is_write || !opened) return;
	uint32_t value = read_io_port(port, 4);
	if (port == AUDIO_CTL) {
		assert(value <= 1);
		if (!value && !active) atomic_store(&refill, true);
		active = !value;
		SDL_PauseAudio(value);
	} else if (port == AUDIO_DATA) {
		uint32_t size = vaddr_read(value, SREG_DS, 4);
		assert(size <= MAX_CHUNK_SIZE);
		// Only publish the new chunk after all its bytes have been copied.
		SDL_LockAudio();
		unsigned slot = playing ^ 1;
		assert(!lengths[slot]);
		SDL_UnlockAudio();
		for (uint32_t i = 0; i < size; i++)
			chunks[slot][i] = vaddr_read(value + 4 + i, SREG_DS, 1);
		SDL_LockAudio();
		lengths[slot] = size;
		SDL_UnlockAudio();
	}
}

void audio_start(void)
{
	SDL_AudioSpec spec = {
		.freq = 16000, .format = AUDIO_S16SYS, .channels = 1,
		.samples = 1024, .callback = fill_audio
	};
	opened = SDL_OpenAudio(&spec, NULL) == 0;
	if (!opened) fprintf(stderr, "Audio disabled: %s\n", SDL_GetError());
}

void audio_stop(void)
{
	if (opened) SDL_CloseAudio();
	opened = active = false;
}
#endif
