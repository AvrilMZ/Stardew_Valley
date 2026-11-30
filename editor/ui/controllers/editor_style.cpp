#include "editor_style.h"
#include <QApplication>

QString EditorStyle::stylesheet()
{
	return widget_styles() + toolbar_styles() + menu_styles() +
	       button_styles() + input_styles() + label_styles() +
	       scroll_styles();
}

QString EditorStyle::widget_styles()
{
	return R"(
		QWidget {
			background-color: #303030;
			color: #F2E8D5;
			font-family: "Segoe UI", "Noto Sans", sans-serif;
			font-size: 11px;
		}
	)";
}

QString EditorStyle::toolbar_styles()
{
	return R"(
		QToolBar {
			background: #3A3A38;
			border: 0;
			border-bottom: 1px solid #5A554F;
			padding: 4px;
			spacing: 4px;
		}
		QToolBar QToolButton {
			background: #454545;
			color: #F2E8D5;
			border: 1px solid #66605A;
			border-radius: 4px;
			padding: 4px 8px;
		}
		QToolBar QToolButton:hover { background: #5A5A52; }
		QToolBar QToolButton:checked {
			background: #4E6E45;
			border: 1px solid #B7D79B;
		}
	)";
}

QString EditorStyle::menu_styles()
{
	return R"(
		QMenuBar {
			background: #3A3A38;
			border-bottom: 1px solid #5A554F;
		}
		QMenuBar::item { padding: 5px 10px; background: transparent; }
		QMenuBar::item:selected {
			background: #5A5A52;
			border-radius: 4px;
		}
		QMenu {
			background: #3A3A38;
			border: 1px solid #66605A;
		}
		QMenu::item { padding: 6px 22px; }
		QMenu::item:selected { background: #4E6E45; }
	)";
}

QString EditorStyle::button_styles()
{
	return R"(
		QPushButton {
			background: #454545;
			color: #F2E8D5;
			border: 1px solid #66605A;
			border-radius: 4px;
			padding: 4px 10px;
			min-height: 22px;
		}
		QPushButton:hover { background: #5A5A52; }
		QPushButton:pressed { background: #3C3C38; }
		QPushButton:disabled { background: #383838; color: #8A8278; }
	)";
}

QString EditorStyle::input_styles()
{
	return R"(
		QComboBox, QSpinBox {
			background: #454545;
			color: #F2E8D5;
			border: 1px solid #66605A;
			border-radius: 4px;
			padding: 3px 6px;
			min-height: 22px;
		}
		QComboBox::drop-down { border: 0; width: 18px; }
		QComboBox QAbstractItemView {
			background: #3A3A38;
			selection-background-color: #4E6E45;
		}
		QSpinBox::up-button, QSpinBox::down-button {
			background: #555550;
			border: 0;
			width: 14px;
		}
	)";
}

QString EditorStyle::label_styles()
{
	return R"(
		QLabel { color: #F2E8D5; }
		QLabel#panel_title {
			font-weight: bold;
			color: #B7D79B;
			padding: 4px 2px;
		}
	)";
}

QString EditorStyle::scroll_styles()
{
	return R"(
		QScrollArea {
			background: #2B2B29;
			border: 1px solid #55504A;
			border-radius: 4px;
		}
		QScrollBar:vertical {
			background: #2B2B29;
			width: 12px;
			margin: 0;
		}
		QScrollBar::handle:vertical {
			background: #6A645C;
			border-radius: 6px;
			min-height: 24px;
		}
		QScrollBar::horizontal {
			background: #2B2B29;
			height: 12px;
			margin: 0;
		}
		QScrollBar::handle:horizontal {
			background: #6A645C;
			border-radius: 6px;
			min-width: 24px;
		}
		QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
	)";
}

void EditorStyle::apply(QApplication &app)
{
	app.setStyleSheet(stylesheet());
}
