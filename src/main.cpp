#include <pspuser.h>
#include <pspdebug.h>
#include "graphics/RendererLoop.hpp"
#include "graphics/Texture2D.hpp"
#include <iostream>

using namespace pspjxl;

PSP_MODULE_INFO("texture pspjxl", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

int main()
{
    // TODO: remove exceptions usage

    // auto texture = Texture2D::loadFromPNG_libpng("test128.png");
    // auto texture = Texture2D::loadFromJPEG_libjpeg("test128.jpg");

    Texture2D::loadSceJpeg();
    auto texture = Texture2D::loadFromJPEG_pspjpeg("test128.jpg");

    RendererLoop::init();

    pspDebugScreenInit();
    pspDebugScreenSetTextColor(0xFF0000FF);
    pspDebugScreenSetXY(0, 0);
    pspDebugScreenPrintf("texture_size: %d\n", texture.test_data0);

    while (RendererLoop::isRunning())
    {
        RendererLoop::startLoop();

        texture.drawRect(10, 10, texture.getWidth(), texture.getHeight());

        RendererLoop::endLoop();
    }

    RendererLoop::handleEnd();
    Texture2D::unloadSceJpeg();

	return 0;
}