/* main.cpp - this file is part of DeSmuME
 *
 * Copyright (C) 2006-2015 DeSmuME Team
 * Copyright (C) 2007 Pascal Giard (evilynux)
 * PSP port portions by the DSonPSP team, 2019
 * Adapted for NooDS-PSP and DSP
 *
 * This file is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This file is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; see the file COPYING.  If not, write to
 * the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */

#ifdef __STRICT_ANSI__
#undef __STRICT_ANSI__
#endif


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <chrono>

#include <psppower.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <pspsuspend.h>
#include <pspkernel.h>
#include <pspaudio.h>
#include <atomic>

PSP_MODULE_INFO("DSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_VFPU | THREAD_ATTR_USER);

#include <unistd.h>
#include "dirent.h"

#include "../common/screen_layout.h"
#include "../core.h"
#include "../settings.h"
#include "../gpu.h"

#include "GUI.h"

#include "GPU/draw.h"

#include "melib.h"

ScreenLayout layout; 
Core *core;

int memory = 7;
bool saveSizeChanged = false;

const u16 pspKEY[12] =
  { PSP_CTRL_CIRCLE,    //A
	PSP_CTRL_CROSS,     //B
	PSP_CTRL_SELECT,	//Select
	PSP_CTRL_START,		//Start
	PSP_CTRL_RIGHT,		//Right
	PSP_CTRL_LEFT,		//Left
	PSP_CTRL_UP,		//Up
	PSP_CTRL_DOWN,		//Down
	PSP_CTRL_RTRIGGER,	//R
	PSP_CTRL_LTRIGGER,	//L
	PSP_CTRL_TRIANGLE,  //X
	PSP_CTRL_SQUARE     //Y
  };

char rom_filename[256];

Draw * psp_render;
f_list filelist;

int selpos=0;

void WriteLog(const char* msg)
{
	FILE* fd = fopen("log.txt", "a");
	if (!fd) return;
	fprintf(fd, "%s\n", msg ? msg : "");
	fclose(fd);
}

void ROM_CHOOSER()
{
	SceCtrlData pad = {}, oldPad = {};
	rom_filename[0] = 0;
	selpos = 0;

	ClearFileList(&filelist);
 
	GetFileList(filelist, "ROMS");
	if (filelist.cnt == 0) {
		pspDebugScreenSetXY(0, 0);
		pspDebugScreenPrintf("No NDS ROMs found in ROMS/\nPress TRIANGLE to exit.");
	}

    pspDebugScreenSetXY(0,0);

	while(1){
		if (filelist.cnt <= 0) selpos = 0;
		else if (selpos >= filelist.cnt) selpos = filelist.cnt - 1;

		DrawROMList(&filelist, filelist.cnt > 0 ? (selpos / 6) + 1 : 1, filelist.cnt > 0 ? selpos % 6 : -1);

		if(sceCtrlPeekBufferPositive(&pad, 1))
		{
			if (pad.Buttons != oldPad.Buttons)
			{
				if(pad.Buttons & PSP_CTRL_HOME){
			      sceKernelExitGame();
				}

				if((pad.Buttons & PSP_CTRL_CROSS) && filelist.cnt > 0 && selpos >= 0 && selpos < filelist.cnt)
				{
				 if (snprintf(rom_filename, sizeof(rom_filename), "ROMS/%s", filelist.fname[selpos].name) < (int)sizeof(rom_filename) && rom_filename[0] != 0)
				     break;
				 rom_filename[0] = 0;
				}

				if(pad.Buttons & PSP_CTRL_TRIANGLE)
				{
				 rom_filename[0] = 0;
				 break;
				}

				if(pad.Buttons & PSP_CTRL_RTRIGGER)
				{
					if (memory < 9) memory++;
					saveSizeChanged = true;
				}

				if(pad.Buttons & PSP_CTRL_LTRIGGER)
				{
					if (memory > 0) memory--;
					saveSizeChanged = true;
				}

				if(pad.Buttons & PSP_CTRL_LEFT){
					if (filelist.cnt > 0 && selpos > 0) selpos--;
				}
				if(pad.Buttons & PSP_CTRL_RIGHT){
					if (filelist.cnt > 0 && selpos < filelist.cnt - 1) selpos++;
				}
			
				if(pad.Buttons & PSP_CTRL_UP){
					if (filelist.cnt > 0) selpos -= 3;
					if(selpos < 0)selpos=0;
				}
				if(pad.Buttons & PSP_CTRL_DOWN){
					if (filelist.cnt > 0) { selpos += 3; if (selpos >= filelist.cnt) selpos = filelist.cnt - 1; }
				}

			}
				oldPad = pad;
		}
	}
}

bool running = false;
bool skipframe = true;
bool done = true;

void Manager(){ 

    SceCtrlData pad;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    sceCtrlPeekBufferPositive(&pad, 1); 

	uint16_t TouchX = psp_render->GetRealTouchX(), TouchY = psp_render->GetRealTouchY();

	/*pspDebugScreenSetXY(0, 1);
	pspDebugScreenPrintf("FPS:   %d   ME:    %d    ",core->getFps(),core->getMEFps());*/

	if (pad.Lx < 10) {
		--TouchX; --TouchX;
		--TouchX; --TouchX;
	}

	if (pad.Lx > 245) {
		++TouchX; ++TouchX;
		++TouchX; ++TouchX;
	}

	if (pad.Ly < 10) {
		--TouchY; --TouchY;
		--TouchY; --TouchY;
	}

	if (pad.Ly > 245) {
		++TouchY; ++TouchY;
		++TouchY; ++TouchY;
	}

	psp_render->SetTouchCoord(TouchX,TouchY);
	
	if (pad.Buttons & PSP_CTRL_RTRIGGER && pad.Buttons & PSP_CTRL_CIRCLE) {
	  	core->input.pressScreen();
        core->spi.setTouch(psp_render->GetTouchX(), psp_render->GetTouchY());
		return;
	  }else{
		core->input.releaseScreen();
        core->spi.clearTouch();
	  }

	if(pad.Buttons & PSP_CTRL_HOME){
		running = false;
		return;
	}

	for(int i=0;i<12;i++) {
    if (pad.Buttons & pspKEY[i])
        core->input.pressKey(i);
    else
        core->input.releaseKey(i);
    }
	
}

int selectionToSize(int selection)
{
    switch (selection)
    {
        case 1:  return    0x200; //  0.5KB
        case 2:  return   0x2000; //    8KB
        case 3:  return   0x8000; //   32KB
        case 4:  return  0x10000; //   64KB
        case 5:  return  0x20000; //  128KB
        case 6:  return  0x40000; //  256KB
        case 7:  return  0x80000; //  512KB
        case 8:  return 0x100000; // 1024KB
        case 9:  return 0x800000; // 8192KB
        default: return        0; // None
    }
}


static constexpr int AUDIO_SAMPLES = 512;
static std::atomic<bool> audioRunning{false};
static SceUID audioThreadId = -1;
static int audioChannel = -1;
static uint32_t audioOutBuf[AUDIO_SAMPLES];
static uint32_t audioInBuf[AUDIO_SAMPLES];

static int audioThreadFunc(SceSize args, void *argp)
{
    (void)args;
    (void)argp;

    // Resample SPU (~32768 Hz) to PSP hardware output (44100 Hz) using 16.16 fixed-point phase
    const uint32_t phaseStep = (uint32_t)(((uint64_t)32768 << 16) / 44100);
    uint32_t phase = 0;
    int inIndex = 0;
    int inCount = 0;
    uint32_t currentSample = 0;

    while (audioRunning.load(std::memory_order_acquire))
    {
        if (core)
        {
            for (int i = 0; i < AUDIO_SAMPLES; i++)
            {
                if (inIndex >= inCount)
                {
                    inCount = (AUDIO_SAMPLES * 32768) / 44100 + 2;
                    if (inCount > AUDIO_SAMPLES) inCount = AUDIO_SAMPLES;
                    core->spu.readSamples(audioInBuf, inCount);
                    inIndex = 0;
                }

                currentSample = audioInBuf[inIndex];
                audioOutBuf[i] = currentSample;

                phase += phaseStep;
                while (phase >= (1u << 16))
                {
                    phase -= (1u << 16);
                    inIndex++;
                }
            }
        }
        else
        {
            memset(audioOutBuf, 0, sizeof(audioOutBuf));
        }

        sceAudioOutputBlocking(audioChannel, PSP_AUDIO_VOLUME_MAX, audioOutBuf);
    }

    return 0;
}

static void startAudio()
{
    audioChannel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_SAMPLES, PSP_AUDIO_FORMAT_STEREO);
    if (audioChannel < 0)
        return;

    audioRunning.store(true, std::memory_order_release);
    audioThreadId = sceKernelCreateThread("dsp_audio", audioThreadFunc, 0x12, 0x4000, PSP_THREAD_ATTR_USER, nullptr);
    if (audioThreadId >= 0)
    {
        sceKernelStartThread(audioThreadId, 0, nullptr);
    }
    else
    {
        audioRunning.store(false, std::memory_order_release);
        sceAudioChRelease(audioChannel);
        audioChannel = -1;
    }
}

static void stopAudio()
{
    audioRunning.store(false, std::memory_order_release);
    if (audioThreadId >= 0)
    {
        SceUInt timeout = 500000;
        sceKernelWaitThreadEnd(audioThreadId, &timeout);
        sceKernelDeleteThread(audioThreadId);
        audioThreadId = -1;
    }
    if (audioChannel >= 0)
    {
        sceAudioChRelease(audioChannel);
        audioChannel = -1;
    }
}

void runCore(void *args)
{
    if (saveSizeChanged)
        core->cartridge.resizeNdsSave(selectionToSize(memory));

    startAudio();

    auto lastSaveTime = std::chrono::steady_clock::now();

    // Run the emulator
    while (running){
        core->runFrame();
        Manager();

        // Flush the save periodically so progress survives crashes or power loss
        auto now = std::chrono::steady_clock::now();
        if (now - lastSaveTime >= std::chrono::seconds(5)) {
            core->cartridge.writeSave();
            lastSaveTime = now;
        }
    }

    // Stop audio and the Media Engine, flush the save and destroy the core before exiting
    stopAudio();
    KILL_ME();
    core->cartridge.writeSave();
    delete core;
    core = nullptr;
}

int screenFilter = 0;
int showFpsCounter = 1;

int main() {

  pspDebugScreenInitEx((void*)(0x44000000), PSP_DISPLAY_PIXEL_FORMAT_5551, 1);
  scePowerSetClockFrequency(333, 333, 166);
  
  // Define the platform settings
  std::vector<Setting> platformSettings =
  {
      Setting("screenFilter",   &screenFilter,   false),
      Setting("showFpsCounter", &showFpsCounter, false)
  };

  psp_render = new Draw();

  GUI_Init();
 
  ROM_CHOOSER();
  if (rom_filename[0] == 0) {
      sceKernelExitGame();
      return 0;
  }
  FILE* selectedRom = fopen(rom_filename, "rb");
  if (!selectedRom) {
      WriteLog("Selected ROM could not be opened");
      sceKernelExitGame();
      return 1;
  }
  fclose(selectedRom);

  core = new Core(rom_filename);

  pspDebugScreenClear();

  running = true;
  runCore(nullptr);
  
  return 0;
}
