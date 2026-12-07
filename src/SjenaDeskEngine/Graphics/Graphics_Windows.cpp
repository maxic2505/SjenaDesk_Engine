#include "SjenaDeskEngine/Graphics/Graphics.h"



#if defined(_WIN32)

//HWND MANAGER
typedef struct HWND_SLOT{
	HWND hwnd;
	Window_Message msg_ptr;
	WINDOW_MSG_CODE flags;
}HWND_SLOT;

#define SJENA_HANDLE_MGR_SLOT_SIZE 8

typedef struct HWND_MGR{
	HWND_SLOT data[SJENA_HANDLE_MGR_SLOT_SIZE];
	size_t data_count;

	HWND_SLOT* get_slot_by_id(int id){
		if(id < 0 && id>SJENA_HANDLE_MGR_SLOT_SIZE)return nullptr;
		return (data[id-1].hwnd != nullptr) ? &data[id-1] : nullptr;
	}
	HWND_SLOT* get_slot_by_hwnd(const HWND hwnd){
		for(size_t i = 0; i<SJENA_HANDLE_MGR_SLOT_SIZE;i++){
			if(data[i].hwnd == hwnd)return &data[i];
		}
		return nullptr;
	}
	int add(HWND_SLOT* slot){
		if(!slot || !slot->hwnd || !slot->msg_ptr || (data_count>=SJENA_HANDLE_MGR_SLOT_SIZE)) return -1;
		int free_slot_spot = -1;
		for(int i = 0; i<SJENA_HANDLE_MGR_SLOT_SIZE; i++){
			if(data[i].hwnd != nullptr) continue;
			free_slot_spot = i;
			break;
		}
		if(free_slot_spot<0)return -1;
		data[free_slot_spot] = *slot;
		data_count++;
		return (free_slot_spot+1);
	};

	int remove(HWND hwnd){
		int id = GetWindowLongPtr(hwnd, GWLP_USERDATA);
		if(id<2 || id>SJENA_HANDLE_MGR_SLOT_SIZE)return -1;
		memset(&data[id-1], 0, sizeof(HWND_SLOT));
		data_count--;
		return id;
	}
	void destroy(){
		memset(this, 0, sizeof(HWND_MGR));
	}
}HWND_MGR;

Object* objects;

HWND_MGR mgr = {0};

// https://learn.microsoft.com/de-de/windows/win32/api/winuser/nc-winuser-wndproc
// CALLBACK for Inputs
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	int id = GetWindowLongPtr(hwnd, GWLP_USERDATA);

	WINDOW_MSG_CODE code = MSG_EMPTY;
	switch (uMsg){
	// Internal Handling with mgr
	case WM_NCCREATE:{
		// Save data into mgr & Window
		HWND_SLOT* slot = (HWND_SLOT*)((CREATESTRUCT*)lParam)->lpCreateParams;
		slot->hwnd = hwnd;
		int id = mgr.add(slot);
		if(id<1)return FALSE;
		SetWindowLongPtr(hwnd, GWLP_USERDATA, id);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
	case WM_NCDESTROY:{
		HWND_SLOT* ptr = mgr.get_slot_by_id(id);
		if(ptr && ptr->flags & MSG_CYCLE_DESTROY)ptr->msg_ptr(MSG_CYCLE_DESTROY, 0, 0);
		mgr.remove(hwnd);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}

	//CYCLE
	case WM_CREATE:
		code = MSG_CYCLE_CREATE;
	break;
	case WM_CLOSE:
		code = MSG_CYCLE_CLOSE;
	break;
	case WM_DESTROY:
		PostQuitMessage(0);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	break;

	//WINDOW
	case WM_SIZE:
		code = MSG_WINDOW_SIZE;
	break;
	case WM_MOVE:
		code = MSG_WINDOW_MOVE;
	break;
	case WM_SETFOCUS:
		code = MSG_WINDOW_SETFOCUS;
	break;
	case WM_KILLFOCUS:
		code = MSG_WINDOW_KILLFOCUS;
	break;
	case WM_PAINT:
		code = MSG_WINDOW_PAINT;
	break;
	case WM_ENTERSIZEMOVE:
		code = MSG_WINDOW_ENTERRESIZE;
	break;
	case WM_EXITSIZEMOVE:
		code = MSG_WINDOW_EXITRESIZE;
	break;
		
	// For Text usefull
	case WM_CHAR:
		code = MSG_CHAR;
	break;
		
	// RAWINPUT
	case WM_INPUT:
		code = MSG_INPUT;
	break;
	case WM_INPUT_DEVICE_CHANGE: break;
	default:break;
	}

	HWND_SLOT* ptr = mgr.get_slot_by_id(id);
	if(ptr){
		if(!(ptr->flags & code))return DefWindowProc(hwnd, uMsg, wParam, lParam);

		WINDOW_RETURN_MSG_CODE response = (WINDOW_RETURN_MSG_CODE)ptr->msg_ptr(code, wParam, (unsigned long long)lParam);
		switch (response)
		{
			case R_MSG_REQUEST_ACCEPT:break;
			case R_MSG_REQUEST_DENY:break;
			case R_MSG_CLOSE:PostMessage(hwnd, WM_CLOSE, 0, 0);break;
		}
	}
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// CPP - MAIN

// Graphic | Register a Window | 0 = Success
unsigned char Window::register_window(const char* class_name){
	if (!class_name)return 1;

	if(this->class_name){
		free(this->class_name);
		this->class_name = NULL;
	}

	size_t class_size = strlen(class_name)+1;
	this->class_name = (char*)malloc(class_size);
	if(!this->class_name)return 1;
	memcpy(this->class_name, class_name, class_size);

	WNDCLASSEXA wc = {0};
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = NULL; 
	wc.lpszClassName = this->class_name;

	unsigned char status = (RegisterClassExA(&wc) == 0) ? ((GetLastError() != ERROR_CLASS_ALREADY_EXISTS) ? 1 : 0) : 0;
	if(status){
		free(this->class_name);
		this->class_name = NULL;
	}
	return status;
}

// Graphic | Creates a Window | 0 = Success
unsigned char Window::create(Window_Message msg, WINDOW_MSG_CODE flags, const char* name, long window_style, const long x, const long y, const long width, const long height){
	if (!this->is_empty()) return 1;
	HWND_SLOT slot = {0};
	slot.hwnd = nullptr;
	slot.msg_ptr = msg;
	slot.flags = flags;
	this->hwnd = CreateWindowExA(
		0,
		this->class_name,
		name,
		window_style,
		x, y, width, height,
		NULL, NULL, GetModuleHandle(NULL), &slot);
	if (!this->hwnd) return 1;
	return 0;
}

unsigned char Window::is_empty(){
	return (this->hwnd && IsWindow(this->hwnd)) ? 0 : 1;
}

// Graphic | Show/Hidde a Window | 0 = Success
unsigned char Window::set_visibility(const unsigned char visibility){
	if (this->is_empty()) return 1;
	ShowWindow(this->hwnd, (visibility == 0) ? SW_HIDE : SW_SHOW);
	return 0;
}

// Graphic | Set/Change a Window pos. | 0 = Success
unsigned char Window::set_pos(iVec2 pos){
	if(this->is_empty())return 1;
	SetWindowPos(this->hwnd, NULL, pos.x, pos.y, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER);
	UpdateWindow(this->hwnd);
	return 0;
}

unsigned char Window::get_pos(iVec2* vec){
	if(this->is_empty())return 1;
}

unsigned char Window::handler(unsigned long timeout_ms){
	MsgWaitForMultipleObjectsEx(0, nullptr, timeout_ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

	MSG msg;
    // Keep Windows Thread alive
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
		if(msg.message == WM_QUIT)return 1;
    	TranslateMessage(&msg);
    	DispatchMessage(&msg);
    }
	
    return 0;
}

// Graphic | Destroy a Window | 0 = Success
unsigned char Window::destroy(){
	if(!this->is_empty()){
		DestroyWindow(this->hwnd);
	}
	if(this->class_name){
		UnregisterClassA(this->class_name, GetModuleHandle(nullptr));
		free(this->class_name);
	}
	memset(this, 0, sizeof(Window));
	return 0;
}

unsigned char graphic_render_text(Object* object, HDC* hdc, HBRUSH* brush) {
	return 0;
}
unsigned char graphic_render_button(Object* object, HDC* hdc, HBRUSH* brush) {
	return 0;
}
unsigned char graphic_render_object(Object* object, HDC* hdc, HBRUSH* brush) {
	return 0;
}

#endif