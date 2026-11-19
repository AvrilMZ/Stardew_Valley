#include "style.h"
#include <QPushButton>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QListWidget>

namespace Style
{

void stylizeButton(QPushButton *button)
{
	// clang-format off
    button->setStyleSheet(R"(
        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 3px solid #D6A65C;
            border-radius: 8px;
            font-size: 18px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #A8733D;
            border: 3px solid #FFE09A;
        }
        QPushButton:pressed {
            background-color: #65401F;
        }
    )");
	// clang-format on
}

void stylizeDialog(QDialog &dialog)
{
	// clang-format off
	dialog.setStyleSheet(R"(
        QDialog {
            background-color: #EBDDBD;
        }

        QLabel {
            color: #65401F;
            font-size: 16px;
            font-weight: bold;
        }

        QLineEdit {
            background-color: #FFF4D6;
            color: #65401F;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 7px;
        }

        QPushButton {
            background-color: #8B5A2B;
            color: #FFF4D6;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px 15px;
            font-weight: bold;
        }

        QPushButton:hover {
            background-color: #A8733D;
        }
    )");
	// clang-format on
}

void stylizeComboBox(QComboBox *comboBox)
{
	// clang-format off
    comboBox->setStyleSheet(R"(
        QComboBox {
            background-color: #FFF4D6;
            color: #65401F;
            border: 2px solid #D6A65C;
            border-radius: 6px;
            padding: 6px;
            font-size: 14px;
            min-width: 130px;
        }

        QComboBox:hover {
            border: 2px solid #FFE09A;
            background-color: #FFFFFF;
        }

        QComboBox:focus {
            border: 2px solid #8B5A2B;
        }

        QComboBox::drop-down {
            border: none;
            width: 25px;
        }
        QComboBox QAbstractItemView {
            background-color: #FFF4D6;
            color: #65401F;
            selection-background-color: #D6A65C;
            selection-color: #FFFFFF;
            border: 2px solid #D6A65C;
            outline: none;
        }
    )");
	// clang-format on
}

void stylizeFrame(QFrame *card)
{
	// clang-format off
	card->setStyleSheet(R"(
		QFrame#matchCard {
			background-color: #FFF4D6;
			border: 2px solid #A8733D;
			border-radius: 8px;
		}

		QLabel#matchName {
			color: #65401F;
			font-size: 18px;
			font-weight: bold;
			border: none;
			background: transparent;
		}

		QLabel#characterName {
			color: #8B5A2B;
			font-size: 14px;
			border: none;
			background: transparent;
		}

		QLabel#matchMode {
			color: #65401F;
			font-size: 12px;
			border: none;
			background: transparent;
		}
	)");
	// clang-format on
}

void stylizePortrait(QLabel *portrait)
{
	// clang-format off
	portrait->setStyleSheet(R"(
		QLabel {
			background-color: #EBDDBD;
			border: 2px solid #D6A65C;
			border-radius: 6px;
		}
	)");
	// clang-format on
}

void stylizeGamesList(QListWidget *gamesList)
{
	// clang-format off
	gamesList->setStyleSheet(R"(
		QListWidget {
			background-color: #EBDDBD;
			border: 2px solid #A8733D;
			border-radius: 8px;
			padding: 8px;
			outline: none;
		}

		QListWidget::item {
			border: none;
			background: transparent;
		}

		QListWidget::item:selected {
			background-color: #D6A65C;
			border-radius: 8px;
		}
	)");
	// clang-format on
}

};
