#pragma once
#include "com.hpp"
#include "ui_wnd.hpp"
#include <CommCtrl.h>

namespace lib::ui {

	[[nodiscard]] int dpi_x(int xVal);
	[[nodiscard]] int dpi_y(int yVal);
	[[nodiscard]] inline POINT dpi_pt(int xVal, int yVal) { return {.x = dpi_x(xVal), .y = dpi_y(yVal)}; }
	[[nodiscard]] inline POINT dpi_pt(POINT ptVal)        { return dpi_pt(ptVal.x, ptVal.y); }
	[[nodiscard]] inline SIZE  dpi_sz(int xVal, int yVal) { return {.cx = dpi_x(xVal), .cy = dpi_y(yVal)}; }
	[[nodiscard]] inline SIZE  dpi_sz(SIZE szVal)         { return dpi_sz(szVal.cx, szVal.cy); }

	void msg_ok(const BaseDialog *pOwner, StrVw title, StrVw body);
	void msg_warn(const BaseDialog *pOwner, StrVw title, StrVw body);
	void msg_err(const BaseDialog *pOwner, StrVw title, StrVw body);
	[[nodiscard]] bool msg_ask(const BaseDialog *pOwner, StrVw title, StrVw body, StrVw okBtn = L"OK");
	void msg_about(const BaseDialog *pOwner, WORD iconId = 0);

	[[nodiscard]] Str file_open(const BaseDialog *pOwner, StrVw pipedFilterSpec);
	[[nodiscard]] Vec<Str> file_open_multi(const BaseDialog *pOwner, StrVw pipedFilterSpec);
	[[nodiscard]] Str file_save(const BaseDialog *pOwner, StrVw pipedFilterSpec);
	[[nodiscard]] Str folder_open(const BaseDialog *pOwner, StrVw defFolder = L"");

	/// Layout behavior when parent window resizes.
	enum class Lay : BYTE {
		hold_hold, hold_move, hold_resz,
		move_hold, move_move, move_resz,
		resz_hold, resz_move, resz_resz,
	};

	/// Automates layout behavior when parent window resizes.
	class Layout final {
	public:
		explicit Layout(const BaseDialog *pParent, size_t numCtrlsReserve = 0);
		void rearrange(WORD req, SIZE sz) const;
		Layout& add(WORD ctrlId, Lay layoutBehavior);

		template<size_t N>
		Layout& add(WORD (&&ctrlIds)[N], Lay layoutBehavior) {
			_children.reserve(_children.size() + N);
			for (auto &&ctrlId : ctrlIds)
				add(ctrlId, layoutBehavior);
			return *this;
		}

	private:
		struct Child final {
			HWND hCtrl;
			Lay  lay;
			RECT rcOrig;
		};
		const BaseDialog *_pParent;
		Vec<Child> _children;
		SIZE _szOrig; // original size of parent client area
	};

	/// Manages an HIMAGELIST.
	class ImageList final {
	public:
		~ImageList() { destroy(); }
		constexpr ImageList()
			: _hIL{nullptr}, _resolution{0} { }

		[[nodiscard]] size_t count() const { return ImageList_GetImageCount(_hIL); }
		ImageList& create16()              { return _raw_create(16); } // Calls ImageList_Create().
		ImageList& create32()              { return _raw_create(32); } // Calls ImageList_Create().
		ImageList& destroy();
		[[nodiscard]] constexpr HIMAGELIST himglist() const { return _hIL; }

		template<typename ...Args>
		const ImageList& add_file_ext(Args &&...fileExts) const {
			(_raw_add_file_ext(fwd<Args>(fileExts)), ...);
			return *this;
		}
		template<typename ...Args>
		const ImageList& add_resource(Args &&...iconIds) const {
			(_raw_add_resource(fwd<Args>(iconIds)), ...);
			return *this;
		}

	private:
		ImageList& _raw_create(int resolution);
		void _raw_add_file_ext(StrVw fileExt) const;
		void _raw_add_resource(WORD iconId) const;

		HIMAGELIST _hIL;
		int _resolution;
	};

	/// Automates IDropTarget usage.
	class DropTarget final {
	private:
		struct Impl final : public IDropTarget {
			HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppvObject) override;
			ULONG   STDMETHODCALLTYPE AddRef() override;
			ULONG   STDMETHODCALLTYPE Release() override;
			HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *pDataObj, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect) override;
			HRESULT STDMETHODCALLTYPE DragOver(DWORD grfKeyState, POINTL pt, DWORD *pdwEffect) override;
			HRESULT STDMETHODCALLTYPE DragLeave() override { return S_OK; }
			HRESULT STDMETHODCALLTYPE Drop(IDataObject *pDataObj, DWORD grfKeyState, POINTL pt, DWORD *pdwEffect) override;

			volatile LONG refCount = 1;
			HWND hWndTarget = nullptr;
			bool proceedDrop = false;
			Vec<Str> filesCache{};
		};

	public:
		DropTarget() : _pImpl{} { }

		DropTarget(const DropTarget&) = delete;
		DropTarget& operator=(const DropTarget&) = delete; // non-copyable
		DropTarget(DropTarget&&) = delete;
		DropTarget& operator=(DropTarget&&) = delete; // non-movable

		Res<void> register_drag_drop(const BaseWindow *pWnd) { return _raw_register(pWnd->hwnd()); } // Must be revoked, otherwise memory will leak.
		Res<void> register_drag_drop(const BaseWindow &wnd)  { return _raw_register(wnd.hwnd()); }   // Must be revoked, otherwise memory will leak.
		Res<void> revoke_drag_drop();
	private:
		Res<void> _raw_register(HWND hWnd);

		ComPtr<Impl> _pImpl;
	};

	class MenuSub;

	/// Non-owning wrapper to HMENU.
	class Menu {
	public:
		virtual ~Menu() = default;
		constexpr explicit Menu(HMENU hMenu) : _hMenu{hMenu} { }

		[[nodiscard]] constexpr HMENU hmenu() const { return _hMenu; }

		const Menu& add(StrVw text, WORD cmdId) const;
		const Menu& add_sep() const;
		[[nodiscard]] MenuSub add_sub(StrVw text) const;
		const Menu& enable_cmd(bool doEnable, WORD cmdId) const;

		template<size_t N>
		const Menu& enable_cmd(bool doEnable, WORD (&&cmdIds)[N]) const {
			for (auto &&cmdId : cmdIds)
				enable_cmd(doEnable, cmdId);
			return *this;
		}

		[[nodiscard]] WORD item_cmd(int index) const  { return static_cast<WORD>(GetMenuItemID(_hMenu, index)); }
		const Menu& set_default_cmd(WORD cmdId) const;
		const Menu& set_cmd_text(WORD cmdId, StrVw text) const;
		const Menu& show_at_point(POINT pos, HWND hOwner, HWND hChildCoordsRelativeTo) const;
		[[nodiscard]] Menu sub_menu(UINT index) const { return Menu{GetSubMenu(_hMenu, index)}; }
	protected:
		HMENU _hMenu;
	};

	/// Manages an HMENU resource.
	class MenuResource final : public Menu {
	public:
		~MenuResource() { destroy(); }
		constexpr MenuResource() : Menu{nullptr} { }

		constexpr MenuResource(MenuResource &&other) : Menu{other._hMenu} { other._hMenu = nullptr; }
		MenuResource& operator=(MenuResource &&other);

		MenuResource& destroy();
		MenuResource& create_popup(); // Calls CreatePopupMenu() to create a popup/context menu.
		MenuResource& create_toplevel(); // Calls CreateMenu() to create a top level menu for a window.
		[[nodiscard]] HMENU leak();
		MenuResource& load_from_resource(HINSTANCE hInst, WORD menuId); // Calls LoadMenu().
		MenuResource& load_from_resource(HWND hParent, WORD menuId);    // Calls LoadMenu().
	};

	/// Temporary object for a submenu being added.
	class MenuSub final {
	public:
		constexpr MenuSub(HMENU hMenu0, HMENU hMenu1, HMENU hMenu2) :
			_hMenu0{hMenu0}, _hMenu1{hMenu1}, _hMenu2{hMenu2} { }

		const MenuSub& add(StrVw text, WORD cmdId) const;
		const MenuSub& add_sep() const;
		[[nodiscard]] MenuSub add_sub(StrVw text) const;
		[[nodiscard]] constexpr MenuSub up() const { return _hMenu2 ? MenuSub{_hMenu0, _hMenu1, nullptr} : MenuSub{_hMenu0, nullptr, nullptr}; }
	private:
		[[nodiscard]] Menu _current() const;
		HMENU _hMenu0, _hMenu1, _hMenu2; // up to 3 levels
	};

}
