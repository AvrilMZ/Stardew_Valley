#ifndef __CHARACTER_RENDER_H__
#define __CHARACTER_RENDER_H__

#include <QPixmap>
#include "utils.h"
#include "character_options.h"

class CharacterRender {
    private:
	const CharacterOptions &options;

    public:
	/*
    * Crea la clase que construye visualmente al personaje
    */
	explicit CharacterRender(const CharacterOptions &options);

	/*
    * Renderiza la apariencia del personaje
    */
	QPixmap render(const CharacterAppearance &appearance) const;
};

#endif // __CHARACTER_RENDER_H__
