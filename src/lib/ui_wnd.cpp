#include "ui_wnd.hpp"
#include <VersionHelpers.h>
#include <CommCtrl.h>
using namespace lib;
using namespace ui;

#ifdef _MSC_VER
#pragma comment(lib, "comctl32.lib")
#endif

Str _lib_internal::get_wnd_text(HWND hWnd) {
	const size_t nChars = GetWindowTextLengthW(hWnd);
	Str buf{};
	buf.buf_resize(nChars + 1);
	GetWindowTextW(hWnd, buf.ptr(), static_cast<int>(nChars) + 1);
	return buf;
}

Res<int> _lib_internal::run_main_dlg(HINSTANCE hInst, int cmdShow, BaseDialog &dlg, ACCEL *pAccTbl, int nAccTbl) {
	struct AccelTable final {
		~AccelTable() { if (hAccel) DestroyAcceleratorTable(hAccel); }
		HACCEL hAccel = nullptr;
	} internalAcc{};

	if (nAccTbl) {
		internalAcc.hAccel = CreateAcceleratorTableW(pAccTbl, nAccTbl);
		if (!internalAcc.hAccel) [[unlikely]] {
			return make_err<int>(L"CreateAcceleratorTable failed.\n" + str::fmt_err(GetLastError(), true));
		}
	}

	dlg._isModal = false;
	InitCommonControls();
	if (IsWindows8OrGreater()) [[likely]] {
		HANDLE hProcess = GetCurrentProcess();
		BOOL bVal = FALSE;
		BOOL ok = SetUserObjectInformationW(hProcess, UOI_TIMERPROC_EXCEPTION_SUPPRESSION, &bVal, sizeof(BOOL));
		if (!ok) [[unlikely]] {
			DWORD err = GetLastError();
			if (err == ERROR_INVALID_PARAMETER) {
				// Do nothing: Wine doesn't support SetUserObjectInformation for now.
				// https://bugs.winehq.org/show_bug.cgi?id=54951
			}
			return make_err<int>(L"SetUserObjectInformation failed.\n" + str::fmt_err(err, true));
		}
	}

	CreateDialogParamW(hInst, MAKEINTRESOURCEW(dlg._dlgId), // hWnd member is set in WM_INITDIALOG
		nullptr, BaseDialog::_raw_dlg_proc, reinterpret_cast<LPARAM>(&dlg));
	if (!dlg.hwnd()) [[unlikely]] {
		return make_err<int>(L"CreateDialogParam failed.\n" + str::fmt_err(GetLastError(), true));
	}

	if (dlg._iconId) [[likely]] {
		HANDLE hIcon16 = LoadImageW(hInst, MAKEINTRESOURCEW(dlg._iconId), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);
		if (!hIcon16) [[unlikely]] {
			return make_err<int>(L"LoadImage 16x16 failed.\n" + str::fmt_err(GetLastError(), true));
		}
		HANDLE hIcon32 = LoadImageW(hInst, MAKEINTRESOURCEW(dlg._iconId), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
		if (!hIcon32) [[unlikely]] {
			return make_err<int>(L"LoadImage 32x32 failed.\n" + str::fmt_err(GetLastError(), true));
		}
		SendMessageW(dlg.hwnd(), WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIcon16));
		SendMessageW(dlg.hwnd(), WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIcon32));
	}

	ShowWindow(dlg.hwnd(), cmdShow);

	bool processDlgMsgs = true; // will inhibit WM_CHAR, set false for text processors and alike
	MSG msg{};
	for (;;) {
		BOOL ret = GetMessageW(&msg, nullptr, 0, 0);
		if (ret == -1) {
			return make_err<int>(L"GetMessage failed.\n" + str::fmt_err(GetLastError(), true));
		} else if (!ret) {
			// WM_QUIT was sent, gracefully terminate the program, wParam is the program exit code.
			// https://learn.microsoft.com/en-us/windows/win32/winmsg/using-messages-and-message-queues
			break;
		}

		// If a child window, will retrieve its top-level parent.
		// If a top-level, use itself.
		HWND hWndContainer = GetAncestor(dlg.hwnd(), GA_ROOT);
		if (!hWndContainer)
			hWndContainer = msg.hwnd;

		// If we have an accelerator table, try to translate the message.
		if (internalAcc.hAccel && TranslateAcceleratorW(hWndContainer, internalAcc.hAccel, &msg))
			continue;

		// Try to process keyboard actions for child controls.
		if (processDlgMsgs && IsDialogMessageW(hWndContainer, &msg))
			continue;

		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return make_ok<int>(static_cast<int>(msg.wParam)); // can be used as program return value
}

Res<int> ui::run_main_dialog(HINSTANCE hInst, int cmdShow, BaseDialog &dlg) {
	return _lib_internal::run_main_dlg(hInst, cmdShow, dlg, nullptr, 0);
}

Res<void> ui::run_modal_dialog(BaseDialog *pOwner, BaseDialog &dlg) {
	dlg._isModal = true;
	INT_PTR ret = DialogBoxParamW(
		reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(pOwner->hwnd(), GWLP_HINSTANCE)),
		MAKEINTRESOURCEW(dlg._dlgId), pOwner->hwnd(), BaseDialog::_raw_dlg_proc,
		reinterpret_cast<LPARAM>(&dlg));
	if (ret == -1) [[unlikely]] {
		return make_err<void>(L"DialogBoxParam failed.\n" + str::fmt_err(GetLastError(), true));
	}
	return make_ok<void>();
}


Str BaseDialog::text() const {
	return _lib_internal::get_wnd_text(hwnd());
}

INT_PTR CALLBACK BaseDialog::_raw_dlg_proc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp) {
	if (msg == WM_INITDIALOG) {
		BaseDialog *pSelf = reinterpret_cast<BaseDialog*>(lp);
		pSelf->_hWnd = hWnd;
		SetWindowLongPtrW(hWnd, DWLP_USER, reinterpret_cast<LONG_PTR>(pSelf));
	}

	if (msg == _lib_internal::WM_THREAD && wp == _lib_internal::WM_THREAD) {
		Ptr<Lambda> pFun{reinterpret_cast<Lambda*>(lp)};
		pFun->call();
	}

	if (BaseDialog *pSelf = reinterpret_cast<BaseDialog*>(GetWindowLongPtrW(hWnd, DWLP_USER)); pSelf) {
		switch (msg) {
			case WM_CLOSE:         pSelf->on_close(); return TRUE;
			case WM_COMMAND:       return pSelf->on_command(LOWORD(wp), HIWORD(wp));
			case WM_DESTROY:       pSelf->on_destroy(); return TRUE;
			case WM_GETMINMAXINFO: return pSelf->on_get_min_max_info(*reinterpret_cast<MINMAXINFO*>(lp));
			case WM_INITDIALOG:    return pSelf->on_init_dialog();
			case WM_INITMENUPOPUP: pSelf->on_init_menu_popup(reinterpret_cast<HMENU>(wp)); return TRUE;
			case WM_NOTIFY:        return pSelf->on_notify(*reinterpret_cast<NMHDR*>(lp));
			case WM_SIZE:          pSelf->on_size(static_cast<WORD>(wp), {LOWORD(lp), HIWORD(lp)}); return TRUE;

			case _lib_internal::WM_DROPTARGET_ENTER:
				if (wp == _lib_internal::WM_DROPTARGET_ENTER) [[likely]] {
					const Vec<Str> *pFiles = reinterpret_cast<Vec<Str>*>(lp);
					SetWindowLongPtrW(hWnd, DWLP_MSGRESULT, pSelf->on_drag_enter(*pFiles));
					return TRUE;
				}
				break;
			case _lib_internal::WM_DROPTARGET_DROP:
				if (wp == _lib_internal::WM_DROPTARGET_DROP) [[likely]] {
					const Vec<Str> *pFiles = reinterpret_cast<Vec<Str>*>(lp);
					pSelf->on_drag_drop(*pFiles);
					return TRUE;
				}
		}
	}
	return FALSE;
}
