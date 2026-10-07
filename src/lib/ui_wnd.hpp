#pragma once
#include "sys.hpp"

namespace lib::ui {
	class BaseWindow;
	class BaseDialog;
}

namespace _lib_internal {
	inline constexpr UINT WM_THREAD           = WM_APP + 0x3fff;
	inline constexpr UINT WM_DROPTARGET_ENTER = WM_APP + 0x3ffe;
	inline constexpr UINT WM_DROPTARGET_DROP  = WM_APP + 0x3ffd;

	[[nodiscard]] lib::Str get_wnd_text(HWND hWnd);
	lib::Res<int> run_main_dlg(HINSTANCE hInst, int cmdShow, lib::ui::BaseDialog &dlg, ACCEL *pAccTbl, int nAccTbl);
}

/// User interface machinery.
namespace lib::ui {

	/// An accelerator table entry, passed to run_main_dialog(). Has the same layout of ACCEL struct.
	struct Acc final {
		/// A key modifier for an accelerator.
		enum class Key : BYTE {
			none           = FVIRTKEY,
			ctrl           = FVIRTKEY | FCONTROL,
			shift          = FVIRTKEY | FSHIFT,
			alt            = FVIRTKEY | FALT,
			ctrl_shift     = FVIRTKEY | FCONTROL | FSHIFT,
			ctrl_alt       = FVIRTKEY | FCONTROL | FALT,
			shift_alt      = FVIRTKEY | FSHIFT | FALT,
			ctrl_shift_alt = FVIRTKEY | FCONTROL | FSHIFT | FALT,
		};
		Key modifiers;
		WORD vkey;
		WORD cmdId;
	};

	/// Runs the main window, blocking until it's closed.
	template<size_t N>
	Res<int> run_main_dialog(HINSTANCE hInst, int cmdShow, BaseDialog &dlg, Acc (&&accelTable)[N]) {
		return _lib_internal::run_main_dlg(hInst, cmdShow, dlg, reinterpret_cast<ACCEL*>(accelTable), N);
	}

	/// Runs the main window, blocking until it's closed.
	Res<int> run_main_dialog(HINSTANCE hInst, int cmdShow, BaseDialog &dlg);

	/// Runs the modal window, blocking until it's closed.
	Res<void> run_modal_dialog(BaseDialog *pOwner, BaseDialog &dlg);

	/// Base class to any window.
	class BaseWindow {
	public:
		virtual ~BaseWindow() = default;
		[[nodiscard]] virtual HWND hwnd() const = 0;
	};

	/// Base class to build a dialog.
	class BaseDialog : public BaseWindow {
	public:
		virtual ~BaseDialog() = default;
		constexpr explicit BaseDialog(WORD dlgId, WORD iconId = 0)
			: BaseWindow{}, _dlgId{dlgId}, _iconId{iconId}, _hWnd{nullptr}, _isModal{false} { }

		BaseDialog(const BaseDialog&) = delete;
		BaseDialog& operator=(const BaseDialog&) = delete; // non-copyable
		BaseDialog(BaseDialog&&) = delete;
		BaseDialog& operator=(BaseDialog&&) = delete; // non-movable

		[[nodiscard]] constexpr HWND hwnd() const override { return _hWnd; }
		void set_text(StrVw text) const                    { SetWindowTextW(hwnd(), text.ptr()); }
		[[nodiscard]] Str text() const;

	protected:
		virtual void on_close()                           { _isModal ? EndDialog(hwnd(), 0) : DestroyWindow(hwnd()); }
		virtual bool on_command(WORD id, WORD code)       { (void)id; (void)code; return false; }
		virtual void on_destroy()                         { if (!_isModal) PostQuitMessage(0); }
		virtual bool on_drag_enter(const Vec<Str> &files) { (void)files; return false; }
		virtual void on_drag_drop(const Vec<Str> &files)  { (void)files; }
		virtual bool on_get_min_max_info(MINMAXINFO &mmi) { (void)mmi; return false; }
		virtual bool on_init_dialog()                     { return true; }
		virtual void on_init_menu_popup(HMENU hMenu)      { (void)hMenu; }
		virtual bool on_notify(NMHDR &nm)                 { (void)nm; return false; }
		virtual void on_size(WORD req, SIZE sz)           { (void)req; (void)sz; }

		/// Runs the function in the original UI thread, synchronously. Useful to update the UI from a spawned thread.
		/// `[]() -> void { }`
		template<typename F>
		void ui_thread(F &&fun) const {
			Ptr<Lambda> pFun = make_ptr<Lambda>(move(fun));
			SendMessageW(hwnd(), _lib_internal::WM_THREAD, _lib_internal::WM_THREAD,
				reinterpret_cast<LPARAM>(pFun.leak()));
		}

		/// Calls EnableItem() for multiple controls.
		template<size_t N>
		void enable_ctrls(bool doEnable, WORD (&&ctrlIds)[N]) const {
			for (auto &&ctrlId : ctrlIds)
				EnableWindow(GetDlgItem(hwnd(), ctrlId), doEnable);
		}

	private:
		static INT_PTR CALLBACK _raw_dlg_proc(HWND hWnd, UINT msg, WPARAM wp, LPARAM lp);
		WORD _dlgId, _iconId;
		HWND _hWnd; // set in WM_INITDIALOG
		bool _isModal;

		friend Res<int> _lib_internal::run_main_dlg(HINSTANCE, int, BaseDialog&, ACCEL*, int);
		friend Res<void> run_modal_dialog(BaseDialog*, BaseDialog&);
	};

}
