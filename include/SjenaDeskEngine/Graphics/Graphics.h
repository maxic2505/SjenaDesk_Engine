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

typedef enum SjenaMsgCode : unsigned long long{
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
}SjenaMsgCode;

typedef unsigned long long SjenaMsgMask;

// Handle to access Window
typedef int SjenaWindowID;

typedef SjenaMsgMask(*SjenaWindowCall)(SjenaMsgMask msg, SjenaWindowID id, unsigned long long code, unsigned long long data);

#define SJENA_MSG_CYCLE (SJENA_MSG_CYCLE_CREATE | SJENA_MSG_CYCLE_CLOSE | SJENA_MSG_CYCLE_DESTROY)
#define SJENA_MSG_FOCUS (SJENA_MSG_FOCUS_KILL | SJENA_MSG_FOCUS_SET | SJENA_MSG_FOCUS_ACTIVATE)
#define SJENA_MSG_RETURN (SJENA_MSG_RETURN_OK | SJENA_MSG_RETURN_ERROR | SJENA_MSG_RETURN_REQUEST_ACCEPT | SJENA_MSG_RETURN_REQUEST_DENY | SJENA_MSG_RETURN_CLOSE)
#define SJENA_MSG_WINDOW (SJENA_MSG_WINDOW_MOVE | SJENA_MSG_WINDOW_SIZE | SJENA_MSG_WINDOW_PAINT | SJENA_MSG_WINDOW_ENTERRESIZE | SJENA_MSG_WINDOW_EXITRESIZE)

// Means either false or a Successful work as long as it is positive.
#define SJENA_WINDOW_OK 0

// Negative output means that there was an error and it couldnt finish.
#define SJENA_ERR_WINDOW_INVALID_ID -1
#define SJENA_ERR_WINDOW_INVALID_PTR -2
#define SJENA_ERR_WINDOW_INVALID_PARAMETER -3
#define SJENA_ERR_WINDOW_PARAMETER_TO_HIGH -4
#define SJENA_ERR_WINDOW_PARAMETER_TO_LOW -5
#define SJENA_ERR_WINDOW_STRUCT_NOT_EMPTY -6
#define SJENA_ERR_WINDOW_MEMORY	-7


#ifdef __cplusplus
extern "C"{
#endif

	/* Handles System Messages
		- It will wait for "timeout_ms" ms except when Input Messages Arrive.
		- If a System Quit message appears, the return will be 1.
		- The default return is 0.
	*/
	int sjena_window_handler(DWORD timeout_ms);

	/* Creates a Window and copies the ID to "id_ptr"
		- If the function succeeds, it will return the id.
		- If "id_ptr" points to a existing ID or NULL, the function will fail.
		- If "call_ptr", "class_name" or "name" point to NULL, the function will fail.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_create(SjenaWindowID* id_ptr, SjenaWindowCall call_ptr, SjenaMsgMask call_flags, const char* class_name, const char* name, const long style, const long x, const long y, const long width, const long height);

	/* Destroys the Window with the ID and resets "id"
		- If the window was deleted, it will return the ID that was deleted.
		- If "id_ptr" points to a non-existent ID or NULL, the function will fail.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_destroy(SjenaWindowID* id_ptr);

	/* Sets the Visibility of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the new visibility ( 0 or 1 ).
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_set_visibility(SjenaWindowID id, unsigned char visibility);

	/* Gets the current Visibility of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the current visibility ( 0 or 1 ).
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_get_visibility(SjenaWindowID id);

	/* Sets the position of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_set_position(SjenaWindowID id, iVec2 pos);

	/* Gets the position of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & copy the position to "vec_ptr".
		- The position is the positive distance in pixels to the left and top wall.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_get_position(SjenaWindowID id, iVec2* vec_ptr);

	/* Sets the size of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_set_size(SjenaWindowID id, iVec2 size);

	/* Gets the size of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & copy the size to "vec_ptr".
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_get_size(SjenaWindowID id, iVec2* vec_ptr);

	/* Gets the client area of the Window with the assigned ID
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & copy the (size) to "vec_ptr".
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_get_client_area(SjenaWindowID id, iVec2* vec_ptr);

	/* Sets the flags which the WindowCall function can recive.
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & copy the flags to the internal mgr.
		- This function resets the early flags.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_mgr_set_call_flags(SjenaWindowID id, SjenaMsgMask flags);

	/* Adds the flags which the WindowCall function can recive.
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & add flags to the internal mgr.
		- This function does not remove the early flags.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_mgr_add_call_flags(SjenaWindowID id, SjenaMsgMask flags);

	/* Removes the flags which the WindowCall function can recive.
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & remove flags to the internal mgr.
		- This function only removes the flags set in flags.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_mgr_remove_call_flags(SjenaWindowID id, SjenaMsgMask flags);

	/* Gets the flags which the WindowCall function can recive.
		- If the ID is invalid, the function will fail.
		- If the function succeeds, it will return the ID & copy the flags insided the mgr to "mask_ptr".
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_mgr_get_call_flags(SjenaWindowID id, SjenaMsgMask* mask_ptr);

	/* Sets the WindowCall where the window recives it's messages.
		- If the ID is invalid, the function will fail and still use the old ptr.
		- If the function succeeds, it will return the ID & set the new WindowCall to the internal mgr.
		- This function will fail if the call_ptr is NULL.
		- If the function fails, it will return a negative ( SJENA_ERR_... ) code.
	*/
	int sjena_window_mgr_set_call_ptr(SjenaWindowID id, SjenaWindowCall call_ptr);

	/* Gets the System Handle
		- If the ID is invalid, the function will fail & return NULL.
		- If the function succeeds, it will return the Handle.
	*/
	void* sjena_window_mgr_get_handle(SjenaWindowID id);

#ifdef __cplusplus
}
#endif

/* Archive... Maybe some use in future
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
}Extra; */