#include "GekGo.h"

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
GameUpdateAndRender(game_offscreen_buffer* Buffer) {
	int XOffset = 0;
	int YOffset = 0;
	RenderWeirdGradient(Buffer, XOffset, YOffset);
};
