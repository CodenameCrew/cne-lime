#pragma once

#include <stdint.h>
#include <system/CFFI.h>
#include <system/ValuePointer.h>

namespace lime
{

	enum TextEventType
	{
		TEXT_INPUT,
		TEXT_EDIT
	};

	struct TextEvent
	{
		hl_type *t;
		int id;
		int length;
		int start;
		vbyte *text;
		TextEventType type;
		int windowID;

		static ValuePointer *callback;
		static ValuePointer *eventObject;

		TextEvent();

		static void Dispatch(TextEvent *event);
	};

} // namespace lime