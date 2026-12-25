#include <iostream>
#include <algorithm>
#include "../common/spn_utils.h"
#define MSF_GIF_IMPL
#include "spn_core.h"
#include "spn_canvas.h"
#include "spn_image.h"
#include "spn_rfont.h"


//#define SHOWFRAMESTATS
#define SINGLEMEMCOPY
#define USE_FILE_BASED_GIF_RECORDING




namespace spn
{
	SpinachCore::~SpinachCore()
	{
		Destroy();
	}

	void SpinachCore::SetTargetFramesPerSecond(int aFps)
	{
		int fps = std::clamp(aFps, 1, 1000);
		targetFramesPerSecond = fps;
		targetMillisPerFrame = 
			static_cast<unsigned int>(
			1000.0f / static_cast<float>(fps)
				);
	}


	bool SpinachCore::Init(unsigned int width, unsigned int height, const char* fontDir)
	{
		std::cout << "Esc:\tClose App\n";
		std::cout << "F12:\tTake Screenshot\n";
		std::cout << "F8:\tStart Screen recording\n";
		std::cout << "F10:\tStop Screen recording\n";
		std::cout << "F6:\tAbortScreen recording\n";

		SetTargetFramesPerSecond(DEFAULTFPS);
		strcpy(appName, " ");

		if (!SDL_Init(SDL_INIT_VIDEO))
		{
			std::cout << "Couldn't initialize SDL:" << SDL_GetError() << '\n';
			initializationResult = 1;
			return false;
		}

		if (!SDL_CreateWindowAndRenderer(
			"Spinach App",
			width,
			height,
			0,
			&window,
			&renderer))
		{
			std::cout << "Couldn't create window or renderer:" << SDL_GetError() << '\n';
			initializationResult = 2;
			return false;
		}

		if (!SDL_TextInputActive(window))
		{
			SDL_StartTextInput(window);
		}

		texture = SDL_CreateTexture(renderer,
			SDL_PIXELFORMAT_ARGB8888,
			SDL_TEXTUREACCESS_STREAMING,
			width,
			height);
		if (!texture)
		{
			std::cout << "Couldn't create streaming texture: " << SDL_GetError() << '\n';
			initializationResult = 3;
			return false;
		}
		std::string atlasName = fontDir;
		atlasName.append("TrueNoFontAtlas.ppm");
		std::string csvName = fontDir;
		csvName.append("TrueNoFontData.csv");

#ifdef  DISPLAY_SPINACH_LOGO
		std::string logoName = fontDir;
		logoName.append("logo.ppm");
		logoImage = new spn::Image();
		logoImage->CreateFromPpmRaw(logoName.c_str());
#endif

		font = new RFont(atlasName.c_str(), csvName.c_str());
		if (!font->IsInitSucceded()){
			initializationResult = 4;
			std::cout << "Couldn't create font from " << fontDir << '\n';
			return false;
		}
		canvas = new Canvas(width, height);
		canvas->SetFont(font);
		image = new Image();
		initializationResult = 0;
		return true;
	}

	void SpinachCore::SetUpdateAndRenderHandler(std::function<void(Canvas*)> aUpdateAndRenderHandler)
	{
		updateAndRenderHandler = aUpdateAndRenderHandler;
	}

	void SpinachCore::SetInputHandler(std::function<void(const SDL_Event* sdlEvent)> aInputHandler){
		inputHandler = aInputHandler;
	}

	void SpinachCore::MainLoop()
	{
		SDL_Event event;
		SDL_zero(event);
		Uint64 frameStartTime, frameProcTime = 0, waitTime = 0;
#ifdef SHOWFRAMESTATS
		Uint64 minFrameProcTime = 1000000;
		Uint64 maxFrameProcTime = 0;
#endif
		int height = canvas->GetHeight();
		int pitch = canvas->GetPitch();
		int bufferBytesLength = height * pitch;
		unsigned char* pixels = canvas->GetPixelBuffer();
		userWantsToQuit = false;
#ifdef  DISPLAY_SPINACH_LOGO
		bool canDisplayLogo = true;
		if (logoImage != nullptr && logoImage->GetCanvas() == nullptr) {
			canDisplayLogo = false;
		}
		int logoWaitFrames = targetFramesPerSecond * 5;
#endif
		while (!userWantsToQuit)
		{
			frameStartTime = SDL_GetTicks();
			canvas->SetLastFrameTime(static_cast<float>(frameProcTime + waitTime) / 1000.0f);
			while (SDL_PollEvent(&event))
			{
				switch (event.type){
				case SDL_EVENT_QUIT:
					userWantsToQuit = true;
#ifdef SHOWFRAMESTATS
					std::cout << "min: " << minFrameProcTime << "\tcur:" << frameProcTime << "\tmax:" << maxFrameProcTime << std::endl;
#endif
					break;
				case SDL_EVENT_KEY_DOWN:
#ifdef  DISPLAY_SPINACH_LOGO
					canDisplayLogo = false;
#endif
					switch (event.key.key)
					{
					case SDLK_ESCAPE:
						SetTargetFramesPerSecond(1000);
						LockFps(false);
						userWantsToQuit = true;
						break;
					case SDLK_F12:
						{
							char fileName[256];
							GetFilenameFromCurrentTime(fileName, "PIC_SECONDS", ".png");
							SaveScreenShot(fileName);
						}
						break;
#ifdef MSF_GIF_DEFINED
					case SDLK_F8:
						if (!isRecording) {
							//StartRecording();
#ifdef USE_FILE_BASED_GIF_RECORDING
							StartRecordingToFile();
#else
							StartRecording();
#endif
						}
						break;
					case SDLK_F10:
						if (isRecording) {
#ifdef USE_FILE_BASED_GIF_RECORDING
							StopRecordingToFile(true);
#else
							StopRecording(true);
#endif

						}
						break;
					case SDLK_F6:
						if (isRecording) {
#ifdef USE_FILE_BASED_GIF_RECORDING
							StopRecordingToFile(true);
#else
							StopRecording(true);
#endif
						}
						break;
#endif
					}
					[[fallthrough]];
				default:
					if (nullptr != inputHandler){
						inputHandler(&event);
					}
					break;
				}
			}
#ifdef  DISPLAY_SPINACH_LOGO
			if (nullptr != updateAndRenderHandler) {
				if (!canDisplayLogo) {
					updateAndRenderHandler(canvas);
				}
				else {
					float x = canvas->GetWidth() / 2 - logoImage->GetCanvas()->GetWidth() / 2;
					float y = canvas->GetHeight() / 2 - logoImage->GetCanvas()->GetHeight() / 2;
					canvas->Clear();
					canvas->DrawImage(logoImage, x, y);
					if (--logoWaitFrames <= 0) {
						canDisplayLogo = false;
					}
				}
			}
#else
			if (nullptr != updateAndRenderHandler) {
				updateAndRenderHandler(canvas);
			}
#endif

#ifdef MSF_GIF_DEFINED
			if (isRecording) {
				if (userWantsToQuit) {
					StopRecording(false);
				}
				else {
					ProcessRecording();
				}
			}
#endif
			unsigned char* destPixels;
			int destPitch;
			if (SDL_LockTexture(texture, NULL, (void**)&destPixels, &destPitch))
			{
#ifdef SINGLEMEMCOPY
				memcpy(destPixels, pixels, bufferBytesLength);
#else
				for (int y = 0; y < height; ++y) {
					memcpy(destPixels + y * destPitch, pixels + y * pitch, pitch);
				}
#endif
				SDL_UnlockTexture(texture);
			}
			SDL_RenderTexture(renderer, texture, NULL, NULL);
			SDL_RenderPresent(renderer);
			frameProcTime = (SDL_GetTicks() - frameStartTime);
#ifdef SHOWFRAMESTATS
			if (frameProcTime < minFrameProcTime){
				minFrameProcTime = frameProcTime;
			}
			else if (frameProcTime > maxFrameProcTime){
				maxFrameProcTime = frameProcTime;
			}
			std::cout << frameProcTime << "\n";
#endif
			
			if (lockFps && frameProcTime < targetMillisPerFrame) {
				waitTime = targetMillisPerFrame - frameProcTime;
				SDL_Delay(static_cast<Uint32>(waitTime));
			}
			else {
				waitTime = 0;
			}
			
		}
	}

#ifdef MSF_GIF_DEFINED
	void SpinachCore::StartRecording() {
		if (isRecording) {
			return;
		}
		msfGifState = {};
		msf_gif_bgra_flag = true;
		//msf_gif_alpha_threshold = 128;
		msf_gif_begin(&msfGifState, canvas->GetWidth(), canvas->GetHeight());
		std::cout << "Recording started...\n";
		isRecording = true;
		recordingPingPongMaxFrameCount = targetFramesPerSecond / 2;
		if (recordingPingPongMaxFrameCount == 0) {
			recordingPingPongMaxFrameCount = 1;
		}
		recordingPingPongFrame = recordingPingPongMaxFrameCount;
	}

	void SpinachCore::ProcessRecording() {
		//////////////////////////////////
		//for giving a flickering notification of recording
		if (recordingPingPongFrame == recordingPingPongMaxFrameCount) {
			SDL_SetWindowTitle(window, "Recording...");
		}
		else if (recordingPingPongFrame == 0) {
			SDL_SetWindowTitle(window, " ");
		}
		--recordingPingPongFrame;
		if (recordingPingPongFrame < -recordingPingPongMaxFrameCount) {
			recordingPingPongFrame = recordingPingPongMaxFrameCount;
		}
		//////////////////////////////////////////////
		//This portion of the code set the gif rendering speed and 
		//records the frame
		static const int framesCap = 25;
		float frameTime = canvas->GetLastFrameTime();
		if (frameTime < 0.0001) {
				recordingPingPongFrame = recordingPingPongMaxFrameCount;
		}
		else {
			recordingPingPongMaxFrameCount = std::min(
				static_cast<int>(1.0 / frameTime),
				framesCap
			);
		}
		msfGifCentiSecondsPerFrame = static_cast<int>(canvas->GetLastFrameTime() * 100.0f);
		msfGifCentiSecondsPerFrame = std::max(2, msfGifCentiSecondsPerFrame);
		msf_gif_frame(&msfGifState, canvas->GetPixelBuffer(),
			msfGifCentiSecondsPerFrame, msfGifQuality,
			canvas->GetWidth() * 4);
	}

	void SpinachCore::StopRecording(bool saveData) {
		if (!isRecording) {
			return;
		}

		MsfGifResult msfGifResult = msf_gif_end(&msfGifState);
		if (msfGifResult.data != NULL && saveData==true) {
			char fileName[256];
			GetFilenameFromCurrentTime(fileName, "REC_SECONDS", ".gif");
			FILE* fp = fopen(fileName, "wb");
			fwrite(msfGifResult.data, msfGifResult.dataSize, 1, fp);
			fclose(fp);
			std::cout << "Recording ended: session saved to " <<fileName << '\n';
		}
		else if (!saveData) {
			std::cout << "Recording aborted." << '\n';
		}
		msf_gif_free(msfGifResult);
		isRecording = false;
		SDL_SetWindowTitle(window, appName);
	}
	////
	void SpinachCore::StartRecordingToFile() {
		if (isRecording) {
			return;
		}
		char fileName[256];
		GetFilenameFromCurrentTime(fileName, "REC_SECONDS", ".gif");
		fpGif = fopen(fileName, "wb");
		msfGifState = {};
		msf_gif_bgra_flag = true;
		//msf_gif_alpha_threshold = 128;
		msf_gif_begin_to_file(&msfGifState, 
			canvas->GetWidth(), 
			canvas->GetHeight(), 
			(MsfGifFileWriteFunc)fwrite, fpGif);
		std::cout << "Recording started to file " <<fileName << '\n';
		isRecording = true;
		recordingPingPongMaxFrameCount = targetFramesPerSecond / 2;
		if (recordingPingPongMaxFrameCount == 0) {
			recordingPingPongMaxFrameCount = 1;
		}
		recordingPingPongFrame = recordingPingPongMaxFrameCount;
	}

	void SpinachCore::ProcessRecordingToFile() {
		//////////////////////////////////
		//for giving a flickering notification of recording
		if (recordingPingPongFrame == recordingPingPongMaxFrameCount) {
			SDL_SetWindowTitle(window, "Recording...");
		}
		else if (recordingPingPongFrame == 0) {
			SDL_SetWindowTitle(window, " ");
		}
		--recordingPingPongFrame;
		if (recordingPingPongFrame < -recordingPingPongMaxFrameCount) {
			recordingPingPongFrame = recordingPingPongMaxFrameCount;
		}
		//////////////////////////////////////////////
		//This portion of the code set the gif rendering speed and 
		//records the frame
		static const int framesCap = 25;
		float frameTime = canvas->GetLastFrameTime();
		if (frameTime < 0.0001) {
			recordingPingPongFrame = recordingPingPongMaxFrameCount;
		}
		else {
			recordingPingPongMaxFrameCount = std::min(
				static_cast<int>(1.0 / frameTime),
				framesCap
			);
		}
		msfGifCentiSecondsPerFrame = static_cast<int>(canvas->GetLastFrameTime() * 100.0f);
		msfGifCentiSecondsPerFrame = std::max(2, msfGifCentiSecondsPerFrame);
		msf_gif_frame_to_file(&msfGifState, canvas->GetPixelBuffer(),
			msfGifCentiSecondsPerFrame, msfGifQuality,
			canvas->GetWidth() * 4);
	}

	void SpinachCore::StopRecordingToFile(bool saveData) {
		if (!isRecording) {
			return;
		}
		std::cout << "Recording ended in file...\n";
		msf_gif_end_to_file(&msfGifState);
		fclose(fpGif);
		isRecording = false;
		SDL_SetWindowTitle(window, appName);
	}
#endif



	void SpinachCore::SaveScreenShot(const char* fileName)
	{
		image->SetCanvas(canvas);
		image->SaveAsPng(fileName);
		image->SetCanvas(nullptr);
	}

	void SpinachCore::WaitForEvents()
	{
		SDL_Event event;
		int loop = 1;
		while (loop) {
			//SDL_zero(event);
			//SDL_PollEvent(&event);
			if (SDL_WaitEvent(&event) == 0) {
				continue;
			}
			if (event.type == SDL_EVENT_KEY_UP ||
				event.type == SDL_EVENT_QUIT ||
				event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
				loop = 0;
			}

		}
	}

	void SpinachCore::RenderCanvas()
	{
		int height = canvas->GetHeight();
		int pitch = canvas->GetPitch();
		int bufferBytesLength = height * pitch;
		unsigned char* pixels = canvas->GetPixelBuffer();
		unsigned char* destPixels;
		int destPitch;
		if (SDL_LockTexture(texture, NULL, (void**)&destPixels, &destPitch))
		{
#ifdef SINGLEMEMCOPY
			memcpy(destPixels, pixels, bufferBytesLength);
#else
			for (int y = 0; y < height; ++y) {
				memcpy(destPixels + y * destPitch, pixels + y * pitch, pitch);
			}
#endif
			SDL_UnlockTexture(texture);
		}
		SDL_RenderClear(renderer);
		SDL_RenderTexture(renderer, texture, NULL, NULL);
		SDL_RenderPresent(renderer);
	}

	void SpinachCore::Destroy()
	{

		if (texture != nullptr) {
			SDL_DestroyTexture(texture);
			texture = nullptr;
		}

		if (canvas != nullptr) {
			delete canvas;
			canvas = nullptr;
		}

		if (renderer != nullptr) {
			SDL_DestroyRenderer(renderer);
			renderer = nullptr;
		}

		if (window != nullptr) {
			SDL_DestroyWindow(window);
			window = nullptr;
		}
		if (image != nullptr) {
			delete image;
			image = nullptr;
		}
#ifdef  DISPLAY_SPINACH_LOGO
		if (logoImage != nullptr) {
			delete logoImage;
			logoImage = nullptr;
		}
#endif
	}
}
