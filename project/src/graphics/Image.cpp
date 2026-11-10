#include <graphics/Image.h>

namespace lime
{

	Image::Image()
	{
		width = 0;
		height = 0;
		buffer = new ImageBuffer();
		offsetX = 0;
		offsetY = 0;
	}

	Image::Image(value image)
	{
		object = image;
		width = val_int(val_field(image, val_id("width")));
		height = val_int(val_field(image, val_id("height")));
		buffer = new ImageBuffer(val_field(image, val_id("buffer")));
		offsetX = val_int(val_field(image, val_id("offsetX")));
		offsetY = val_int(val_field(image, val_id("offsetY")));
	}

	Image::~Image()
	{
		#ifndef LIME_HASHLINK
		if (object)
		{
			alloc_field(object, val_id("width"), alloc_int(width));
			alloc_field(object, val_id("height"), alloc_int(height));
			alloc_field(object, val_id("offsetX"), alloc_int(offsetX));
			alloc_field(object, val_id("offsetY"), alloc_int(offsetY));
		}
		#endif

		delete buffer;
	}

} // namespace lime