#ifndef TEXTURE_2D
#define TEXTURE_2D

#include <pspjpeg.h>
#include <cstdint>
#include <memory>
#include <string>

#include <bitset>

namespace pspjxl
{
/**
 * All textures must have dimensions in power of 2 and 16-byte aligned.
 */
class Texture2D
{
  public:
	static Texture2D loadFromPNG_libpng(const std::string &path);
	static Texture2D loadFromJPEG_libjpeg(const std::string &path);
	// static Texture2D loadFromJPEG_jpegli(const std::string &path);

    /**
     * Max texture size: 640 x 480 (source: https://lukasz.dk/mirror/forums.ps2dev.org/viewtopic6e27.html?t=10340)
     */
	static Texture2D loadFromJPEG_pspjpeg(const std::string &path);
	static Texture2D loadFromJXL_libjxl(const std::string &path);
	static Texture2D loadFromWebP(const std::string &path);

	void drawRect(int x, int y, unsigned int width, unsigned int height);

    int test_data0, test_data1, test_data2 = -1;

    constexpr int getWidth() const
    {
        return width;
    }

    constexpr int getHeight() const
    {
        return height;
    }

    static constexpr void loadSceJpeg()
    {
        if (!sceJpegInitiated)
        {
            sceJpegInitMJpeg();
            sceJpegInitiated = true;
        }
    }

    static constexpr void unloadSceJpeg()
    {
        if (sceJpegInitiated)
        {
            sceJpegFinishMJpeg();
            sceJpegInitiated = false;
        }
    }

  private:
	constexpr Texture2D() = default;

	int width = 0;
	int height = 0;
	std::shared_ptr<unsigned char[]> data;
    
    static bool sceJpegInitiated;

	struct TextureVertex
	{
		float u;
		float v;
		uint32_t color;
		float x;
		float y;
		float z;
	};
};
} // namespace pspjxl

#endif