#include "graphics/Texture2D.hpp"
#include <png.h>
#include <pspuser.h>
#include <pspgu.h>
#include <jpeglib.h>
#include <stdexcept>
#include <vector>
#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>

using namespace pspjxl;

bool Texture2D::sceJpegInitiated = false;

void checkAlignment(int w, int h)
{
    if (w == 0 || w & (w - 1) != 0)
    {
        throw std::runtime_error("Texture width must be power of 2.");
    }

    if (h == 0 || h & (h - 1) != 0)
    {
        throw std::runtime_error("Texture height must be power of 2.");
    }

    if ((w * h) % 16 != 0)
    {
        throw std::runtime_error("Texture must be 16 byte aligned.");
    }
}

Texture2D Texture2D::loadFromPNG_libpng(const std::string &path)
{
    // Source: http://www.libpng.org/pub/png/book/chapter13.html#png.ch13

	Texture2D texture;

	FILE *texture_file = fopen(path.c_str(), "rb");
    if (texture_file ==  NULL)
    {
        throw std::runtime_error("Couldn't open image.");
    }

	png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png)
	{
		throw std::runtime_error("Couldn't read PNG.");
	}

	png_infop info = png_create_info_struct(png);
	if (!info)
	{
		throw std::runtime_error("Couldn't read PNG.");
	}

	png_init_io(png, texture_file);
    png_set_sig_bytes(png, 0);
	png_read_info(png, info);
    
    int bit_depth = png_get_bit_depth(png, info);
    int color_type = png_get_color_type(png, info);

    if (bit_depth == 8 && color_type == PNG_COLOR_TYPE_RGB)
    {
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    }

    if (color_type == PNG_COLOR_TYPE_PALETTE)
    {
        png_set_palette_to_rgb(png);
        png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    }

    if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8)
    {
        png_set_expand_gray_1_2_4_to_8(png);
    }

    if (png_get_valid(png, info, PNG_INFO_tRNS))
    {
        png_set_tRNS_to_alpha(png);
    }
  
	texture.width = png_get_image_width(png, info);
	texture.height = png_get_image_height(png, info);
    checkAlignment(texture.width, texture.height);

    png_read_update_info(png, info);
    size_t row_bytes = png_get_rowbytes(png, info);

    size_t texture_size = texture.width * texture.height * 4;
    texture.data = std::make_shared<unsigned char[]>(texture_size);

    auto rows = reinterpret_cast<png_bytepp>(new png_bytep[texture.height]);
	for (int row_index = 0; row_index < texture.height; row_index++)
	{
		rows[row_index] = reinterpret_cast<png_bytep>(texture.data.get() + row_index * texture.width * 4);
	}
    png_read_image(png, rows);

    delete[] rows;
    png_destroy_read_struct(&png, &info, NULL);
    fclose(texture_file);
	sceKernelDcacheWritebackInvalidateAll();

	return texture;
}

Texture2D Texture2D::loadFromJPEG_libjpeg(const std::string &path)
{
    // Source: https://stackoverflow.com/questions/5616216/need-help-in-reading-jpeg-file-using-libjpeg
    // No CMYK images

    Texture2D texture;

	FILE *texture_file = fopen(path.c_str(), "rb");
    if (texture_file ==  NULL)
    {
        throw std::runtime_error("Couldn't open image.");
    }

    jpeg_decompress_struct info;
    jpeg_error_mgr err;

    info.err = jpeg_std_error(&err);
    jpeg_create_decompress(&info);
    jpeg_stdio_src(&info, texture_file);
    jpeg_read_header(&info, 1);
    info.out_color_space = JCS_EXT_RGBA;
    jpeg_start_decompress(&info);

    texture.width = info.output_width;
    texture.height = info.output_height;
    size_t num_channels = info.output_components;
    size_t texture_size = texture.width * texture.height * num_channels;
    texture.data = std::make_shared<unsigned char[]>(texture_size);

    while (info.output_scanline < texture.height)
    {
        auto row = texture.data.get() + texture.width * info.output_scanline * num_channels;
        jpeg_read_scanlines(&info, &row, 1);
    }

    jpeg_finish_decompress(&info);
    jpeg_destroy_decompress(&info);
    fclose(texture_file);
	sceKernelDcacheWritebackInvalidateAll();

    return texture;
}

// Texture2D Texture2D::loadFromJPEG_jpegli(const std::string &path)
// {
//     // Source: 

//     Texture2D texture;

//     return texture;
// }

Texture2D Texture2D::loadFromJPEG_pspjpeg(const std::string &path)
{
    // Source: https://pspdev.github.io/pspsdk/pspjpeg_8h.html

    if (!sceJpegInitiated)
    {
        throw std::runtime_error("SCE JPEG not initiated.");
    }

    Texture2D texture;

    FILE *texture_file = fopen(path.c_str(), "rb");
    if (texture_file ==  NULL)
    {
        throw std::runtime_error("Couldn't open image.");
    }

    jpeg_decompress_struct info;
    jpeg_error_mgr err;

    info.err = jpeg_std_error(&err);
    jpeg_create_decompress(&info);
    jpeg_stdio_src(&info, texture_file);
    jpeg_read_header(&info, 1);
    info.out_color_space = JCS_EXT_RGBA;
    jpeg_start_decompress(&info);

    texture.width = info.output_width;
    texture.height = info.output_height;
    size_t num_channels = info.output_components;
    size_t texture_size = texture.width * texture.height * num_channels;
    texture.data = std::make_shared<unsigned char[]>(texture_size);
    texture.test_data0 = texture_size;

    fseek(texture_file, 0, SEEK_END);
    size_t texture_file_size = ftell(texture_file);
    rewind(texture_file);

    // TODO: don't use a buffer
    auto texture_file_buffer = std::make_shared<unsigned char[]>(texture_file_size);
    fread(texture_file_buffer.get(), 1, texture_file_size, texture_file);

    sceJpegCreateMJpeg(texture.width, texture.height);
    sceJpegDecodeMJpeg(texture_file_buffer.get(), texture_size, texture.data.get(), 0);
    sceJpegDeleteMJpeg();

    fclose(texture_file);
	sceKernelDcacheWritebackInvalidateAll();

    return texture;
}

Texture2D Texture2D::loadFromJXL_libjxl(const std::string &path)
{
    Texture2D texture;

    return texture;
}

Texture2D Texture2D::loadFromWebP(const std::string &path)
{
    Texture2D texture;

    return texture;
}

void Texture2D::drawRect(int x, int y, unsigned int width, unsigned int height)
{
    // Source: https://pspdev.github.io/basic_programs.html

    if (!data)
    {
        throw std::runtime_error("No image.");
    }

    TextureVertex vertices[2];

    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[0].color = 0xFFFFFFFF;
    vertices[0].x = x;
    vertices[0].y = y;
    vertices[0].z = 0.0f;

    vertices[1].u = width;
    vertices[1].v = height;
    vertices[1].color = 0xFFFFFFFF;
    vertices[1].x = x + width;
    vertices[1].y = y + height;
    vertices[1].z = 0.0f;
    
    sceGuTexMode(GU_PSM_8888, 0, 0, GU_FALSE); // Unsure if to enable swizzling
    sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
    sceGuTexImage(0, width, height, width, data.get());

    sceGuEnable(GU_TEXTURE_2D); 
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, vertices);
    sceGuDisable(GU_TEXTURE_2D);
}