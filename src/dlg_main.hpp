#pragma once
#include "windlg/lib.hpp"
#include "ids.hpp"
#include "dlg_run.hpp"

class DlgMain final : public wd::ui::BaseDialog {
public:
	DlgMain()
		: BaseDialog{id::DLG_MAIN, id::ICO_BURGUNDY} { }

private:
	bool on_init_dialog() override;
	void on_destroy() override;
	bool on_get_min_max_info(MINMAXINFO &mmi) override;
	void on_size(WORD req, SIZE sz) override;
	void on_init_menu_popup(HMENU hMenu) override;
	bool on_drag_enter(const std::vector<std::wstring> &files) override;
	void on_drag_drop(const std::vector<std::wstring> &files) override;
	bool on_command(WORD cmdId, WORD code) override;
	bool on_notify(NMHDR &nm) override;

	void set_initial_number_of_threads();
	std::optional<wd::IniFile> try_load_ini() const;
	bool update_ui_with_ini();
	void save_ui_to_ini() const;
	void menu_open_files();
	void menu_rem_selected();
	void btn_dest();
	void rad_click() const;
	void btn_run();
	void lst_delete_item(const NMLISTVIEW &nmlv) const;
	void lst_header_click(const NMHEADERW &nmh);
	void add_file_to_list(wd::StrView filePath);
	void update_file_count();
	void sort_list_files();
	std::optional<DlgRun::Opts> build_run_opts() const;

	wd::ui::ListView    _lstFiles{this, id::LST_FILES};
	wd::ui::Edit        _txtDest{this, id::TXT_DEST};
	wd::ui::Button      _btnDest{this, id::BTN_DEST};
	wd::ui::RadioButton _radMp3{this, id::RAD_MP3};
	wd::ui::RadioButton _radFlac{this, id::RAD_FLAC};
	wd::ui::RadioButton _radWav{this, id::RAD_WAV};
	wd::ui::RadioButton _radCbr{this, id::RAD_CBR};
	wd::ui::RadioButton _radVbr{this, id::RAD_VBR};
	wd::ui::ComboBox    _cmbCbr{this, id::CMB_CBR};
	wd::ui::ComboBox    _cmbVbr{this, id::CMB_VBR};
	wd::ui::ComboBox    _cmbFlac{this, id::CMB_FLAC};
	wd::ui::CheckBox    _chkDelSrc{this, id::CHK_DELSRC};
	wd::ui::ComboBox    _cmbNumThreads{this, id::CMB_NUMTHREADS};
	wd::ui::Button      _btnRun{this, id::BTN_RUN};

	wd::ui::MenuResource _mnuFiles{};
	wd::ui::ImageList    _imgList{}; // LST_FILES icons.
	wd::ui::Layout       _layout{this, 18};
	wd::ui::DropTarget   _dropTarget{};
	POINT                 _szWndOrig{}; // In screen coords, will feed MINMAXINFO.

	struct {
		int col;
		wd::ui::ListView::Sort asc;
	} _lstFilesSort{0, wd::ui::ListView::Sort::asc_i}; // State of LST_FILES sorting.

	struct ItemInfo final { // Data to each LST_FILES item.
		size_t size;
	};
};
