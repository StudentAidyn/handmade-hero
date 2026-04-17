#pragma once
#include "constants.h"

struct game_offscreen_buffer
{
	void *Memory;
	int Width;
	int Height;
	int Pitch;
};

struct game_sound_output_buffer {
	int SamplesPerSecond;
	int SampleCount;
	INT16 *Samples;
};

// FOUR THINGS - Time, controlle/Keyboard Input, Bitmap buffer to use, sound buffer to use
internal void GameUpdateAndRender(game_offscreen_buffer *Buffer,
									game_sound_output_buffer *SoundBuffer);
