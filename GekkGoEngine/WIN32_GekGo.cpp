

#include <windows.h>
#include <stdint.h>
#include <xinput.h>
#include <dsound.h>
#include <math.h>

#include "GekGo.h"
#include "GekGo.cpp"

struct offscreen_buffer
{
	BITMAPINFO Info;
	void* Memory;
	int Width;
	int Height;
	int Pitch;
	int BytesPerPixel;
};

struct window_dimension {
	int Width;
	int Height;
};


// TODO(Aidyn): Global for now
global_variable bool Running;
global_variable offscreen_buffer GlobalBuffer;
global_variable LPDIRECTSOUNDBUFFER GlobalSecondaryBuffer;


#define X_INPUT_GET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_STATE* pState)
typedef X_INPUT_GET_STATE(x_input_get_state);
X_INPUT_GET_STATE(XInputGetStateStub) {
	return(ERROR_DEVICE_NOT_CONNECTED);
}
global_variable x_input_get_state* XInputGetState_ = XInputGetStateStub;
#define XInputGetState XInputGetState_

#define X_INPUT_SET_STATE(name) DWORD WINAPI name(DWORD dwUserIndex, XINPUT_VIBRATION *pVribration)
typedef X_INPUT_SET_STATE(x_input_set_state);
X_INPUT_SET_STATE(XInputSetStateStub) {
	return(ERROR_DEVICE_NOT_CONNECTED);
}
global_variable x_input_set_state* XInputSetState_ = XInputSetStateStub;
#define XInputSetState XInputSetState_


#define DIRECT_SOUND_CREATE(name) HRESULT WINAPI name(LPCGUID pcGuidDevice, LPDIRECTSOUND* ppDS, LPUNKNOWN pUnkOuter)
typedef DIRECT_SOUND_CREATE(direct_sound_create);

internal void
Win32LoadXInput(void) {

	HMODULE XInputLibrary = LoadLibrary(L"xInput1_4.dll");

	if (!XInputLibrary) {
		XInputLibrary = LoadLibrary(L"xinput1_3.dll");
	}

	if (XInputLibrary) {
		XInputGetState = (x_input_get_state*)GetProcAddress(XInputLibrary, "XInputGetState");
		XInputSetState = (x_input_set_state*)GetProcAddress(XInputLibrary, "XInputSetState");
	}
}


internal void
InitSound(HWND Window, INT32 SamplesPerSecond, INT32 BufferSize) {

	HMODULE DSoundLibrary = LoadLibrary(L"dsound.dll");

	if (DSoundLibrary) {

		direct_sound_create* DirectSoundCreate = (direct_sound_create*)GetProcAddress(DSoundLibrary, "DirectSoundCreate");

		LPDIRECTSOUND DirectSound;

		if (DirectSoundCreate && SUCCEEDED(DirectSoundCreate(0, &DirectSound, 0))) {

			WAVEFORMATEX WaveFormat = {};
			WaveFormat.wFormatTag = WAVE_FORMAT_PCM;
			WaveFormat.nChannels = 2;
			WaveFormat.nSamplesPerSec = SamplesPerSecond;
			WaveFormat.wBitsPerSample = 16;
			WaveFormat.nBlockAlign = (WaveFormat.nChannels * WaveFormat.wBitsPerSample) / 8;
			WaveFormat.nAvgBytesPerSec = WaveFormat.nSamplesPerSec * WaveFormat.nBlockAlign;
			WaveFormat.cbSize = 0;

			if (SUCCEEDED(DirectSound->SetCooperativeLevel(Window, DSSCL_PRIORITY))) {

				DSBUFFERDESC BufferDescription = {};
				BufferDescription.dwSize = sizeof(BufferDescription);
				BufferDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;

				LPDIRECTSOUNDBUFFER PrimaryBuffer;

				if (SUCCEEDED(DirectSound->CreateSoundBuffer(&BufferDescription, &PrimaryBuffer, 0))) {


					if (SUCCEEDED(PrimaryBuffer->SetFormat(&WaveFormat))) {

						// NOTE(Aidyn): Finally set format
					}
					else {

					}

				}
				else {

				}

			}
			else {
				// TODO(Aidyn): Diagnostic
			}

			DSBUFFERDESC BufferDescription = {};
			BufferDescription.dwSize = sizeof(BufferDescription);
			BufferDescription.dwFlags = 0;
			BufferDescription.dwBufferBytes = BufferSize;
			BufferDescription.lpwfxFormat = &WaveFormat;

			LPDIRECTSOUNDBUFFER SecondaryBuffer;

			HRESULT Error = DirectSound->CreateSoundBuffer(&BufferDescription, &GlobalSecondaryBuffer, 0);

			if (SUCCEEDED(Error)) {

			}

		}
		else {
			// TODO(Aidyn): Add diagnostic
		}



	}

}


window_dimension
GetWindowDimension(HWND window) {

	window_dimension dimensions;

	RECT ClientRect;
	GetClientRect(window, &ClientRect);

	dimensions.Width = ClientRect.right - ClientRect.left;
	dimensions.Height = ClientRect.bottom - ClientRect.top;

	return dimensions;
}





internal void
ResizeDIBSection(offscreen_buffer* Buffer, int Width, int Height) {

	if (Buffer->Memory) {
		VirtualFree(Buffer->Memory, 0, MEM_RELEASE);
	}

	Buffer->Width = Width;
	Buffer->Height = Height;
	Buffer->BytesPerPixel = 4;

	Buffer->Info.bmiHeader.biSize = sizeof(Buffer->Info.bmiHeader);
	Buffer->Info.bmiHeader.biWidth = Buffer->Width;
	Buffer->Info.bmiHeader.biHeight = -Buffer->Height;
	Buffer->Info.bmiHeader.biPlanes = 1;
	Buffer->Info.bmiHeader.biBitCount = 32;
	Buffer->Info.bmiHeader.biCompression = BI_RGB;

	int BitmapMemorySize = (Buffer->Width * Buffer->Height) * Buffer->BytesPerPixel;
	Buffer->Memory = VirtualAlloc(0, BitmapMemorySize, MEM_COMMIT, PAGE_READWRITE);

	Buffer->Pitch = Width * Buffer->BytesPerPixel;

}

internal void
DisplayBufferToWindow(HDC DeviceContext,
	int WindowWidth, int WindowHeight,
	offscreen_buffer Buffer,
	int X, int Y, int Width, int Height) {

	StretchDIBits(DeviceContext,
		0, 0, WindowWidth, WindowHeight,
		0, 0, Buffer.Width, Buffer.Height,
		Buffer.Memory,
		&Buffer.Info,
		DIB_RGB_COLORS, SRCCOPY);

}


// NOTE(Aidyn): Call Handler
LRESULT  CALLBACK
MainWindowCallback(HWND Window, UINT Message, WPARAM WParam, LPARAM LParam) {

	LRESULT result = 0;

	switch (Message) {

	case WM_CLOSE:
	{
		Running = false;
	} break;

	case WM_ACTIVATEAPP:
	{
		OutputDebugStringA("WM_ACTIVATEAPP\n");
	} break;

	case WM_DESTROY:
	{
		Running = false;
		OutputDebugStringA("WM_DESTROY\n");
	} break;

	case WM_SYSKEYDOWN:
	case WM_SYSKEYUP:
	case WM_KEYDOWN:
	case WM_KEYUP:
	{
		UINT32 VKCode = WParam;
		bool WasDown = ((LParam & (1 << 30)) != 0);
		bool IsDown = ((LParam & (1 << 31)) == 0);

		if (WasDown != IsDown) {

			if (VKCode == 'W') {

			}
			else if (VKCode == 'A') {

			}
			else if (VKCode == 'S') {

			}
			else if (VKCode == 'D') {

			}
			else if (VKCode == 'Q') {

			}
			else if (VKCode == 'E') {

			}
			else if (VKCode == VK_UP) {

			}
			else if (VKCode == VK_DOWN) {

			}
			else if (VKCode == VK_LEFT) {

			}
			else if (VKCode == VK_RIGHT) {

			}
			else if (VKCode == VK_ESCAPE) {

			}
			else if (VKCode == VK_SPACE) {

			}
		}

		bool AltKeyWasDown = ((LParam & (1 << 29)) != 0);
		if ((VKCode == VK_F4) && AltKeyWasDown) {
			Running = false;
		}

	} break;

	case WM_PAINT:
	{
		PAINTSTRUCT Paint;
		HDC DeviceContext = BeginPaint(Window, &Paint);

		int X = Paint.rcPaint.left;
		int Y = Paint.rcPaint.top;

		int Width = Paint.rcPaint.right - Paint.rcPaint.left;
		int Height = Paint.rcPaint.bottom - Paint.rcPaint.top;

		window_dimension dimensions = GetWindowDimension(Window);

		DisplayBufferToWindow(DeviceContext, dimensions.Width, dimensions.Height, GlobalBuffer, X, Y, Width, Height);

		EndPaint(Window, &Paint);
	}break;

	default:
	{
		OutputDebugStringA("UNDEFINED\n");
		result = DefWindowProc(Window, Message, WParam, LParam);
	}break;

	return(result);

	}
}



struct win32_sound_output {
	int SamplesPerSecond;
	int ToneHz;
	INT16 ToneVolume;
	UINT32 RunningSampleIndex;
	int WavePeriod;
	int BytesPerSample;
	int SecondaryBufferSize;
	float tSine;
	int LatencySampleCount;
};

internal void
Win32ClearBuffer(win32_sound_output* SoundOutput)
{
	VOID* Region1;
	DWORD Region1Size;
	VOID* Region2;
	DWORD Region2Size;

	if (SUCCEEDED(GlobalSecondaryBuffer->Lock(
		0, SoundOutput->SecondaryBufferSize,
		&Region1, &Region1Size,
		&Region2, &Region2Size,
		0))) {
		
		UINT8* DestSample = (UINT8*)Region1;
		for (DWORD ByteIndex = 0; ByteIndex < Region1Size; ByteIndex++) {

			*DestSample++ = 0;
		}

		DestSample = (UINT8*)Region2;
		for (DWORD ByteIndex = 0; ByteIndex < Region2Size; ByteIndex++) {

			*DestSample++ = 0;
		}

		GlobalSecondaryBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
	}
}

internal void
Win32FillSoundBuffer(win32_sound_output* SoundOutput, DWORD ByteToLock, DWORD BytesToWrite,
					game_sound_output_buffer *SoundBuffer) 
{
	VOID* Region1;
	DWORD Region1Size;
	VOID* Region2;
	DWORD Region2Size;

	if (SUCCEEDED(GlobalSecondaryBuffer->Lock(
		ByteToLock,
		BytesToWrite,
		&Region1, &Region1Size,
		&Region2, &Region2Size,
		0))) {

		DWORD Region1SampleCount = Region1Size / SoundOutput->BytesPerSample;
		INT16* DestSample = (INT16*)Region1;
		INT16* SoundSample = SoundBuffer->Samples;
		for (DWORD SampleIndex = 0; SampleIndex < Region1SampleCount; SampleIndex++) {

			*DestSample++ = *SoundSample++;
			*DestSample++ = *SoundSample++;
			SoundOutput->RunningSampleIndex++;
		}

		DWORD Region2SampleCount = Region2Size / SoundOutput->BytesPerSample;
		DestSample = (INT16*)Region2;
		for (DWORD SampleIndex = 0; SampleIndex < Region2SampleCount; SampleIndex++) {

			*DestSample++ = *SoundSample++;
			*DestSample++ = *SoundSample++;
			SoundOutput->RunningSampleIndex++;
		}

		GlobalSecondaryBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
	}
	else {

	}
}

// NOTE(Aidyn): THIS IS MAIN <= THIS!!!
int main() {

	LARGE_INTEGER PerfCountFrequencyResult;
	QueryPerformanceFrequency(&PerfCountFrequencyResult);
	INT64 PerfCountFrequency = PerfCountFrequencyResult.QuadPart;


	HINSTANCE instance = GetModuleHandle(0);

	Win32LoadXInput();

	WNDCLASS windowClass = {};

	ResizeDIBSection(&GlobalBuffer, 1280, 720);

	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = MainWindowCallback;
	windowClass.hInstance = instance;
	// windowClass.hIcon;
	windowClass.lpszClassName = L"GekkoGoEngine";


	if (RegisterClass(&windowClass)) {
		HWND Window =
			CreateWindowEx(
				0,
				windowClass.lpszClassName,
				L"GekkoGo Engine",
				WS_OVERLAPPEDWINDOW | WS_VISIBLE,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				CW_USEDEFAULT,
				0,
				0,
				instance,
				0);

		if (Window) {

			HDC DeviceContext = GetDC(Window);


			// NOTE(Aidyn): This is for Visual Tests
			int XOffset = 0;
			int YOffset = 0;
			UINT8 OffsetMulti = 1;

			// NOTE(Aidyn): This is our Sound Controls
			win32_sound_output SoundOutput = {};

			SoundOutput.SamplesPerSecond = 48000;
			SoundOutput.ToneHz = 256;
			SoundOutput.ToneVolume = 1000;
			SoundOutput.RunningSampleIndex = 0;
			SoundOutput.WavePeriod = SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;
			SoundOutput.BytesPerSample = sizeof(UINT16) * 2;
			SoundOutput.SecondaryBufferSize = SoundOutput.SamplesPerSecond * SoundOutput.BytesPerSample;
			SoundOutput.LatencySampleCount = SoundOutput.SamplesPerSecond / 15;

			InitSound(Window, SoundOutput.SamplesPerSecond, SoundOutput.SecondaryBufferSize);
			Win32ClearBuffer(&SoundOutput);
			GlobalSecondaryBuffer->Play(0, 0, DSBPLAY_LOOPING);

			Running = true;
			INT16* Samples = (INT16*)VirtualAlloc(0, SoundOutput.SecondaryBufferSize,
				MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);

			LARGE_INTEGER LastCounter;
			QueryPerformanceCounter(&LastCounter);

			INT64 LastCycleCount = __rdtsc();

			// Start of Frame
			while (Running) {
				MSG Message;

				while (PeekMessage(&Message, 0, 0, 0, PM_REMOVE)) {

					if (Message.message == WM_QUIT) {
						Running = false;
					}

					TranslateMessage(&Message);
					DispatchMessage(&Message);

				}

				// TODO(Aidyn): Optimise controller 

				for (DWORD ControllerIndex = 0; ControllerIndex < XUSER_MAX_COUNT; ControllerIndex++) {
					XINPUT_STATE ControllerState;


					if (XInputGetState(ControllerIndex, &ControllerState) == ERROR_SUCCESS) {
						// NOTE(Aidyn): Controller is plugged in

						XINPUT_GAMEPAD* Pad = &ControllerState.Gamepad;

						// DPAD CONTROLS
						bool Up = (Pad->wButtons & XINPUT_GAMEPAD_DPAD_UP);
						bool Down = (Pad->wButtons & XINPUT_GAMEPAD_DPAD_DOWN);
						bool Left = (Pad->wButtons & XINPUT_GAMEPAD_DPAD_LEFT);
						bool Right = (Pad->wButtons & XINPUT_GAMEPAD_DPAD_RIGHT);

						// MENU COTNROLS
						bool Start = (Pad->wButtons & XINPUT_GAMEPAD_START);
						bool Back = (Pad->wButtons & XINPUT_GAMEPAD_BACK);

						// SHOULDER INPUT
						bool LeftShoulder = (Pad->wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER);
						bool RightShoulder = (Pad->wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER);

						// BUTTON INPUT
						bool AButton = (Pad->wButtons & XINPUT_GAMEPAD_A);
						bool BButton = (Pad->wButtons & XINPUT_GAMEPAD_B);
						bool XButton = (Pad->wButtons & XINPUT_GAMEPAD_X);
						bool YButton = (Pad->wButtons & XINPUT_GAMEPAD_Y);

						INT16 StickX = Pad->sThumbLX;
						INT16 StickY = Pad->sThumbLY;

						SoundOutput.ToneHz = 512 + (int)(256.0f * ((float)StickY / 32000.0f));
						SoundOutput.WavePeriod = SoundOutput.SamplesPerSecond / SoundOutput.ToneHz;


						int vibrationTotal;


						if (RightShoulder) {
							OffsetMulti = 4;
							vibrationTotal = 10000;

						}
						if (LeftShoulder) {
							OffsetMulti = -4;
							vibrationTotal = 10000;
						}
						if (!LeftShoulder && !RightShoulder) {
							OffsetMulti = 0;
							vibrationTotal = 0;
						}
						XINPUT_VIBRATION vibration;
						vibration.wLeftMotorSpeed = vibrationTotal;
						vibration.wRightMotorSpeed = vibrationTotal;
						XInputSetState_(ControllerIndex, &vibration);

						XOffset += 1 * OffsetMulti;
						YOffset += 1 * OffsetMulti;
					}
					else {
						// NOTE(Aidyn): Controller is not plugged in
					}
				}

				DWORD ByteToLock;
				DWORD TargetCursor;
				DWORD BytesToWrite;
				DWORD PlayCursor;
				DWORD WriteCursor;
				bool SoundIsValid = false;
				if (SUCCEEDED(GlobalSecondaryBuffer->GetCurrentPosition(&PlayCursor, &WriteCursor))) {

					ByteToLock = (SoundOutput.RunningSampleIndex * SoundOutput.BytesPerSample) % SoundOutput.SecondaryBufferSize;
					TargetCursor =
						((PlayCursor +
							(SoundOutput.LatencySampleCount * SoundOutput.BytesPerSample)) %
							SoundOutput.SecondaryBufferSize);

					if (ByteToLock > PlayCursor) {
						BytesToWrite = SoundOutput.SecondaryBufferSize - ByteToLock;
						BytesToWrite += PlayCursor;
					}
					else {
						BytesToWrite = PlayCursor - ByteToLock;
					}

					SoundIsValid = true;
				}


				game_sound_output_buffer SoundBuffer = {};
				SoundBuffer.SamplesPerSecond = SoundOutput.SamplesPerSecond;
				SoundBuffer.SampleCount = BytesToWrite / SoundOutput.BytesPerSample;
				SoundBuffer.Samples = Samples;

				game_offscreen_buffer ScreenBuffer = {};
				ScreenBuffer.Memory = GlobalBuffer.Memory;
				ScreenBuffer.Width = GlobalBuffer.Width;
				ScreenBuffer.Height = GlobalBuffer.Height;
				ScreenBuffer.Pitch = GlobalBuffer.Pitch;
				GameUpdateAndRender(&ScreenBuffer, &SoundBuffer);

				
				if (SoundIsValid) {
					Win32FillSoundBuffer(&SoundOutput, ByteToLock, BytesToWrite, &SoundBuffer);
				}


				// NOTE(Aidyn): This is where the Rendering occurs
				window_dimension dimension = GetWindowDimension(Window);
				DisplayBufferToWindow(DeviceContext, dimension.Width, dimension.Height, GlobalBuffer,
					0, 0, dimension.Width, dimension.Height);



				INT64 EndCycleCount = __rdtsc();

				LARGE_INTEGER EndCounter;
				QueryPerformanceCounter(&EndCounter);

				INT64 CyclesElapsed = EndCycleCount - LastCycleCount;
				INT64 CounterElapsed = EndCounter.QuadPart - LastCounter.QuadPart;
				INT32 MSPerFrame = (INT32)((1000 * CounterElapsed) / PerfCountFrequency);
				INT32 FPS = PerfCountFrequency / CounterElapsed;
				// NOTE(Aidyn): this shows cycles in the millions per frame (Mega Cycles P/Frame)
				INT32 MCPF = (INT32)(CyclesElapsed / (1000 * 1000));
#if 0
				char Buffer[256];
				wsprintfA(Buffer, "%dms/f, %df/s, %dmc/f\n", MSPerFrame, FPS, MCPF);
				OutputDebugStringA(Buffer);
#endif
				LastCounter = EndCounter;
				LastCycleCount = EndCycleCount;
			}


			ReleaseDC(Window, DeviceContext);

		}
		else {
			// TODO(Aidyn): Logging
		}
	}
	else {
		// TODO(Aidyn): Logging
	}

	return 0;
}
