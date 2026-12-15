#include "SjenaDeskEngine/Graphics/Graphics.h"



#if defined(_WIN32)

//HWND MANAGER
typedef struct SjenaHandleSlot{
	HWND hwnd;
	Window_Message msg_ptr;
	SJENA_MSG_MASK flags;

	unsigned char isEmpty() {
		return !(hwnd || msg_ptr);
	}
}SjenaHandleSlot;

#define SJENA_HANDLE_MGR_SLOT_SIZE 8

typedef struct SjenaHandleMgr{
	SjenaHandleSlot* slots;
	int slot_size;
	int slots_used;

	SjenaHandleSlot* get_slot_by_id(int id){
		int index = to_index(id);
		return (index<0 || index>=slot_size || slots[index].isEmpty()) ? nullptr : &slots[index];
	}

	int get_free_slot_index() {
		// If slots arent made or there are less slots or are same then give up.
		if (!slots || slot_size <= slots_used)return -1;
		for (int i = 0; i < slot_size; i++) {
			if (slots[i].isEmpty())return i;
		}
		return -1;
	}

	// Convert a index to ID
	int to_id(int index) {
		return index + 1;
	}
	// Convert a ID to index
	int to_index(int id) {
		return id - 1;
	}
	
	// Add Slot and return ID. If the ID is smaller than 0, the funktion failed.
	int add(SjenaHandleSlot* slot){
		if(!slot || !slot->hwnd || !slot->msg_ptr) return -1;
		int free_slot_index = get_free_slot_index();

		// Make room for new Slot if no Slot is available
		if (free_slot_index < 0) {
			SjenaHandleSlot* ptr = (SjenaHandleSlot*)realloc((void*)slots, (slot_size + 1) * sizeof(SjenaHandleSlot));
			if (!ptr)return -1;
			memset(ptr + slot_size, 0, sizeof(SjenaHandleSlot));
			slots = ptr;
			free_slot_index = slot_size++;
		}
		
		// Copy the data into the free slot
		slots[free_slot_index] = *slot;
		slots_used++;
		
		// Convert it into the ID and return it.
		return to_id(free_slot_index);
	}

	// Free slots & reset everything to 0;
	void destroy(){
		if(slots)free(slots);
		memset(this, 0, sizeof(SjenaHandleMgr));
	}

	int remove(int id) {
		// Get and check index
		int index = to_index(id);
		if (index >= slot_size || index < 0)return -1;

		// Reset Slot and update "slots_used"
		memset(slots + index, 0, sizeof(SjenaHandleSlot));
		slots_used--;

		// Look for empty slots at the end. If not found, stop and return, else continue.
		int empty_slots = 0;
		for (int i = slot_size - 1; i >= 0; i--) {
			if (slots[i].isEmpty())empty_slots++;
			else{
				if(empty_slots == 0)return id;
				else break;
			}
		}

		int new_slots_size = slot_size - empty_slots;

		// Reset mgr if new size is smaller than 1.
		if(new_slots_size < 1){
			destroy();
			return id;
		}

		// Resize Slots to new Size smaller size or not if it failed because it still must works.
		SjenaHandleSlot* ptr = (SjenaHandleSlot*)realloc(&slots, new_slots_size * sizeof(SjenaHandleSlot));
		if (ptr) {
			slots = ptr;
			slot_size -= empty_slots;
		}

		return id;
	}
}SjenaHandleMgr;

SjenaHandleMgr mgr = {0};

// https://learn.microsoft.com/de-de/windows/win32/api/winuser/nc-winuser-wndproc
// CALLBACK for Inputs
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	int id = GetWindowLongPtr(hwnd, GWLP_USERDATA);

	SJENA_MSG_MASK code = SJENA_MSG_EMPTY;
	switch (uMsg){
	// Internal Handling with mgr
	case WM_NCCREATE:{
		// Save data into mgr & Window
		SjenaHandleSlot* slot = (SjenaHandleSlot*)((CREATESTRUCT*)lParam)->lpCreateParams;
		slot->hwnd = hwnd;
		int id = mgr.add(slot);
		if(id<1)return FALSE;
		SetWindowLongPtr(hwnd, GWLP_USERDATA, id);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
	case WM_DESTROY:{
		SjenaHandleSlot* ptr = mgr.get_slot_by_id(id);
		if (ptr && ptr->flags & SJENA_MSG_CYCLE_DESTROY)ptr->msg_ptr(SJENA_MSG_CYCLE_DESTROY, 0, 0);
		mgr.remove(id);
		if(!mgr.slots)PostQuitMessage(0);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}

	//CYCLE
	case WM_CREATE:
		code = SJENA_MSG_CYCLE_CREATE;
	break;
	case WM_CLOSE:
		code = SJENA_MSG_CYCLE_CLOSE;
	break;

	//WINDOW
	case WM_SIZE:
		code = SJENA_MSG_WINDOW_SIZE;
	break;
	case WM_MOVE:
		code = SJENA_MSG_WINDOW_MOVE;
	break;
	case WM_SETFOCUS:
		code = SJENA_MSG_FOCUS_SET;
	break;
	case WM_KILLFOCUS:
		code = SJENA_MSG_FOCUS_KILL;
	break;
	case WM_PAINT:
		code = SJENA_MSG_WINDOW_PAINT;
	break;
	case WM_ENTERSIZEMOVE:
		code = SJENA_MSG_WINDOW_ENTERRESIZE;
	break;
	case WM_EXITSIZEMOVE:
		code = SJENA_MSG_WINDOW_EXITRESIZE;
	break;
		
	// For Text usefull
	case WM_CHAR:
		code = SJENA_MSG_CHAR;
	break;
		
	// INPUT
	case WM_INPUT:
		code = SJENA_MSG_INPUT;
	break;
	case WM_INPUT_DEVICE_CHANGE: break;
	default:break;
	}

	SjenaHandleSlot* ptr = mgr.get_slot_by_id(id);
	if(ptr){
		if(!(ptr->flags & code))return DefWindowProc(hwnd, uMsg, wParam, lParam);

		SJENA_MSG_MASK response = (SJENA_MSG_MASK)ptr->msg_ptr(code, wParam, (unsigned long long)lParam);
		switch (response)
		{
			case SJENA_MSG_RETURN_REQUEST_ACCEPT: {
				// NOTHING TO DO YET
				break;
			}
			case SJENA_MSG_RETURN_REQUEST_DENY: {
				// NOTHING TO DO YET
				break;
			}
			case SJENA_MSG_RETURN_CLOSE:{
				PostMessage(hwnd, WM_CLOSE, 0, 0);
				break;
			}
			default: break;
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
unsigned char Window::create(Window_Message msg, SJENA_MSG_MASK flags, const char* name, long window_style, const long x, const long y, const long width, const long height){
	if (!this->is_empty()) return 1;

	SjenaHandleSlot slot = {0};
	slot.hwnd = nullptr;
	slot.msg_ptr = msg;
	slot.flags = flags;
	HWND hwnd = CreateWindowExA(
		0,
		this->class_name,
		name,
		window_style,
		x, y, width, height,
		NULL, NULL, GetModuleHandle(NULL), &slot);
	if (!hwnd) return 1;
	return 0;
}

unsigned char Window::is_empty(){
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	return (slot) ? 0 : 1;
}

// Graphic | Show/Hidde a Window | 0 = Success
unsigned char Window::set_visibility(const unsigned char visibility){
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	if(!slot) return 1;
	ShowWindow(slot->hwnd, (visibility == 0) ? SW_HIDE : SW_SHOW);
	return 0;
}

unsigned char Window::is_visible() {
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	if (!slot)return 0;
	return IsWindowVisible(slot->hwnd);
}

// Graphic | Set/Change a Window pos. | 0 = Success
unsigned char Window::set_pos(iVec2 pos){
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	if(!slot || !SetWindowPos(slot->hwnd, NULL, pos.x, pos.y, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE))return 1;
	UpdateWindow(slot->hwnd);
	return 0;
}

unsigned char Window::set_size(iVec2 size) {
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	if (!slot || !SetWindowPos(slot->hwnd, NULL, NULL, NULL, size.x, size.y, SWP_NOMOVE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE))return 1;
	UpdateWindow(slot->hwnd);
	return 0;
}

// Graphic | Get Window Pos | The distance is from the top left window corner to top left sides of monitor in pixels
unsigned char Window::get_pos(iVec2* vec){
	if (!vec)return 1;
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	RECT rect = { 0 };
	if (!slot || !GetWindowRect(slot->hwnd, &rect))return 1;
	*vec = { rect.left, rect.top };
	return 0;
}

unsigned char Window::get_size(iVec2* vec) {
	if (!vec) return 1;
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	RECT rect = { 0 };
	if (!slot || !GetWindowRect(slot->hwnd, &rect)) return 1;
	*vec = { (rect.right - rect.left), rect.bottom - rect.top };
	return 0;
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
	SjenaHandleSlot* slot = mgr.get_slot_by_id(this->id);
	if(!slot)DestroyWindow(slot->hwnd);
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
