#include "GekGo.h"

internal void
GameOutputSound(game_sound_output_buffer *SoundBuffer) {
	
	local_persist REAL32 tSine;
	INT16 ToneVolume = 3000;
	int ToneHz = 256;
	int WavePeriod = SoundBuffer->SamplesPerSecond / ToneHz;

	INT16* SampleOut = SoundBuffer->Samples;
	for (int SampleIndex = 0; 
		SampleIndex < SoundBuffer->SampleCount; 
		SampleIndex++) {
	
		REAL32 SinValue = sinf(tSine);
		INT16 SampleValue = (INT16)(SinValue * ToneVolume);
	
		*SampleOut++ = SampleValue;
		*SampleOut++ = SampleValue;
	
		tSine += 2.0f * Pi32 * 1.0f / (REAL32)WavePeriod;
	}
}
internal void
RenderWeirdGradient(game_offscreen_buffer* Buffer, int XOffset, int YOffset) {

	UINT8* Row = (UINT8*)Buffer->Memory;

	for (int Y = 0; Y < Buffer->Height; Y++) {

		UINT32* Pixel = (UINT32*)Row;

		for (int X = 0; X < Buffer->Width; X++) {
			UINT8 Blue = (X + XOffset);
			UINT8 Green = (Y + YOffset);

			*Pixel++ = ((Green << 8) | (Blue << 8));
		}

		Row += Buffer->Pitch;
	}

};

internal void
GameUpdateAndRender(game_offscreen_buffer* Buffer, game_sound_output_buffer *SoundBuffer) {
	GameOutputSound(SoundBuffer);
	RenderWeirdGradient(Buffer, 0, 0);
};
