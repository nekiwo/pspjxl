#ifndef RENDERER_LOOP
#define RENDERER_LOOP

#include <memory>

namespace pspjxl
{
class RendererLoop
{
  public:
	static inline constexpr int SCREEN_WIDTH = 480;
	static inline constexpr int SCREEN_HEIGHT = 272;
	static inline constexpr int BUFFER_WIDTH = 512;
	static inline constexpr int BUFFER_HEIGHT = SCREEN_HEIGHT;

    RendererLoop() = delete;

	static void init();
	static void startLoop();
	static void endLoop();
    static void handleEnd();

	static constexpr bool isRunning()
	{
		return running;
	}

    static constexpr void exit()
    {
        running = false;
    }

  private:
	static bool running;
    static std::shared_ptr<void> framebuffers[2];
    static char displayList[0x20000] __attribute__((aligned(64)));
};
} // namespace pspjxl

#endif