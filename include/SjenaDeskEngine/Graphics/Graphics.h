#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "SjenaDeskEngine/Math/Vector.h"

#define SJENADESK_WINDOW_LIB 1

#define WINDOW_MAX_CLASS_SIZE 24
#define OBJECT_TYPE_BUTTON 6
#define OBJECT_TYPE_TEXT 2

#ifdef _WIN32
#include <Windows.h>
#endif

typedef struct Color { unsigned char r, g, b, a; } Color;

typedef struct Text {
	Color text_color;
	Color bg_color;
}Text;

typedef struct Button {
	Color color_text;
	Color color_over;
	Color color_on_click;
	Color color_active;
	Color color_deactive;
	Color color_border;
}Button;

typedef enum Extra{
	IS_REGISTERED =  1<<0,
	IS_ACTIVE =      1<<1,
	IS_VISIBLE =     1<<2,
	IS_CLICKABLE =   1<<3,
	USE_IMG =        1<<4,
	USE_TEXT =       1<<5,
	USE_BORDER =   	 1<<6,
	USE_BG_COLOR =   1<<7,
	COLOR_OVER =	 1<<8,
	COLOR_ON_CLICK = 1<<9,
}Extra;

typedef struct Object {
	void* properties;
	void* data;
	unsigned long long data_size;
	unsigned long long extra;
	uVec2 position, size;
	unsigned int type, id;
	#ifdef __cplusplus
	unsigned char create(Color* color);
	unsigned char create_text(uVec2 position, uVec2 size, const char* text, Text* properties, Extra extra, unsigned int id);
	unsigned char create_button(uVec2 position, uVec2 size, void* data, size_t data_size, Button* properties, Extra extra, unsigned int id);
	unsigned char destroy();
	#endif
}Object;

typedef enum SJENA_MSG_CODE : unsigned long long{
	SJENA_MSG_EMPTY					= 0ULL,
	SJENA_MSG_INPUT					= 1ULL<<0,
	SJENA_MSG_CYCLE_CREATE			= 1ULL<<1,
	SJENA_MSG_CYCLE_CLOSE			= 1ULL<<2,
	SJENA_MSG_CYCLE_DESTROY			= 1ULL<<3,
	SJENA_MSG_CHAR					= 1ULL<<4,
	SJENA_MSG_WINDOW_MOVE			= 1ULL<<5,
	SJENA_MSG_WINDOW_SIZE			= 1ULL<<6,
	SJENA_MSG_WINDOW_PAINT			= 1ULL<<7,
	SJENA_MSG_WINDOW_ENTERRESIZE	= 1ULL<<8,
	SJENA_MSG_WINDOW_EXITRESIZE		= 1ULL<<9,
	SJENA_MSG_FOCUS_ACTIVATE		= 1ULL<<10,
	SJENA_MSG_FOCUS_SET				= 1ULL<<11,
	SJENA_MSG_FOCUS_KILL			= 1ULL<<12,
	SJENA_MSG_RETURN_OK				= 1ULL<<13,
	SJENA_MSG_RETURN_ERROR			= 1ULL<<14,
	SJENA_MSG_RETURN_REQUEST_ACCEPT	= 1ULL<<15,
	SJENA_MSG_RETURN_REQUEST_DENY	= 1ULL<<16,
	SJENA_MSG_RETURN_CLOSE			= 1ULL<<17
}SJENA_MSG_CODE;

typedef unsigned long long SJENA_MSG_MASK;

typedef SJENA_MSG_MASK(*Window_Message)(SJENA_MSG_MASK msg, unsigned long long code, unsigned long long data);

#define SJENA_MSG_CYCLE (SJENA_MSG_CYCLE_CREATE | SJENA_MSG_CYCLE_CLOSE | SJENA_MSG_CYCLE_DESTROY)
#define SJENA_MSG_FOCUS (SJENA_MSG_FOCUS_KILL | SJENA_MSG_FOCUS_SET | SJENA_MSG_FOCUS_ACTIVATE)
#define SJENA_MSG_RETURN (SJENA_MSG_RETURN_OK | SJENA_MSG_RETURN_ERROR | SJENA_MSG_RETURN_REQUEST_ACCEPT | SJENA_MSG_RETURN_REQUEST_DENY | SJENA_MSG_RETURN_CLOSE)
#define SJENA_MSG_WINDOW (SJENA_MSG_WINDOW_MOVE | SJENA_MSG_WINDOW_SIZE | SJENA_MSG_WINDOW_PAINT | SJENA_MSG_WINDOW_ENTERRESIZE | SJENA_MSG_WINDOW_EXITRESIZE)

typedef struct Window {
	char* class_name;
	int id;


	#ifdef __cplusplus
	unsigned char register_window	(const char* class_name);
	unsigned char create			(Window_Message msg, SJENA_MSG_MASK flags, const char* name, long window_style, const long x, const long y, const long width, const long height);
	unsigned char is_empty			();
	unsigned char set_visibility	(const unsigned char visibility);
	unsigned char is_visible		();
	unsigned char set_pos			(iVec2 pos);
	unsigned char set_size			(iVec2 size);
	unsigned char get_pos			(iVec2* vec);
	unsigned char get_size			(iVec2* vec);
	unsigned char handler			(unsigned long timeout_ms);
	unsigned char destroy			();
	#endif
}Window;

#ifdef __cplusplus
extern "C"{
#endif

unsigned char graphic_register_window	(Window* window, const char* class_name);
unsigned char graphic_create_window		(Window* window, Window_Message msg, void* msg_class, SJENA_MSG_MASK flags, const char* name, long window_style, const long x, const long y, const long width, const long height);
unsigned char graphic_is_empty_window 	(Window* window);
unsigned char graphic_set_visibility	(Window* window, const unsigned char visibility);
unsigned char graphic_is_visible		(Window* window);
unsigned char graphic_set_pos_window	(Window* window, iVec2 pos);
unsigned char graphic_set_size_window	(Window* window, iVec2 size);
unsigned char graphic_get_pos_window	(Window* window, iVec2* vec);
unsigned char graphic_get_size_window	(Window* window, iVec2* vec);
unsigned char graphic_window_handler	(Window* window, unsigned long timeout_ms);
unsigned char graphic_destroy_window	(Window* window);

unsigned char graphic_create_text		(Object* object, uVec2 position, uVec2 size, const char* text, Text* properties, Extra extra, unsigned int id);
unsigned char graphic_create_button		(Object* object, uVec2 position, uVec2 size, void* data, size_t data_size, Button* properties, Extra extra, unsigned int id);
unsigned char graphic_create_object		(Object* object, Color* color);
unsigned char graphic_destroy_object	(Object* object);

unsigned char graphic_register_object	(Object* object, Object* dst, unsigned char size);
unsigned char graphic_remove_object		(Object* object, Object* src, unsigned char size);

#ifdef __cplusplus
}
#endif
