#include "style.h"
#include <QtGlobal>
#include <QPushButton>
#include <QDialog>
#include <QFrame>
#include <QLabel>
#include <QListWidget>
#include <QHash>
#include <QIcon>
#include <QImage>
#include <QPixmap>
#include <QPainter>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QSpinBox>
#include <QObject>

namespace Style
{
namespace
{
const int CLEAR_FACTOR = 120;

/*
* Carga el font
*/
void loadFonts()
{
	QFontDatabase::addApplicationFont(":/fonts/stay-with-me.otf");
}

/*
* Carga el asset una sola vez.
*/
const QPixmap &loadTileset(const QString &asset)
{
	static QHash<QString, QPixmap> cache;
	auto it = cache.find(asset);
	if (it == cache.end()) {
		it = cache.insert(asset, QPixmap(asset));
	}
	return it.value();
}

/*
* Devuelve el font configurado
*/
QFont spriteFont(int pixelSize)
{
	QFont font("Stay With Me");
	font.setPixelSize(pixelSize);
	font.setBold(true);
	font.setStyleStrategy(QFont::NoAntialias);
	return font;
}

/*
* Ajusta el font
*/
QFont fitFont(const QString &text, const QSize &area, int maxPixelSize)
{
	QFont font = spriteFont(maxPixelSize);
	while (font.pixelSize() > 6) {
		const QFontMetrics fm(font);
		if (fm.horizontalAdvance(text) <= area.width() &&
		    fm.height() <= area.height()) {
			break;
		}
		font.setPixelSize(font.pixelSize() - 1);
	}
	return font;
}

/*
* Aclara u oscurece el sprite, este filtro se utiliza para 
* cuando el botón, que viene de un sprite, se aprieta.
*/
QImage tinted(const QImage &src, int factor)
{
	QImage img = src.convertToFormat(QImage::Format_ARGB32);
	for (int y = 0; y < img.height(); ++y) {
		QRgb *line = reinterpret_cast<QRgb *>(img.scanLine(y));
		for (int x = 0; x < img.width(); ++x) {
			const QColor c = QColor::fromRgba(line[x]);
			if (c.alpha() == 0) {
				continue;
			}
			QColor out = c.lighter(factor);
			out.setAlpha(c.alpha());
			line[x] = out.rgba();
		}
	}
	return img;
}

/*
* Se agrega el text al sprite que viene sin texto
*/
QPixmap withText(const QPixmap &bg, const QString &text, const QFont &font,
		 const QColor &color)
{
	QPixmap out = bg;
	QPainter p(&out);
	p.setRenderHint(QPainter::TextAntialiasing, false);
	p.setFont(font);
	p.setPen(color);
	p.drawText(out.rect(), Qt::AlignCenter, text);
	return out;
}
} // namespace

void addBackground(QWidget *widget, const QString &img,
		   const QString &nameWidget)
{
	widget->setObjectName(nameWidget);
	// clang-format off
	widget->setStyleSheet(QString(R"(
		QWidget#%1 {
			border-image: url(%2) 0 0 0 0 stretch stretch;
		}
	)").arg(nameWidget, img));
	// clang-format on
	widget->setAttribute(Qt::WA_StyledBackground, true);
}

QPushButton *createSpriteButton(const QString &asset, const QRect &rect,
				const QSize &targetSize, bool mirror,
				const QString &text, Qt::AspectRatioMode mode)
{
	const QPixmap &tileset = loadTileset(asset);
	QImage base = tileset.copy(rect).toImage();
	if (mirror) {
		// flipped exists since Qt 6.9 and deprecates mirrored, but
		// Ubuntu 24.04 ships Qt 6.4.
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
		base = base.flipped(Qt::Horizontal);
#else
		base = base.mirrored(true, false);
#endif
	}

	auto scaled = [&](const QImage &img) {
		return QPixmap::fromImage(img).scaled(targetSize, mode,
						      Qt::FastTransformation);
	};
	QPixmap normal = scaled(base);
	QPixmap hover = scaled(tinted(base, CLEAR_FACTOR));
	if (!text.isEmpty()) {
		loadFonts();
		const QSize spriteSize = normal.size();
		const int marginX = spriteSize.width() / 6;
		const int marginY = spriteSize.height() / 6;
		const QSize textArea(spriteSize.width() - 2 * marginX,
				     spriteSize.height() - 2 * marginY);
		const QFont font =
			fitFont(text, textArea, spriteSize.height() / 2);
		const QColor color("#E2526B");
		normal = withText(normal, text, font, color);
		hover = withText(hover, text, font, color);
	}
	QIcon icon;
	icon.addPixmap(normal, QIcon::Normal);
	icon.addPixmap(hover, QIcon::Active);
	QPushButton *button = new QPushButton;
	button->setIcon(icon);
	button->setIconSize(targetSize);
	button->setFixedSize(targetSize);
	button->setFlat(true);
	button->setCursor(Qt::PointingHandCursor);
	// clang-format off
	button->setStyleSheet(R"(
		QPushButton {
			border: none;
			background: transparent;
		}
	)");
		// clang-format on
		return button;
}

void stylizeTitle(QLabel *title)
{
	title->setAlignment(Qt::AlignCenter);
	// clang-format off
    title->setStyleSheet(
        "font-size: 26px;"
        "font-weight: bold;"
        "color: #FFF4D6;");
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

void stylizeGamesList(QListWidget *gamesList, const QString &img)
{
	gamesList->setObjectName("gamesList");
	// clang-format off
	gamesList->setStyleSheet(QString(R"(
		QListWidget#gamesList {
			border-image: url(%1) 0 0 0 0 stretch stretch;
			padding: 24px;
			outline: none;
		}
		QListWidget#gamesList::item {
			background: transparent;
			border: none;
		}
		QListWidget#gamesList::item:selected {
			background: transparent;
		}
	)").arg(img));
	// clang-format on
}

QWidget *createArrowSelector(QSpinBox *spinBox)
{
	spinBox->setButtonSymbols(QAbstractSpinBox::NoButtons);
	spinBox->setReadOnly(true);
	spinBox->setAlignment(Qt::AlignCenter);
	spinBox->setWrapping(true);
	spinBox->setMinimumWidth(150);
	spinBox->setFocusPolicy(Qt::NoFocus);
	// clang-format off
	spinBox->setStyleSheet(R"(
		QSpinBox {
			background-color: #FFF4D6;
			color: #65401F;
			border: 2px solid #D6A65C;
			border-radius: 6px;
			padding: 4px;
			font-size: 14px;
			font-weight: bold;
			selection-background-color: transparent;
			selection-color: #65401F;
		}
	)");
		// clang-format on
		const QRect arrowRect(0, 0, 44, 40);
	const QSize arrowSize(36, 33);
	QPushButton *left = Style::createSpriteButton(
		IMG::LEFT_ARROW, arrowRect, arrowSize, false);
	QPushButton *right = Style::createSpriteButton(
		IMG::RIGHT_ARROW, arrowRect, arrowSize, false);
	QObject::connect(left, &QPushButton::clicked, spinBox,
			 &QSpinBox::stepDown);
	QObject::connect(right, &QPushButton::clicked, spinBox,
			 &QSpinBox::stepUp);
	QWidget *row = new QWidget;
	QHBoxLayout *layout = new QHBoxLayout(row);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	layout->addWidget(left);
	layout->addWidget(spinBox);
	layout->addWidget(right);
	return row;
}

QString stylizeSlider(const QString &gradient)
{
    // clang-format off
	return QString(R"(
		QSlider::groove:horizontal {
			background: %1;
			height: 10px;
			border: 2px solid #65401F;
			border-radius: 5px;
		}
		QSlider::handle:horizontal {
			background: #FFF4D6;
			border: 2px solid #65401F;
			width: 10px;
			margin: -5px 0;
			border-radius: 6px;
		}
	)").arg(gradient);
    // clang-format on
}

QString nameInputStyle(bool error)
{
	// clang-format off
	return QString(R"(
		QLineEdit {
			background-color: #FFF4D6;
			color: #65401F;
			border: 2px solid %1;
			border-radius: 6px;
			padding: 6px;
			font-size: 14px;
			font-weight: bold;
		}
		QLineEdit:focus {
			border: 2px solid %2;
		}
	)").arg(error ? "#992c20" : "#D6A65C", error ? "#992c20" : "#8B5A2B");
	// clang-format on
}

void stylizeVolumeSlider(QSlider *slider)
{
	// clang-format off
    slider->setStyleSheet(R"(
		QSlider::groove:horizontal {
			background: #C9B58A;
			height: 8px;
			border-radius: 4px;
		}
		QSlider::sub-page:horizontal {
			background: #8B5A2B;
			border-radius: 4px;
		}
		QSlider::handle:horizontal {
			background: #D6A65C;
			border: 2px solid #65401F;
			width: 10px;
			margin: -5px 0;
			border-radius: 11px;
		}
		QSlider::handle:horizontal:hover {
			background: #FFE09A;
		}
	)");
	// clang-format on
}

void stylizeVolumeText(QLabel *vol)
{
	// clang-format off
    vol->setStyleSheet(
        "font-size: 16px;" 
        "font-weight: bold;" 
        "color: #65401F;");
	// clang-format on
}

};
