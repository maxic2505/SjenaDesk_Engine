#include "SjenaDeskEngine/Graphics/Graphics.h"



#if defined(_WIN32)

//MANAGER
typedef struct SjenaHandleSlot{
	void* handle;
	SjenaWindowCall msg_ptr;
	SjenaMsgMask flags;

	unsigned char isEmpty() {
		return !(handle || msg_ptr);
	}
}SjenaHandleSlot;

typedef struct SjenaHandleMgr{
	SjenaHandleSlot* slots;
	int slot_size;
	int slots_used;

	// Convert a index to ID
	int to_id(int index) {
		return index + 1;
	}
	// Convert a ID to index
	int to_index(int id) {
		return id - 1;
	}

	SjenaHandleSlot* get_slot(SjenaWindowID id){
		int index = to_index(id);
		return (index<0 || index>=slot_size || slots[index].isEmpty()) ? nullptr : &slots[index];
	}

	void* get_handle(SjenaWindowID id) {
		int index = to_index(id);
		return (index < 0 || index >= slot_size || slots[index].isEmpty()) ? nullptr : slots[index].handle;
	}

	int get_free_slot_index() {
		// If slots arent made or there are less slots or are same then give up.
		if (!slots || slot_size <= slots_used)return -1;
		for (int i = 0; i < slot_size; i++) {
			if (slots[i].isEmpty())return i;
		}
		return -1;
	}
	
	// Add Slot and return ID. If the ID is smaller than 0, the funktion failed.
	int add(SjenaHandleSlot* slot){
		if (!slot) return SJENA_ERROR_GLOBAL_POINTER_MISSING;
		if (!slot->handle || !slot->msg_ptr) return SJENA_ERROR_GLOBAL_PARAMETER_MISSING;
		int free_slot_index = get_free_slot_index();

		// Make room for new Slot if no Slot is available
		if (free_slot_index < 0) {
			SjenaHandleSlot* ptr = (SjenaHandleSlot*)realloc((void*)slots, (slot_size + 1) * sizeof(SjenaHandleSlot));
			if (!ptr)return SJENA_ERROR_GLOBAL_MEMORY_FULL;
			memset(&ptr[slot_size], 0, sizeof(SjenaHandleSlot));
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
		if (index >= slot_size || index < 0)return SJENA_ERROR_WINDOW_ID_INVALID;

		// Reset Slot and update "slots_used"
		memset(slots + index, 0, sizeof(SjenaHandleSlot));
		slots_used--;

		if (slots_used >= slot_size)return id;

		// Look for empty slots at the end. If not found, stop and return, else continue.
		int empty_slots = 0;
		for (int i = slot_size - 1; i >= 0; i--) {
			if (slots[i].isEmpty())empty_slots++;
			else{
				if(empty_slots == 0)return id;
				else break;
			}
		}

		int new_slot_size = slot_size - empty_slots;

		// Reset mgr if new size is smaller than 1.
		if(new_slot_size < 1){
			destroy();
			return id;
		}

		// Resize Slots to new Size smaller size or not if it failed because it still must works.
		SjenaHandleSlot* ptr = (SjenaHandleSlot*)realloc(&slots, new_slot_size * sizeof(SjenaHandleSlot));
		if (ptr) {
			slots = ptr;
			slot_size = new_slot_size;
		}

		return id;
	}
}SjenaHandleMgr;

static SjenaHandleMgr mgr = {0};

// https://learn.microsoft.com/de-de/windows/win32/api/winuser/nc-winuser-wndproc
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	SjenaWindowID id = (SjenaWindowID)GetWindowLongPtr(hwnd, GWLP_USERDATA);

	SjenaMsgMask code = SJENA_MSG_EMPTY;
	switch (uMsg){
	// Internal Handling with mgr
	case WM_NCCREATE:{
		// Save data into mgr & Window
		SjenaHandleSlot* slot = (SjenaHandleSlot*)((CREATESTRUCT*)lParam)->lpCreateParams;
		SjenaWindowID* id_ptr = (SjenaWindowID*)slot->handle;
		slot->handle = hwnd;
		SjenaWindowID id_buf = mgr.add(slot);
		*id_ptr = id_buf;
		if(id_buf<0)return FALSE;
		SetWindowLongPtr(hwnd, GWLP_USERDATA, id_buf);
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}
	case WM_DESTROY:{
		SjenaHandleSlot* ptr = mgr.get_slot(id);
		if (ptr && ptr->flags & SJENA_MSG_CYCLE_DESTROY)ptr->msg_ptr(SJENA_MSG_CYCLE_DESTROY, id, 0, 0);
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

	SjenaHandleSlot* ptr = mgr.get_slot(id);
	if(ptr){
		if(!(ptr->flags & code))return DefWindowProc(hwnd, uMsg, wParam, lParam);

		SjenaMsgMask response = (SjenaMsgMask)ptr->msg_ptr(code, id, wParam, (unsigned long long)lParam);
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


int sjena_window_handler(DWORD timeout_ms) {
	if (mgr.slots == nullptr)return 1;

	MsgWaitForMultipleObjectsEx(0, nullptr, timeout_ms, QS_ALLINPUT, MWMO_INPUTAVAILABLE);

	MSG msg;
	// Keep Windows Thread alive
	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
		if (msg.message == WM_QUIT)return 1;
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return 0;
}


int sjena_window_create(SjenaWindowID* id_ptr, SjenaWindowCall call_ptr, SjenaMsgMask call_flags, const char* class_name, const char* name, const long style, const long x, const long y, const long width, const long height) {
	if (!id_ptr || !call_ptr)return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	if (!class_name || !name)return SJENA_ERROR_GLOBAL_PARAMETER_MISSING;

	void* found_handle = mgr.get_handle(*id_ptr);
	if (found_handle) return SJENA_ERROR_GLOBAL_POINTER_NOT_NULL;

	// Register Class
	WNDCLASSEXA wc = { 0 };
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.style = CS_HREDRAW | CS_VREDRAW;
	wc.lpfnWndProc = WindowProc;
	wc.hInstance = GetModuleHandle(NULL);
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = NULL;
	wc.lpszClassName = class_name;

	unsigned char register_error = (RegisterClassExA(&wc) == 0) ? 1 : 0;
	if (register_error) {
		if (GetLastError() != ERROR_CLASS_ALREADY_EXISTS)return SJENA_ERROR_GLOBAL_UNKNOWN;
	}

	// Setup Slot
	SjenaWindowID id = -1;

	SjenaHandleSlot slot = { 0 };
	slot.handle = &id;
	slot.msg_ptr = call_ptr;
	slot.flags = call_flags;

	// Create Window
	HWND hwnd = CreateWindowExA(
		0,
		class_name,
		name,
		style,
		x, y, width, height,
		NULL, NULL, GetModuleHandle(NULL), &slot);
	if (!hwnd) return id; // The error from mgr.add() is copied to id

	*id_ptr = id;
	return id;
}

int sjena_window_destroy(SjenaWindowID* id_ptr) {
	if (!id_ptr)return SJENA_ERROR_GLOBAL_POINTER_MISSING;

	SjenaWindowID id_buf = *id_ptr;

	HWND handle = (HWND)mgr.get_handle(id_buf);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;

	char class_name[256] = { 0 };
	int get_class = GetClassNameA(handle, class_name, 256);

	DestroyWindow(handle);

	if (get_class > 0) {
		UnregisterClassA(class_name, GetModuleHandle(nullptr));
	}

	*id_ptr = 0;

	return id_buf;
}

int sjena_window_set_visibility(SjenaWindowID id, unsigned char visibility) {
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	unsigned char set_visible = (visibility == 0) ? 0 : 1;
	ShowWindow(handle, (set_visible) ? SW_SHOWNOACTIVATE : SW_HIDE);
	return set_visible;
}

int sjena_window_get_visibility(SjenaWindowID id) {
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	return IsWindowVisible(handle);
}

int sjena_window_set_position(SjenaWindowID id, iVec2 pos) {
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	if (!SetWindowPos(handle, nullptr, pos.x, pos.y, NULL, NULL, SWP_NOSIZE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE))return SJENA_ERROR_GLOBAL_UNKNOWN;
	UpdateWindow(handle);
	return id;
}

int sjena_window_get_position(SjenaWindowID id, iVec2* vec_ptr) {
	if (!vec_ptr)return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	HWND handle = (HWND)mgr.get_handle(id);
	RECT rect = { 0 };
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	if (!GetWindowRect(handle, &rect))return SJENA_ERROR_GLOBAL_UNKNOWN;
	*vec_ptr = { rect.left, rect.top };
	return id;
}

int sjena_window_set_size(SjenaWindowID id, iVec2 size) {
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	if (!SetWindowPos(handle, NULL, NULL, NULL, size.x, size.y, SWP_NOMOVE | SWP_NOZORDER | SWP_NOSENDCHANGING | SWP_NOACTIVATE)) return SJENA_ERROR_GLOBAL_UNKNOWN;
	UpdateWindow(handle);
	return id;
}

int sjena_window_get_size(SjenaWindowID id, iVec2* vec_ptr) {
	if (!vec_ptr) return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	HWND handle = (HWND)mgr.get_handle(id);
	RECT rect = { 0 };
	if (!handle) return SJENA_ERROR_WINDOW_ID_INVALID;
	if (!GetWindowRect(handle, &rect))return SJENA_ERROR_GLOBAL_UNKNOWN;
	*vec_ptr = { (rect.right - rect.left), (rect.bottom - rect.top) };
	return id;
}

int sjena_window_get_client_area(SjenaWindowID id, iVec2* vec_ptr) {
	if (!vec_ptr)return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	HWND handle = (HWND)mgr.get_handle(id);
	RECT rect = { 0 };
	if (!handle) return SJENA_ERROR_WINDOW_ID_INVALID;
	if (!GetClientRect(handle, &rect))return SJENA_ERROR_GLOBAL_UNKNOWN;
	*vec_ptr = { rect.right, rect.bottom };
	return id;
}

int sjena_window_set_maximized(SjenaWindowID id){
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	ShowWindow(handle, SW_MAXIMIZE);
	return id;
}

int sjena_window_get_maximized(SjenaWindowID id){
	return -1;
}

int sjena_window_set_minimized(SjenaWindowID id){
	HWND handle = (HWND)mgr.get_handle(id);
	if (!handle)return SJENA_ERROR_WINDOW_ID_INVALID;
	ShowWindow(handle, SW_MINIMIZE);
	return id;
}

int sjena_window_get_minimized(SjenaWindowID id){
	return -1;
}

int sjena_window_mgr_set_call_flags(SjenaWindowID id, SjenaMsgMask flags) {
	SjenaHandleSlot* slot = mgr.get_slot(id);
	if (!slot)return SJENA_ERROR_WINDOW_ID_INVALID;
	slot->flags = flags;
	return id;
}

int sjena_window_mgr_add_call_flags(SjenaWindowID id, SjenaMsgMask flags) {
	SjenaHandleSlot* slot = mgr.get_slot(id);
	if (!slot)return SJENA_ERROR_WINDOW_ID_INVALID;
	slot->flags |= flags;
	return id;
}

int sjena_window_mgr_remove_call_flags(SjenaWindowID id, SjenaMsgMask flags) {
	SjenaHandleSlot* slot = mgr.get_slot(id);
	if (!slot)return SJENA_ERROR_WINDOW_ID_INVALID;
	slot->flags &= (~flags);
	return id;
}

int sjena_window_mgr_get_call_flags(SjenaWindowID id, SjenaMsgMask* mask_ptr) {
	if (!mask_ptr) return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	SjenaHandleSlot* slot = mgr.get_slot(id);
	if (!slot)return SJENA_ERROR_WINDOW_ID_INVALID;
	*mask_ptr = slot->flags;
	return id;
}

int sjena_window_mgr_set_call_ptr(SjenaWindowID id, SjenaWindowCall call_ptr) {
	if (!call_ptr)return SJENA_ERROR_GLOBAL_POINTER_MISSING;
	SjenaHandleSlot* slot = mgr.get_slot(id);
	if (!slot)return SJENA_ERROR_WINDOW_ID_INVALID;
	slot->msg_ptr = call_ptr;
	return id;
}

void* sjena_window_mgr_get_handle(SjenaWindowID id) {
	return mgr.get_handle(id);
}

#endif
