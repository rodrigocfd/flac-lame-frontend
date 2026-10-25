#pragma once
#include "ui_aux.hpp"

namespace lib::ui {

	/// Base to all native child controls.
	class BaseNativeCtrl : public BaseWindow {
	public:
		virtual ~BaseNativeCtrl() = default;
		constexpr BaseNativeCtrl(const BaseDialog *pParent, WORD ctrlId)
			: BaseWindow{}, _parent{*pParent}, _ctrlId{ctrlId} { }

		const BaseNativeCtrl& enable(bool doEnable) const;
		const BaseNativeCtrl& focus() const;
		[[nodiscard]] HWND hwnd() const override                 { return GetDlgItem(_parent.hwnd(), _ctrlId); }
		[[nodiscard]] constexpr const BaseDialog& parent() const { return _parent; }
		[[nodiscard]] constexpr WORD ctrl_id() const             { return _ctrlId; }
	private:
		const BaseDialog &_parent;
		WORD _ctrlId;
	};

	/// Button control.
	class Button : public BaseNativeCtrl {
	public:
		virtual ~Button() = default;
		constexpr Button(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] Str text() const { return _lib_internal::get_wnd_text(hwnd()); }
		const Button& set_text(StrVw text) const;
	};

	/// Check box control.
	class CheckBox : public BaseNativeCtrl {
	public:
		virtual ~CheckBox() = default;
		constexpr CheckBox(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] bool is_checked() const;
		const CheckBox& set_check(bool doCheck) const;
		const CheckBox& set_check_and_trigger(bool doCheck) const;
		[[nodiscard]] Str text() const { return _lib_internal::get_wnd_text(hwnd()); }
		const CheckBox& set_text(StrVw text) const;
		const CheckBox& set_text_and_resize(StrVw text) const;
	};

	/// Combo box control.
	class ComboBox final : public BaseNativeCtrl {
	public:
		/// A single item of the ComboBox.
		class Item final {
		public:
			constexpr Item(const ComboBox &cmb, int index)
				: _pCmb{&cmb}, _index{index} { }

			[[nodiscard]] constexpr int index() const             { return _index; }
			const Item& del() const;
			[[nodiscard]] constexpr const ComboBox& owner() const { return *_pCmb; }
			const Item& select() const;
			const Item& set_text(StrVw text) const;
			[[nodiscard]] Str text() const;

		private:
			const ComboBox *_pCmb; // a reference would disallow copy-assignment
			int _index;
		};

		virtual ~ComboBox() = default;
		constexpr ComboBox(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] constexpr Item item(int index) const { return Item{*this, index}; }
		Item item_add(StrVw text) const                    { return _add_item(text); }
		[[nodiscard]] size_t item_count() const;
		const ComboBox& item_del_all() const;
		[[nodiscard]] Item item_last() const               { return item(static_cast<int>(item_count()) - 1); }
		[[nodiscard]] Item item_selected() const;
		[[nodiscard]] Str text() const                     { return _lib_internal::get_wnd_text(hwnd()); }

		template<typename ...Args>
		const ComboBox& item_add(Args &&...texts) const {
			(_add_item(fwd<Args>(texts)), ...);
			return *this;
		}

		template<size_t N>
		const ComboBox& item_add(const Arr<const WCHAR*, N> &elems) const {
			for (size_t i = 0; i < elems.SZ; ++i)
				_add_item(elems[i]);
			return *this;
		}

	private:
		Item _add_item(StrVw text) const;
	};

	/// Date and time picker control.
	class DateTimePicker final : public BaseNativeCtrl {
	public:
		virtual ~DateTimePicker() = default;
		constexpr DateTimePicker(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] SYSTEMTIME time() const;
		const DateTimePicker& set_time(const SYSTEMTIME &st) const;
		const DateTimePicker& set_time(const FILETIME &ft) const;
	};

	/// Edit control.
	class Edit final : public Button {
	public:
		virtual ~Edit() = default;
		constexpr Edit(const BaseDialog *pParent, WORD ctrlId) : Button{pParent, ctrlId} { }
	};

	/// List view control.
	class ListView final : public BaseNativeCtrl {
	public:
		enum class Align : WORD { left=HDF_LEFT, right=HDF_RIGHT, center=HDF_CENTER };
		enum class Arrow : WORD { none=0, asc=HDF_SORTUP, desc=HDF_SORTDOWN };

		/// A single column of the ListView.
		class Col final {
		public:
			constexpr Col(const ListView &lv, int index)
				: _pLv{&lv}, _index{index} { }

			[[nodiscard]] constexpr int index() const             { return _index; }
			[[nodiscard]] constexpr bool is_valid() const         { return _index >= 0; }
			[[nodiscard]] constexpr const ListView& owner() const { return *_pLv; }
			[[nodiscard]] Vec<Str> selected_texts() const;
			const Col& set_align(Align align) const;
			const Col& set_arrow(Arrow arrow) const;
			const Col& set_width(UINT width) const;
			const Col& set_width_to_fill() const;
			[[nodiscard]] Vec<Str> texts() const;
			[[nodiscard]] UINT width() const;
		private:
			const ListView *_pLv; // a reference would disallow copy-assignment
			int _index;
		};

		/// A single item of the ListView.
		class Item final {
		public:
			constexpr Item(const ListView &lv, int index)
				: _pLv{&lv}, _index{index} { }

			const Item& del() const;
			const Item& focus() const;
			[[nodiscard]] int icon() const;
			[[nodiscard]] constexpr int index() const             { return _index; }
			[[nodiscard]] bool is_focused() const;
			[[nodiscard]] bool is_selected() const;
			[[nodiscard]] constexpr bool is_valid() const         { return _index >= 0; }
			[[nodiscard]] bool is_visible() const;
			[[nodiscard]] constexpr const ListView& owner() const { return *_pLv; }
			const Item& select(bool doSelect) const;
			const Item& set_icon(int iconIndex) const;
			const Item& set_text(int col, StrVw text) const;
			[[nodiscard]] Str text(int col) const;

			template<typename T>
			[[nodiscard]] T data() const {
				if constexpr (is_ptr<T>) {
					return reinterpret_cast<T>(_raw_data());
				} else {
					return static_cast<T>(_raw_data());
				}
			}
			template<typename T>
			const Item& set_data(T value) const {
				if constexpr (is_ptr<T>) {
					return _raw_set_data(reinterpret_cast<LPARAM>(value));
				} else {
					return _raw_set_data(static_cast<LPARAM>(value));
				}
			}
		private:
			[[nodiscard]] LPARAM _raw_data() const;
			const Item& _raw_set_data(LPARAM data) const;

			const ListView *_pLv; // a reference would disallow copy-assignment
			int _index;
		};

		virtual ~ListView() = default;
		constexpr ListView(const BaseDialog *pParent, WORD ctrlId)
			: BaseNativeCtrl{pParent, ctrlId} { }

		const ListView& activate_mods() const                          { return _raw_activate_mods(nullptr); }       // Subclasses the ListView to implement multiple behaviors.
		const ListView& activate_mods(const Menu &popup) const         { return _raw_activate_mods(popup.hmenu()); } // Subclasses the ListView to implement multiple behaviors.
		const ListView& set_full_row_sel() const                       { return _set_lvs_ex(LVS_EX_FULLROWSELECT); }
		const ListView& set_grid_lines() const                         { return _set_lvs_ex(LVS_EX_GRIDLINES); }
		const ListView& set_image_list16(const ImageList &il) const    { return _raw_set_image_list(il, LVSIL_SMALL); }  // Calls ListView_SetImageList().
		const ListView& set_image_list32(const ImageList &il) const    { return _raw_set_image_list(il, LVSIL_NORMAL); } // Calls ListView_SetImageList().

		[[nodiscard]] constexpr Col col(int index) const               { return Col{*this, index}; }
		const ListView& col_add(StrVw text, UINT width) const;
		const ListView& col_add(StrVw text, UINT width, Align align) const;
		[[nodiscard]] size_t col_count() const;
		[[nodiscard]] Col col_last() const                             { return col(static_cast<int>(col_count()) - 1); }

		[[nodiscard]] constexpr Item item(int index) const             { return Item{*this, index}; }
		Item item_add(StrVw text, int iconIndex = -1) const;
		[[nodiscard]] size_t item_count() const;
		const ListView& item_del_all() const;
		const ListView& item_del_selected() const;
		[[nodiscard]] Item item_find(StrVw text, int col = -1) const   { return _raw_item_find(text, col, false); }
		[[nodiscard]] Item item_find_i(StrVw text, int col = -1) const { return _raw_item_find(text, col, true); }
		[[nodiscard]] Item item_focused() const;
		[[nodiscard]] Item item_last() const                           { return item(static_cast<int>(item_count()) - 1); }
		const ListView& item_select_all(bool doSelect) const;
		[[nodiscard]] Vec<Item> item_selected() const;
		[[nodiscard]] size_t item_selected_count() const;

		/// Possible options to sort a ListView column.
		enum class Sort { asc, desc, asc_i, desc_i };

		/// Specifies the ListView column sorting.
		struct SortCriterion final {
			int index;
			Sort sort;
		};

		/// Example:
		/// sort({ {2, ListView::Sort::desc} });
		template<size_t N>
		const ListView& sort(SortCriterion (&&criteria)[N]) const {
			sort([this, criteria](Item a, Item b) -> int {
				for (auto &&cond : criteria) {
					int cmp = 0;
					switch (cond.sort) {
						case Sort::asc:    cmp = a.text(cond.index).cmp(b.text(cond.index)); break;
						case Sort::desc:   cmp = b.text(cond.index).cmp(a.text(cond.index)); break;
						case Sort::asc_i:  cmp = a.text(cond.index).cmp_i(b.text(cond.index)); break;
						case Sort::desc_i: cmp = b.text(cond.index).cmp_i(a.text(cond.index));
					}
					if (cmp)
						return cmp; // no need to compare next col
				}
				return 0; // all cols equal for the 2 items being compared
			});
			const SortCriterion crit0 = criteria[0];
			const Arrow arrow = (crit0.sort == Sort::asc || crit0.sort == Sort::asc_i) // 1st item will dictate it
				? Arrow::asc : Arrow::desc;
			Col{*this, crit0.index}.set_arrow(arrow); // courtesy: set the col arrow
			return *this;
		}

		/// Lambda signature:
		/// `[](ListView::Item a, ListView::Item b) -> int { }`
		template<typename F>
		const ListView& sort(F &&cmpFun) const {
			struct Nfo final {
				const ListView &lv;
				F *pCmpFun;
			};
			Nfo nfo{.lv = *this, .pCmpFun = &cmpFun};

			ListView_SortItemsEx(hwnd(), [](LPARAM idxA, LPARAM idxB, LPARAM lp) -> int { // receives indexes
				Nfo *pNfo = reinterpret_cast<Nfo*>(lp);
				return (*pNfo->pCmpFun)(
					Item{pNfo->lv, static_cast<int>(idxA)},
					Item{pNfo->lv, static_cast<int>(idxB)} );
			}, &nfo);
			return *this;
		}

	private:
		const ListView& _raw_activate_mods(HMENU hMenu) const;
		const ListView& _raw_set_image_list(const ImageList &il, DWORD lvsil) const;
		[[nodiscard]] Item _raw_item_find(StrVw text, int col, bool caseInsensitive) const;
		const ListView& _set_lvs_ex(DWORD exStyle) const;
	};

	/// Progress bar control.
	class ProgressBar final : public BaseNativeCtrl {
	public:
		enum class State : WORD { normal=PBST_NORMAL, error=PBST_ERROR, pause=PBST_PAUSED };

		virtual ~ProgressBar() = default;
		constexpr ProgressBar(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] int pos() const;
		[[nodiscard]] PBRANGE range() const;
		ProgressBar& set_marquee(bool isMarquee);
		ProgressBar& set_pos(int newPos);
		ProgressBar& set_pos(size_t newPos)                           { return set_pos(static_cast<int>(newPos)); }
		const ProgressBar& set_range(int minVal, int maxVal) const;
		const ProgressBar& set_range(int minVal, size_t maxVal) const { return set_range(minVal, static_cast<int>(maxVal)); }
		const ProgressBar& set_state(State state) const;
	private:
		bool _isMarquee = false;
	};

	/// Radio button control.
	class RadioButton final : public CheckBox {
	public:
		virtual ~RadioButton() = default;
		constexpr RadioButton(const BaseDialog *pParent, WORD ctrlId) : CheckBox{pParent, ctrlId} { }
	};

	/// Static control.
	class Static final : public BaseNativeCtrl {
	public:
		virtual ~Static() = default;
		constexpr Static(const BaseDialog *pParent, WORD ctrlId) : BaseNativeCtrl{pParent, ctrlId} { }

		[[nodiscard]] Str text() const { return _lib_internal::get_wnd_text(hwnd()); }
		const Static& set_text(StrVw text) const;
		const Static& set_text_and_resize(StrVw text) const;
	};

	/// Status bar control.
	class StatusBar final : public BaseNativeCtrl {
	public:
		/// A single part of the StatusBar.
		class Part final {
		public:
			constexpr Part(const StatusBar &sb, int index)
				: _pSb{&sb}, _index{index} { }

			[[nodiscard]] constexpr int index() const              { return _index; }
			const Part& set_text(StrVw text) const;
			[[nodiscard]] constexpr const StatusBar& owner() const { return *_pSb; }
			[[nodiscard]] Str text() const;

		private:
			const StatusBar *_pSb; // a reference would disallow copy-assignment
			int _index;
		};

		virtual ~StatusBar() = default;
		explicit StatusBar(const BaseDialog *pParent, WORD ctrlId = 0);

		StatusBar(const StatusBar&) = delete;
		StatusBar& operator=(const StatusBar&) = delete; // non-copyable
		StatusBar(StatusBar&&) = delete;
		StatusBar& operator=(StatusBar&&) = delete; // non-movable

		[[nodiscard]] constexpr Part part(int index) const { return Part{*this, index}; }
		StatusBar& part_add_fixed(int sizePixels)          { return _raw_add_part(sizePixels, 0); }
		StatusBar& part_add_resizable(int resizeWeight)    { return _raw_add_part(0, resizeWeight); }
		[[nodiscard]] constexpr size_t part_count() const  { return _partsData.size(); }
		[[nodiscard]] constexpr Part part_last() const     { return part(static_cast<int>(part_count()) - 1); }
		StatusBar& resize_to_parent(WPARAM wp, LPARAM lp);

	private:
		StatusBar& _raw_add_part(int sizePixels, int resizeWeight);
		[[nodiscard]] constexpr bool _part_is_fixed(size_t index) const { return _partsData[index].sizePixels > 0; }

		struct PartData final {
			int sizePixels, resizeWeight;
		};
		Vec<PartData> _partsData{};
		Vec<int> _rightEdges{}; // to speed up resize operations
	};

}
