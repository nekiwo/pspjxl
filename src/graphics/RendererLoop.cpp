#include "graphics/RendererLoop.hpp"
#include <pspgu.h>
#include <pspuser.h>
#include <pspdisplay.h>

using namespace pspjxl;
 
bool RendererLoop::running = false;
std::shared_ptr<void> RendererLoop::framebuffers[2];
char RendererLoop::displayList[0x20000] __attribute__((aligned(64)));

int exitCallback(int arg1, int arg2, void *common)
{
	// sceKernelExitGame();
	RendererLoop::exit();
	return 0;
}

int callbackThread(SceSize args, void *argp)
{
	int cbid = sceKernelCreateCallback("Exit Callback", exitCallback, NULL);
	sceKernelRegisterExitCallback(cbid);
	sceKernelSleepThreadCB();
	return 0;
}

int setupCallbacks(void)
{
	int thid = sceKernelCreateThread("update_thread", callbackThread, 0x11, 0xFA0, 0, 0);
	if (thid >= 0)
	{
		sceKernelStartThread(thid, 0, 0);
	}
	return thid;
}

void RendererLoop::init()
{
	setupCallbacks();
	sceGuInit();

	// GU_PSM_8888: 32-bit RGBA
    auto front_fb = guGetStaticVramBuffer(BUFFER_WIDTH, BUFFER_HEIGHT, GU_PSM_8888);
    auto back_fb = guGetStaticVramBuffer(BUFFER_WIDTH, BUFFER_HEIGHT, GU_PSM_8888);
    // Let PSPSDK deal with framebuffers
    framebuffers[0].reset(front_fb, [](void*){});
    framebuffers[1].reset(back_fb, [](void*){});

	// TODO: consider double buffered or store controlled display list usage
	sceGuStart(GU_DIRECT, displayList);
	sceGuDrawBuffer(GU_PSM_8888, framebuffers[0].get(), BUFFER_WIDTH);
	sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, framebuffers[1].get(), BUFFER_WIDTH);

	// No z-buffer
	sceGuDepthBuffer(framebuffers[0].get(), 0);
	sceGuDisable(GU_DEPTH_TEST);

	sceGuOffset(2048 - (SCREEN_WIDTH / 2), 2048 - (SCREEN_HEIGHT / 2));
	sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
	sceGuEnable(GU_SCISSOR_TEST);
	sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    
    sceGuFinish();
    sceGuDisplay(GU_TRUE);
    
	running = true;
}

void RendererLoop::startLoop()
{
    sceGuStart(GU_DIRECT, displayList);
    // sceGuClearColor(0xFFFFFFFF);
    // sceGuClear(GU_COLOR_BUFFER_BIT);
}

void RendererLoop::endLoop()
{
    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void RendererLoop::handleEnd()
{
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}